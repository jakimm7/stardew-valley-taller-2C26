#include "game_world.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "../../common_src/map_constants.h"
#include "../../common_src/protocol_constants.h"
#include "model/enemies/orc.h"
#include "model/item.h"
#include "model/npcs/clint.h"
#include "model/npcs/marnie.h"
#include "model/npcs/pierre.h"
#include "model/npcs/robin.h"
using namespace Protocol_constants;
using namespace MapConstants;

GameWorld::GameWorld(const GameConfig& cfg):
        config(cfg),
        rng(std::random_device{}()),
        house(HOME, cfg.house.beds, cfg.house.bed_width, cfg.house.bed_height),
        clock(cfg.server.ticks_per_second, cfg.day.real_minutes_per_day),
        minute_is_10_multiple(false),
        new_day_started(false),
        zone_changed(false),
        loot_changed(false) {
    npcs.push_back(std::make_unique<Marnie>(NPC_MARNIE, cfg.npcs.marnie.x, cfg.npcs.marnie.y,
                                         cfg.shop.marnie, cfg.prices));
    npcs.push_back(std::make_unique<Clint>(NPC_CLINT, cfg.npcs.clint.x, cfg.npcs.clint.y,
                                         cfg.shop.clint, cfg.prices));
    npcs.push_back(std::make_unique<Pierre>(NPC_PIERRE, cfg.npcs.pierre.x, cfg.npcs.pierre.y,
                                         cfg.shop.pierre, cfg.prices));
    npcs.push_back(std::make_unique<Robin>(NPC_ROBIN, cfg.npcs.robin.x, cfg.npcs.robin.y,
                                         cfg.shop.robin, cfg.prices));
    restock_merchants();
    enemies.push_back(std::make_unique<Enemy>(0, MONSTER_SKELETON, CAVE, 200, 200,
                                              cfg.enemies.skeleton.hp));
    enemies.push_back(std::make_unique<Orc>(1, CAVE, 300, 200, cfg.enemies.orc.hp,
                                            cfg.enemies.orc_silver_drop_chance));
}

void GameWorld::add_player(uint16_t player_id, const std::string& name,
                           std::vector<SkinLayerDTO> skin) {
    auto saved = offline_players.find(name);
    if (saved != offline_players.end()) {
        players.emplace(player_id, Player(player_id, saved->second, FARM, config.player.spawn_x,
                                          config.player.spawn_y, config.player.initial_hp,
                                          config.player.initial_energy));
        offline_players.erase(saved);
    } else {
        std::uniform_int_distribution<uint16_t> gold_dist(config.player.min_initial_gold,
                                                          config.player.max_initial_gold);
        uint16_t initial_gold = gold_dist(rng);
        players.emplace(player_id, Player(player_id, name, FARM, config.player.spawn_x,
                                          config.player.spawn_y, config.player.initial_hp,
                                          config.player.initial_energy, initial_gold, skin));
    }
    house.assign_bed(player_id);
}

void GameWorld::remove_player(uint16_t player_id) {
    const Player& player = players.at(player_id);
    offline_players[player.get_name()] = player.to_save();
    players.erase(player_id);
    house.free_bed(player_id);
}

bool GameWorld::has_player(uint16_t player_id) const { return players.contains(player_id); }

uint8_t GameWorld::get_player_zone(uint16_t player_id) const {
    return players.at(player_id).get_zone();
}

std::vector<uint16_t> GameWorld::players_in_zone(uint8_t zone) const {
    std::vector<uint16_t> ids;
    for (const auto& [id, player]: players) {
        if (player.get_zone() == zone)
            ids.push_back(id);
    }
    return ids;
}

ServerResponseDTO GameWorld::move_player(uint16_t player_id, uint8_t direction) {
    Player& player = players.at(player_id);
    player.move(direction, config.player.player_step);
    return player.build_movement_dto();
}

ServerResponseDTO GameWorld::decrease_player_hp(uint16_t player_id, uint16_t damage) {
    Player& player = players.at(player_id);
    player.decrease_hp(damage);
    ServerResponseDTO response{};
    response.domain = DECREASE_HP;
    response.action = DECREASE_HP_ACT;
    response.status = STATUS_OK;
    response.hp = player.get_hp();
    return response;
}

ServerResponseDTO GameWorld::decrease_player_energy(uint16_t player_id, uint16_t reason) {
    Player& player = players.at(player_id);
    player.spend_energy(reason);
    ServerResponseDTO response{};
    response.domain = DECREASE_ENERGY;
    response.action = DECREASE_ENERGY_ACT;
    response.status = STATUS_OK;
    response.energy = player.get_energy();
    return response;
}

ServerResponseDTO GameWorld::increase_player_gold(uint16_t player_id, uint16_t amount) {
    Player& player = players.at(player_id);
    player.add_gold(amount);
    ServerResponseDTO response{};
    response.domain = INCREASE_GOLD;
    response.action = INCREASE_GOLD_ACT;
    response.status = STATUS_OK;
    response.gold = player.get_gold();
    return response;
}

void GameWorld::change_zone(uint16_t player_id, uint8_t new_zone) {
    Player& player = players.at(player_id);
    player.change_zone(new_zone, config.player.zone_spawn_x, config.player.zone_spawn_y);
}

ServerResponseDTO GameWorld::player_sleep(uint16_t player_id) {
    Player& player = players.at(player_id);
    bool slept = player.get_zone() == house.get_zone() && player.sleep(house.get_bed(player_id));

    ServerResponseDTO response{};
    response.domain = INTERACT;
    response.action = BED;
    response.status = slept ? STATUS_OK : STATUS_ERROR;
    response.message = slept ? "" : "Tenes que estar en tu cama para dormir";
    return response;
}

void GameWorld::restock_merchants() {
    for (auto& npc: npcs) npc->restock(rng);
}

ServerResponseDTO GameWorld::talk_to_npc(uint16_t player_id, uint16_t npc_id) const {
    const Player& player = players.at(player_id);
    if (npc_id < npcs.size() && player.get_zone() == MARKET &&
        npcs[npc_id]->is_near(player.get_x(), player.get_y(), config.npcs.interact_range))
        return npcs[npc_id]->build_greeting_dto();

    ServerResponseDTO response{};
    response.domain = INTERACT;
    response.action = MERCHANT;
    response.target_id = npc_id;
    response.message = "Tenes que acercarte al comerciante para hablarle";
    return response;
}

ServerResponseDTO GameWorld::send_npc_command(uint16_t player_id, const OperationDTO& dto) {
    Player& player = players.at(player_id);
    if (dto.target_id < npcs.size() && player.get_zone() == MARKET &&
        npcs[dto.target_id]->is_near(player.get_x(), player.get_y(), config.npcs.interact_range))
        return npcs[dto.target_id]->handle_command(player, dto.message);

    ServerResponseDTO response{};
    response.domain = CHAT;
    response.action = MERCHANT_CHAT;
    response.status = STATUS_ERROR;
    response.target_id = dto.target_id;
    response.gold = player.get_gold();
    response.items = player.get_inventory().to_dto();
    response.message = "Tenes que acercarte al comerciante para hablarle";
    return response;
}

ServerResponseDTO GameWorld::build_zone_snapshot(uint16_t player_id) const {
    const Player& player = players.at(player_id);

    ServerResponseDTO dto{};
    dto.domain = MAP;
    dto.action = player.get_zone();
    dto.actor_id = player_id;
    dto.hp = player.get_hp();
    dto.energy = player.get_energy();
    dto.gold = player.get_gold();
    dto.items = player.get_inventory().to_dto();
    for (const auto& [id, other]: players) {
        if (other.get_zone() == player.get_zone())
            dto.entities.push_back(other.to_entity_dto());
    }
    for (const auto& enemy: enemies) {
    if (enemy->get_zone() == player.get_zone())
        dto.entities.push_back(enemy->to_entity_dto());
    }
    if (player.get_zone() == MARKET) {
        for (const auto& npc: npcs) dto.entities.push_back(npc->to_entity_dto());
    }
    if (player.get_zone() == house.get_zone()) {
        for (const auto& [owner_id, bed]: house.get_beds())
            dto.entities.push_back(bed.to_entity_dto());
    }
    if (player.get_zone() == FARM) {
        for (const EntityDTO& soil: farm_land.to_entity_dtos())
            dto.entities.push_back(soil);
    }
    return dto;
}

ServerResponseDTO GameWorld::build_player_chat(uint16_t sender_id, const OperationDTO& dto) const {
    ServerResponseDTO message{};
    message.domain = CHAT;
    message.action = PLAYER_CHAT;
    message.sub_action = dto.sub_action;
    message.actor_id = sender_id;
    message.target_id = dto.target_id;
    message.sender_name = players.at(sender_id).get_name();
    message.message = dto.message;
    return message;
}

void GameWorld::update(int ticks_to_advance) {
    // Frena antes del rango de ataque (que es por eje) para quedar seguro dentro
    const EnemyMovementConfig& movement = config.enemies.movement;
    const float stop_distance = config.enemies.attack_range * movement.chase_stop_ratio;
    for (auto& enemy: enemies) {
        // Solo persiguen los que pegan cuerpo a cuerpo (la calavera no)
        const Player* target =
                melee_damage(enemy->get_kind()) > 0 ? chase_target(*enemy) : nullptr;
        if (target)
            enemy->chase(target->get_x(), target->get_y(), ticks_to_advance, stop_distance,
                         movement);
        else
            enemy->wander(ticks_to_advance, rng, movement);
    }
    enemies_attack(ticks_to_advance);

    new_day_started = false;
    fainted_at_night.clear();
    int previous_ten = clock.get_day_time().minute / 10;
    clock.update_time(ticks_to_advance);

    if (clock.is_day_over()) {
        for (const auto& [id, player]: players) {
            if (!player.is_sleeping_right_now() && !player.is_unconscious())
                fainted_at_night.push_back(player.get_name());
        }
    }

    if (clock.is_day_over() || all_players_ready()) {
        // Se calcula antes de restaurar, porque restore_players_stats les devuelve vida.
        std::unordered_set<uint16_t> fainted = unconscious_players();
        restore_players_stats();
        clock.start_new_day();
        wake_up_players(fainted);
        restock_merchants();  // los comerciantes rotan lo que ofrecen
        farm_land.advance_day();  // crecen los cultivos regados y se secan todos
        new_day_started = true;
    }

    int current_ten = clock.get_day_time().minute / 10;
    minute_is_10_multiple = previous_ten != current_ten;
}

bool GameWorld::all_players_ready() const {
    for (const auto& [id, player]: players) {
        if (!player.is_sleeping_right_now() && !player.is_unconscious())
            return false;
    }
    return !players.empty();
}

bool GameWorld::is_minute_10_multiple() const { return minute_is_10_multiple; }

ServerResponseDTO GameWorld::build_time_change() const {
    DayTime time = clock.get_day_time();
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = TIME_UPDATE;
    dto.day = time.day;
    dto.hour = time.hour;
    dto.minute = time.minute;

    return dto;
}

std::vector<ServerResponseDTO> GameWorld::build_stats_updates() const {
    std::vector<ServerResponseDTO> updates;
    for (const auto& [id, player]: players) {
        updates.push_back(player.build_stats_dto());
    }
    return updates;
}

bool GameWorld::has_zone_changed() const { return zone_changed; }

bool GameWorld::has_loot_changed() const { return loot_changed; }

const std::unordered_set<uint16_t>& GameWorld::get_hurt_players() const { return hurt_players; }

uint16_t GameWorld::melee_damage(uint8_t kind) const {
    switch (kind) {
        case MONSTER_SKELETON:
            return config.enemies.skeleton.damage;
        case MONSTER_ORC:
            return config.enemies.orc.damage;
        case MONSTER_VAMPIRE_FEMALE:
            return config.enemies.vampire_female.damage;
        case MONSTER_VAMPIRE_MALE:
            return config.enemies.vampire_male.damage;
        default:
            return 0;
    }
}

void GameWorld::enemies_attack(int ticks) {
    hurt_players.clear();
    for (auto& enemy: enemies) {
        enemy->cool_down(ticks);
        const uint16_t damage = melee_damage(enemy->get_kind());
        if (damage == 0 || !enemy->can_attack())
            continue;
        for (auto& [id, player]: players) {
            if (player.get_zone() == enemy->get_zone() && !player.is_unconscious() &&
                enemy->is_near(player.get_x(), player.get_y(), config.enemies.attack_range)) {
                player.decrease_hp(damage);
                hurt_players.insert(id);
                enemy->start_attack_cooldown(config.enemies.attack_cooldown_ticks);
                break;
            }
        }
    }
}

ServerResponseDTO GameWorld::build_stats_update(uint16_t player_id) const {
    return players.at(player_id).build_stats_dto();
}

uint8_t GameWorld::return_player_to_farm(uint16_t player_id) {
    Player& player = players.at(player_id);
    const uint8_t previous_zone = player.get_zone();
    // No se restaura nada aca: queda desmayado hasta que empiece el dia nuevo
    // (restore_players_stats le devuelve la mitad y wake_up_players lo deja en la granja).
    player.change_zone(FARM, config.player.zone_spawn_x, config.player.zone_spawn_y);
    return previous_zone;
}

bool GameWorld::is_player_unconscious(uint16_t player_id) const {
    return players.at(player_id).is_unconscious();
}

void GameWorld::restore_players_stats() {
    for (auto& [id, player]: players) {
        if (!player.is_unconscious() && player.is_sleeping_right_now())
            player.restore_full();
        else
            player.restore_half();
    }
}

std::unordered_set<uint16_t> GameWorld::unconscious_players() const {
    std::unordered_set<uint16_t> ids;
    for (const auto& [id, player]: players) {
        if (player.is_unconscious())
            ids.insert(id);
    }
    return ids;
}

void GameWorld::wake_up_players(const std::unordered_set<uint16_t>& fainted) {
    for (auto& [id, player]: players) {
        if (fainted.contains(id))
            continue;  // los desmayados se despiertan en la granja, donde quedaron
        const Bed& bed = house.get_bed(id);
        player.change_zone(house.get_zone(), bed.get_x(), bed.get_y());
    }
}

bool GameWorld::is_player_sleeping(uint16_t player_id) const {
    return players.at(player_id).is_sleeping_right_now();
}

bool GameWorld::is_new_day() const { return this->new_day_started; }

std::string GameWorld::get_player_name(uint16_t player_id) const {
    auto it = players.find(player_id);
    if (it != players.end()) {
        return it->second.get_name();
    }
    return "";
}

std::unordered_map<std::string, uint16_t> GameWorld::get_active_players() const {
    std::unordered_map<std::string, uint16_t> active_map;
    for (const auto& [id, player]: players) {
        active_map[player.get_name()] = id;
    }
    return active_map;
}

ServerResponseDTO GameWorld::build_rest_notice(uint16_t player_id) const {
    size_t ready = 0;
    for (const auto& [id, player]: players) {
        if (player.is_sleeping_right_now() || player.is_unconscious())
            ready++;
    }

    const Player& player = players.at(player_id);
    std::string action = player.is_unconscious() ? " se desmayo (" : " se fue a dormir (";

    ServerResponseDTO notice{};
    notice.domain = SERVER_IMPULSE;
    notice.action = CHAT_UPDATE;
    notice.sender_name = player.get_name();
    notice.message = notice.sender_name + action + std::to_string(ready) + "/" +
                     std::to_string(players.size()) + ")";
    return notice;
}

ServerResponseDTO GameWorld::build_player_update(uint16_t player_id) const {
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = ENTITY_UPDATE;
    dto.entities.push_back(players.at(player_id).to_entity_dto());
    return dto;
}

void GameWorld::drop_item(uint8_t zone, uint16_t x, uint16_t y, const Item& item) {
    loot.push_back(LootDrop{.id = next_loot_id++, .zone = zone, .pos_x = x, .pos_y = y, .item = item});
}

ServerResponseDTO GameWorld::build_loot_update(uint8_t zone) const {
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = LOOT_UPDATE;
    for (const LootDrop& drop: loot) {
        if (drop.zone == zone)
            dto.loot.push_back(drop.to_dto());
    }
    return dto;
}

ServerResponseDTO GameWorld::pick_up_loot(uint16_t player_id, uint16_t loot_id) {
    Player& player = players.at(player_id);

    ServerResponseDTO response{};
    response.domain = INTERACT;
    response.action = LOOT;
    response.status = STATUS_ERROR;
    response.target_id = loot_id;

    auto drop = std::find_if(loot.begin(), loot.end(),
                             [loot_id](const LootDrop& d) { return d.id == loot_id; });
    const uint16_t range = config.player.loot_pickup_range;
    const bool reachable = drop != loot.end() && drop->zone == player.get_zone() &&
                           std::abs(drop->pos_x - player.get_x()) <= range &&
                           std::abs(drop->pos_y - player.get_y()) <= range;
    if (reachable) {
        // add devuelve lo que no entro: si el inventario se llena, el resto queda en el piso
        const uint8_t left = player.get_inventory().add(drop->item.type, drop->item.quality,
                                                        drop->item.quantity);
        if (left < drop->item.quantity) {
            response.status = STATUS_OK;
            if (left == 0)
                loot.erase(drop);
            else
                drop->item.quantity = left;
        }
    }
    response.items = player.get_inventory().to_dto();
    return response;
}

ServerResponseDTO GameWorld::build_enemy_update(uint8_t zone) {
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = ENTITY_UPDATE;
    for (auto& enemy: enemies) {
        if (enemy->get_zone() == zone && enemy->has_moved()) {
            dto.entities.push_back(enemy->to_entity_dto());
            enemy->clear_moved();
        }
    }
    return dto;
}


std::vector<ServerResponseDTO> GameWorld::build_night_faint_notices() const {
    std::vector<ServerResponseDTO> notices;
    for (const std::string& name: fainted_at_night) {
        ServerResponseDTO notice{};
        notice.domain = SERVER_IMPULSE;
        notice.action = CHAT_UPDATE;
        notice.sender_name = name;
        notice.message = name + " se desmayo por no llegar a su cama a las 2:00";
        notices.push_back(notice);
    }
    return notices;
}

WorldSave GameWorld::build_save() const {
    WorldSave save{};
    save.day = clock.get_day_time().day;
    for (const auto& [id, player]: players) {
        save.players.push_back(player.to_save());
    }
    for (const auto& [name, player]: offline_players) {
        save.players.push_back(player);
    }
    save.tilled_tiles = farm_land.to_save();
    for (const LootDrop& drop: loot) {
        save.loot.push_back(LootSave{.zone = drop.zone,
                                     .x = drop.pos_x,
                                     .y = drop.pos_y,
                                     .item_type = drop.item.type,
                                     .quality = drop.item.quality,
                                     .quantity = drop.item.quantity});
    }
    return save;
}

void GameWorld::load_save(const WorldSave& save) {
    clock.set_day(save.day);
    farm_land.load(save.tilled_tiles, config.crops);
    loot.clear();
    for (const LootSave& drop: save.loot) {
        drop_item(drop.zone, drop.x, drop.y,
                  Item{.type = drop.item_type, .quality = drop.quality, .quantity = drop.quantity});
    }
    offline_players.clear();
    for (const PlayerSave& player: save.players) {
        offline_players[player.name] = player;
    }
}

ServerResponseDTO GameWorld::use_item(uint16_t player_id, uint16_t slot) {
    ServerResponseDTO response{};
    response.domain = INTERACT;
    response.action = INVENTORY;
    response.sub_action = OBJECT;
    response.target_id = slot;
    zone_changed = false;
    loot_changed = false;

    Player& player = players.at(player_id);
    Inventory& inventory = player.get_inventory();
    if (slot >= inventory.capacity() || !inventory.get(slot)) {
        response.status = STATUS_ERROR;
        response.message = "Item fuera de rango";
        return response;
    }

    // Si hay un cultivo maduro adelante, usar cualquier item lo cosecha
    if (try_harvest(player, response)) {
        response.items = inventory.to_dto();
        return response;
    }

    const Item item = *inventory.get(slot);
    using enum ItemCategory;
    switch (item_category(item.type)) {
        case TOOL:
            use_tool(player, item.type, response);
            break;
        case SEED:
            plant_seed(player, slot, item.type, response);
            break;
        default:
            response.status = STATUS_ERROR;
            response.message = "Item no usable";
            break;
    }

    response.items = inventory.to_dto();
    return response;
}

void GameWorld::use_tool(Player& player, uint16_t tool_type, ServerResponseDTO& response) {
    switch (tool_type) {
        case ITEM_SWORD:
            attack_enemy(player, response);
            break;
        case ITEM_SHOVEL:
            till_soil(player, response);
            break;
        case ITEM_WATERING_CAN:
            water_crop(player, response);
            break;
        default:
            response.status = STATUS_ERROR;
            response.message = "Todavia no implementado";
            break;
    }
}

void GameWorld::reward_kill(Player& killer, const Enemy& enemy) {
    std::bernoulli_distribution drops_gold(config.enemies.gold_drop_chance); // éxito (q dropee) = config.enemies.gold_drop_chance
    if (drops_gold(rng)) {                                                // fracaso ( q no dropee) = 1 - config.enemies.gold_drop_chance
        std::uniform_int_distribution<uint16_t> amount(config.enemies.min_gold_drop,
                                                       config.enemies.max_gold_drop);
        killer.add_gold(amount(rng));
    }

    if (const std::optional<Item> drop = enemy.roll_drop(rng)) {
        drop_item(enemy.get_zone(), enemy.get_x(), enemy.get_y(), *drop);
        loot_changed = true;
    }
}

void GameWorld::attack_enemy(Player& player, ServerResponseDTO& response) {
    const uint16_t damage = player.is_badly_hurt() ? config.player.sword_damage / 2
                                                   : config.player.sword_damage;
    bool hit = false;
    for (auto& enemy: enemies) {
        if (enemy->is_killable() && enemy->get_zone() == player.get_zone() &&
            enemy->is_near(player.get_x(), player.get_y(), config.player.sword_range)) {
            enemy->take_damage(damage);
            hit = true;
        }
    }

    if (!hit) {
        response.status = STATUS_ERROR;
        response.message = "No hay ningun enemigo cerca";
        return;
    }

    for (const auto& enemy: enemies)
        if (enemy->is_dead())
            reward_kill(player, *enemy);

    if (std::erase_if(enemies, [](const auto& enemy) { return enemy->is_dead(); }) > 0)
        zone_changed = true;
    player.decrease_hp(config.player.sword_hp_cost);  // pelear cuesta vida, no energia
    response.status = STATUS_OK;
}

std::optional<std::pair<uint16_t, uint16_t>> GameWorld::farm_tile_in_front(
        const Player& player, ServerResponseDTO& response) const {
    response.status = STATUS_ERROR;
    if (player.get_zone() != FARM) {
        response.message = "Solo se puede tratar la tierra en la granja";
        return std::nullopt;
    }

    const auto [tile_x, tile_y] = player.facing_tile();
    if (tile_x < 0 || tile_y < 0 || tile_x >= MAP_WIDTH / TILE_SIZE ||
        tile_y >= MAP_HEIGHT / TILE_SIZE) {
        response.message = "No se puede tratar la tierra ahi";
        return std::nullopt;
    }
    return std::pair{static_cast<uint16_t>(tile_x), static_cast<uint16_t>(tile_y)};
}

void GameWorld::till_soil(Player& player, ServerResponseDTO& response) {
    const auto tile = farm_tile_in_front(player, response);
    if (!tile)
        return;

    if (!farm_land.till(tile->first, tile->second)) {
        response.message = "Esa tierra ya esta tratada";
        return;
    }

    player.spend_energy(config.player.shovel_energy_cost);
    zone_changed = true;
    response.status = STATUS_OK;
    response.message = "Araste la tierra";
}

// Riega el cultivo de adelante: el proximo dia va a crecer.
void GameWorld::water_crop(Player& player, ServerResponseDTO& response) {
    const auto tile = farm_tile_in_front(player, response);
    if (!tile)
        return;

    if (!farm_land.water(tile->first, tile->second)) {
        response.message = "No hay nada para regar ahi";
        return;
    }
    player.spend_energy(config.player.watering_energy_cost);
    response.status = STATUS_OK;
    response.message = "Regaste el cultivo";
}

// Si el jugador tiene un cultivo maduro adelante, lo cosecha y devuelve true.
// Devuelve false si no hay nada para cosechar, para que el item haga su accion normal.
bool GameWorld::try_harvest(Player& player, ServerResponseDTO& response) {
    if (player.get_zone() != FARM)
        return false;
    const auto [tile_x, tile_y] = player.facing_tile();
    if (tile_x < 0 || tile_y < 0)
        return false;
    const auto tx = static_cast<uint16_t>(tile_x);
    const auto ty = static_cast<uint16_t>(tile_y);

    const std::optional<uint16_t> harvest = farm_land.mature_harvest(tx, ty);
    if (!harvest)
        return false;

    // Solo se saca de la tierra si entro en el inventario
    if (player.get_inventory().add(*harvest, QUALITY_BASE, 1) > 0) {
        response.status = STATUS_ERROR;
        response.message = "No tenes lugar en el inventario";
        return true;
    }
    farm_land.clear_crop(tx, ty);
    zone_changed = true;  // la parcela vuelve a verse vacia
    response.status = STATUS_OK;
    response.message = "Cosechaste " + item_name(*harvest);
    return true;
}

void GameWorld::plant_seed(Player& player, uint16_t slot, uint16_t seed_type,
                           ServerResponseDTO& response) {
    const auto tile = farm_tile_in_front(player, response);
    if (!tile)
        return;

    if (!farm_land.is_tilled(tile->first, tile->second)) {
        response.message = "Primero hay que arar la tierra";
        return;
    }

    const std::optional<Crop> crop = Crop::from_seed(seed_type, config.crops);
    if (!crop) {
        response.message = "Item no usable";
        return;
    }

    if (!farm_land.plant(tile->first, tile->second, *crop)) {
        response.message = "Ya hay algo plantado";
        return;
    }

    player.get_inventory().remove(slot, 1);
    zone_changed = true;
    response.status = STATUS_OK;
    response.message = "Plantaste " + item_name(seed_type);
}

const Player* GameWorld::chase_target(const Enemy& enemy) const {
    const Player* target = nullptr;
    float best_distance = config.enemies.movement.chase_radius;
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
