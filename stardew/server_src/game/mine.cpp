#include "mine.h"

#include <algorithm>
#include <cmath>

#include "../../common_src/map_constants.h"
#include "../../common_src/protocol_constants.h"
using namespace Protocol_constants;
using namespace MapConstants;

Mine::Mine(const GameConfig& config, const WorldMap& map, const ZoneLayout& zones):
        config(config),
        map(map),
        zones(zones),
        spawner(config.enemies),
        rock_spawner(config.minerals),
        trap_spawner(config.traps) {}

namespace {
// Baldosas que toca algo tirado en el piso de esa zona (se toma una baldosa de lado desde su
// posicion, asi un item que no esta alineado bloquea todas las que pisa).
std::set<std::pair<int, int>> tiles_with_loot(const std::vector<LootDrop>& loot, uint8_t zone) {
    std::set<std::pair<int, int>> tiles;
    for (const LootDrop& drop: loot) {
        if (drop.zone != zone)
            continue;
        for (int tx = drop.pos_x / TILE_SIZE; tx <= (drop.pos_x + TILE_SIZE - 1) / TILE_SIZE; tx++)
            for (int ty = drop.pos_y / TILE_SIZE; ty <= (drop.pos_y + TILE_SIZE - 1) / TILE_SIZE;
                 ty++)
                tiles.insert({tx, ty});
    }
    return tiles;
}
}  // namespace

std::vector<std::pair<int, int>> Mine::level_entrances(uint8_t zone) const {
    const Zone& level = map.get_zone(zone);
    std::vector<std::pair<int, int>> entrances{{level.get_spawn_x(), level.get_spawn_y()}};
    for (size_t i = 0; i < map.zone_count(); i++) {
        for (const Warp& warp: map.get_zone(i).get_warps()) {
            if (map.zone_index(warp.to_zone) == zone)
                entrances.emplace_back(warp.to_x, warp.to_y);
        }
    }
    return entrances;
}

void Mine::refresh_levels(const std::map<uint16_t, Player>& players, std::mt19937& rng,
                          const std::vector<LootDrop>& loot) {
    const std::vector<uint8_t>& levels = zones.get_mine_levels();
    for (size_t depth = 0; depth < levels.size(); depth++) {
        const uint8_t zone = levels[depth];
        const bool occupied =
                std::any_of(players.begin(), players.end(),
                            [zone](const auto& entry) { return entry.second.get_zone() == zone; });
        if (occupied && !populated_levels.contains(zone)) {
            spawner.populate(map.get_zone(zone), zone, static_cast<int>(depth), next_enemy_id, rng,
                             enemies, level_entrances(zone));
            rock_spawner.populate(map.get_zone(zone), zone, static_cast<int>(depth), next_rock_id,
                                  rng, rocks, tiles_with_loot(loot, zone));
            trap_spawner.populate(map.get_zone(zone), zone, next_trap_id, traps);
            populated_levels.insert(zone);
        } else if (!occupied && populated_levels.erase(zone) > 0) {
            std::erase_if(enemies, [zone](const auto& enemy) { return enemy->get_zone() == zone; });
            std::erase_if(fallen, [zone](const auto& enemy) { return enemy->get_zone() == zone; });
            std::erase_if(rocks, [zone](const auto& rock) { return rock->get_zone() == zone; });
            std::erase_if(traps, [zone](const auto& trap) { return trap->get_zone() == zone; });
            std::erase_if(flames, [zone](const Flame& flame) { return flame.get_zone() == zone; });
        }
    }
}

void Mine::update(int ticks, std::map<uint16_t, Player>& players, std::mt19937& rng) {
    // Frena antes del rango de ataque (que es por eje) para quedar seguro dentro
    const EnemyMovementConfig& movement = config.enemies.movement;
    const float stop_distance = config.enemies.attack_range * movement.chase_stop_ratio;
    for (auto& enemy: enemies) {
        // Solo persiguen los que pegan cuerpo a cuerpo (la calavera no)
        const Player* target = enemy->melee_damage() > 0 ? chase_target(*enemy, players) : nullptr;
        const uint8_t zone = enemy->get_zone();
        auto can_stand = [this, zone](int tile_x, int tile_y) {
            return can_stand_at(zone, tile_x, tile_y);
        };
        if (enemy->tick_stun(ticks))
            continue;
        if (target)
            enemy->chase(target->get_x(), target->get_y(), ticks, stop_distance, movement,
                         can_stand);
        else
            enemy->wander(ticks, rng, movement, can_stand);
    }
    enemies_attack(ticks, players);
    shoot_flames(players, rng);
    move_flames(ticks, players);
    update_traps(ticks, players);
    revive_fallen(ticks, players);
    count_skull_room_time(ticks, players);
}

bool Mine::has_skull(uint8_t zone) const {
    return std::any_of(enemies.begin(), enemies.end(), [zone](const auto& enemy) {
        return enemy->get_zone() == zone && !enemy->is_killable();
    });
}

void Mine::count_skull_room_time(int ticks, const std::map<uint16_t, Player>& players) {
    for (const auto& [id, player]: players) {
        if (has_skull(player.get_zone()))
            skull_room_ticks[id] += ticks;
    }
}

void Mine::shoot_flames(const std::map<uint16_t, Player>& players, std::mt19937& rng) {
    for (auto& enemy: enemies) {
        const Player* target = closest_player(*enemy, players, config.enemies.skull.shoot_range);
        if (!target)
            continue;
        std::optional<Flame> flame =
                enemy->try_shoot(target->get_x() + PLAYER_WIDTH / 2,
                                 target->get_y() + PLAYER_HEIGHT / 2, next_flame_id, rng);
        if (flame) {
            hazard_zones_changed.insert(flame->get_zone());
            flames.push_back(*flame);
        }
    }
}

void Mine::move_flames(int ticks, std::map<uint16_t, Player>& players) {
    std::erase_if(flames, [&](Flame& flame) {
        flame.advance(ticks);
        bool gone = flame.is_spent() || hits_wall(flame);
        for (auto& [id, player]: players) {
            if (gone)
                break;
            if (player.get_zone() != flame.get_zone() || player.is_unconscious() ||
                !flame.hits(player.get_x() + PLAYER_WIDTH / 2, player.get_y() + PLAYER_HEIGHT / 2,
                            config.enemies.skull.flame_hit_range))
                continue;
            player.decrease_hp(flame.get_damage());
            hurt_players.insert(id);
            hurt_in_room.insert(id);
            gone = true;
        }
        if (gone)
            hazard_zones_changed.insert(flame.get_zone());
        return gone;
    });
}

void Mine::update_traps(int ticks, std::map<uint16_t, Player>& players) {
    for (auto& trap: traps) {
        if (trap->advance(ticks))
            hazard_zones_changed.insert(trap->get_zone());
        for (auto& [id, player]: players) {
            if (player.get_zone() != trap->get_zone() || player.is_unconscious() ||
                !trap->try_hit(id, player.get_x() + PLAYER_WIDTH / 2,
                               player.get_y() + PLAYER_HEIGHT - 1))
                continue;
            player.decrease_hp(trap->get_damage());
            hurt_players.insert(id);
        }
    }
}

bool Mine::hits_wall(const Flame& flame) const {
    return !map.get_zone(flame.get_zone())
                    .is_walkable(flame.get_x() / TILE_SIZE, flame.get_y() / TILE_SIZE);
}

std::set<uint8_t> Mine::take_hazard_zones_changed() {
    std::set<uint8_t> changed_zones = std::move(hazard_zones_changed);
    hazard_zones_changed.clear();
    return changed_zones;
}

void Mine::enemies_attack(int ticks, std::map<uint16_t, Player>& players) {
    hurt_players.clear();
    for (auto& enemy: enemies) {
        enemy->cool_down(ticks);
        const uint16_t damage = enemy->melee_damage();
        if (damage == 0 || !enemy->can_attack())
            continue;
        for (auto& [id, player]: players) {
            if (player.get_zone() == enemy->get_zone() && !player.is_unconscious() &&
                enemy->is_near(player.get_x(), player.get_y(), config.enemies.attack_range)) {
                player.decrease_hp(damage);
                hurt_players.insert(id);
                hurt_in_room.insert(id);
                enemy->start_attack_cooldown(config.enemies.attack_cooldown_ticks);
                break;
            }
        }
    }
}

bool Mine::can_stand_at(uint8_t zone, int tile_x, int tile_y) const {
    return map.get_zone(zone).is_walkable(tile_x, tile_y) && !has_rock_at(zone, tile_x, tile_y);
}

std::vector<PendingDrop> Mine::attack(Player& player, std::mt19937& rng,
                                      ServerResponseDTO& response, std::vector<KillInfo>& kills) {
    std::vector<PendingDrop> drops;
    const uint16_t damage = player.is_badly_hurt(config.player.badly_hurt_percent) ?
                                    config.player.sword_damage / 2 :
                                    config.player.sword_damage;
    bool hit = false;
    for (auto& enemy: enemies) {
        if (enemy->is_killable() && enemy->get_zone() == player.get_zone() &&
            enemy->is_near(player.get_x(), player.get_y(), config.player.sword_range)) {
            enemy->take_damage(damage);
            hit = true;
            if (!enemy->is_dead() && enemy->can_be_knocked_back()) {
                const uint8_t zone = enemy->get_zone();
                enemy->knock_back(player.get_x() + PLAYER_WIDTH / 2.0f,
                                  player.get_y() + PLAYER_HEIGHT / 2.0f,
                                  config.enemies.knockback_px, config.enemies.knockback_stun_ticks,
                                  [this, zone](int tile_x, int tile_y) {
                                      return can_stand_at(zone, tile_x, tile_y);
                                  });
            }
        }
    }

    if (!hit) {
        response.status = STATUS_ERROR;
        return drops;
    }

    for (const auto& enemy: enemies) {
        if (!enemy->is_dead())
            continue;
        reward_kill(player, *enemy, rng, drops);
        kills.push_back(KillInfo{.player_id = player.get_id(),
                                 .kind = enemy->get_kind(),
                                 .enemy_id = enemy->get_id(),
                                 .group_id = enemy->get_group_id(),
                                 .depth = depth_of(enemy->get_zone())});
    }

    remove_dead_enemies();
    player.spend_energy(config.player.sword_energy_cost);
    response.status = STATUS_OK;
    return drops;
}

std::vector<PendingDrop> Mine::mine_rock(Player& player, std::mt19937& rng,
                                         ServerResponseDTO& response) {
    response.status = STATUS_ERROR;
    const auto& levels = zones.get_mine_levels();
    if (std::find(levels.begin(), levels.end(), player.get_zone()) == levels.end()) {
        response.message = "Solo se puede picar en la mina";
        return {};
    }
    auto rock = rocks.end();
    for (const auto& [reach_x, reach_y]: player.reach_tiles()) {
        rock = std::find_if(rocks.begin(), rocks.end(), [&](const auto& r) {
            return r->get_zone() == player.get_zone() && r->get_x() / TILE_SIZE == reach_x &&
                   r->get_y() / TILE_SIZE == reach_y;
        });
        if (rock != rocks.end())
            break;
    }
    if (rock == rocks.end())
        return {};

    player.spend_energy(config.minerals.energy_per_hit);
    changed = true;
    response.status = STATUS_OK;
    response.sub_action = MINERAL_ROCK_HIT;
    if (!(*rock)->hit())
        return {};

    std::vector<PendingDrop> drops;
    if (const std::optional<Item> drop = (*rock)->roll_drop(rng)) {
        drops.push_back(PendingDrop{.zone = (*rock)->get_zone(),
                                    .pos_x = (*rock)->get_x(),
                                    .pos_y = (*rock)->get_y(),
                                    .item = *drop});
        response.sub_action = MINERAL_DISCOVERED;
    }
    if ((*rock)->summons_orc_pack(rng)) {
        spawner.spawn_orc_pack(map.get_zone(player.get_zone()), player.get_zone(),
                               (*rock)->get_x() / TILE_SIZE, (*rock)->get_y() / TILE_SIZE,
                               spawner.roll_orc_pack_size(rng), next_enemy_id, rng, enemies,
                               level_entrances(player.get_zone()));
    }
    rocks.erase(rock);
    return drops;
}

void Mine::reward_kill(Player& killer, const Enemy& enemy, std::mt19937& rng,
                       std::vector<PendingDrop>& drops) const {
    std::bernoulli_distribution drops_gold(
            config.enemies.gold_drop_chance);  // éxito (q dropee) = config.enemies.gold_drop_chance
    if (drops_gold(rng)) {  // fracaso ( q no dropee) = 1 - config.enemies.gold_drop_chance
        std::uniform_int_distribution<uint16_t> amount(config.enemies.min_gold_drop,
                                                       config.enemies.max_gold_drop);
        killer.add_gold(amount(rng));
    }

    if (const std::optional<Item> drop = enemy.roll_drop(rng))
        drops.push_back(PendingDrop{.zone = enemy.get_zone(),
                                    .pos_x = enemy.get_x(),
                                    .pos_y = enemy.get_y(),
                                    .item = *drop});
}

void Mine::remove_dead_enemies() {
    auto first_dead = std::stable_partition(enemies.begin(), enemies.end(),
                                            [](const auto& enemy) { return !enemy->is_dead(); });
    if (first_dead == enemies.end())
        return;
    for (auto it = first_dead; it != enemies.end(); ++it) {
        if ((*it)->can_revive())
            fallen.push_back(std::move(*it));
    }
    enemies.erase(first_dead, enemies.end());
    changed = true;
}

void Mine::revive_fallen(int ticks, const std::map<uint16_t, Player>& players) {
    for (auto& enemy: fallen) {
        if (!enemy->is_reviving() && has_hurt_player_near(*enemy, players))
            enemy->start_revival(config.enemies.vampire_revive_ticks);
        if (enemy->advance_revival(ticks)) {
            enemies.push_back(std::move(enemy));
            changed = true;
        }
    }
    std::erase(fallen, nullptr);
}

bool Mine::has_hurt_player_near(const Enemy& enemy,
                                const std::map<uint16_t, Player>& players) const {
    return std::any_of(players.begin(), players.end(), [this, &enemy](const auto& entry) {
        const Player& player = entry.second;
        return player.get_zone() == enemy.get_zone() &&
               (player.is_badly_hurt(config.player.badly_hurt_percent) ||
                player.is_unconscious()) &&
               enemy.is_near(player.get_x(), player.get_y(), config.enemies.vampire_revive_range);
    });
}

const Player* Mine::chase_target(const Enemy& enemy,
                                 const std::map<uint16_t, Player>& players) const {
    return closest_player(enemy, players, config.enemies.movement.chase_radius);
}

const Player* Mine::closest_player(const Enemy& enemy, const std::map<uint16_t, Player>& players,
                                   float range) const {
    const Player* target = nullptr;
    float best_distance = range;
    for (const auto& [id, player]: players) {
        if (player.get_zone() != enemy.get_zone() || player.is_unconscious() ||
            player.is_sleeping_right_now())
            continue;
        const float distance = std::hypot(float(player.get_x()) - enemy.get_x(),
                                          float(player.get_y()) - enemy.get_y());
        if (distance <= best_distance) {
            best_distance = distance;
            target = &player;
        }
    }
    return target;
}

std::vector<EntityDTO> Mine::to_entity_dtos(uint8_t zone) const {
    std::vector<EntityDTO> entities;
    for (const auto& enemy: enemies) {
        if (enemy->get_zone() == zone)
            entities.push_back(enemy->to_entity_dto());
    }
    for (const auto& enemy: fallen) {
        if (enemy->get_zone() == zone)
            entities.push_back(enemy->to_entity_dto());
    }
    for (const auto& rock: rocks) {
        if (rock->get_zone() == zone)
            entities.push_back(rock->to_entity_dto());
    }
    for (const Flame& flame: flames) {
        if (flame.get_zone() == zone)
            entities.push_back(flame.to_entity_dto());
    }
    for (const auto& trap: traps) {
        if (trap->get_zone() == zone)
            entities.push_back(trap->to_entity_dto());
    }
    return entities;
}

ServerResponseDTO Mine::build_enemy_update(uint8_t zone) {
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = ENTITY_UPDATE;
    for (auto& enemy: enemies) {
        if (enemy->get_zone() == zone && enemy->has_moved()) {
            dto.entities.push_back(enemy->to_entity_dto());
            enemy->clear_moved();
        }
    }
    for (const auto& enemy: fallen) {
        if (enemy->get_zone() == zone)
            dto.entities.push_back(enemy->to_entity_dto());
    }
    for (const Flame& flame: flames) {
        if (flame.get_zone() == zone)
            dto.entities.push_back(flame.to_entity_dto());
    }
    return dto;
}

const std::unordered_set<uint16_t>& Mine::get_hurt_players() const { return hurt_players; }

bool Mine::has_rock_at(uint8_t zone, int tile_x, int tile_y) const {
    return std::any_of(rocks.begin(), rocks.end(), [&](const auto& rock) {
        return rock->get_zone() == zone && rock->get_x() / TILE_SIZE == tile_x &&
               rock->get_y() / TILE_SIZE == tile_y;
    });
}

bool Mine::survived_room(const Player& player) {
    const bool was_hurt = hurt_in_room.erase(player.get_id()) > 0;
    const auto time = skull_room_ticks.find(player.get_id());
    const int ticks_in_room = time == skull_room_ticks.end() ? 0 : time->second;
    skull_room_ticks.erase(player.get_id());
    if (was_hurt || player.is_unconscious())
        return false;
    return has_skull(player.get_zone()) &&
           ticks_in_room >= config.community_center.combat.skull_room_ticks;
}

uint8_t Mine::depth_of(uint8_t zone) const {
    const std::vector<uint8_t>& levels = zones.get_mine_levels();
    return static_cast<uint8_t>(std::find(levels.begin(), levels.end(), zone) - levels.begin());
}

bool Mine::has_changed() const { return changed; }

void Mine::reset_changed() { changed = false; }
