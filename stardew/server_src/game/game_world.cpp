#include "game_world.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "../../common_src/map_constants.h"
#include "../../common_src/protocol_constants.h"
#include "model/item.h"
#include "model/npcs/clint.h"
#include "model/npcs/marnie.h"
#include "model/npcs/pierre.h"
#include "model/npcs/robin.h"
using namespace Protocol_constants;
using namespace MapConstants;

GameWorld::GameWorld(const GameConfig& cfg, const WorldMap& map, const ZoneLayout& zones):
        config(cfg),
        map(map),
        zones(zones),
        rng(std::random_device{}()),
        house(zones.get_home(), cfg.house.beds, cfg.house.bed_width, cfg.house.bed_height),
        spawner(cfg.enemies),
        clock(cfg.server.ticks_per_second, cfg.day.real_minutes_per_day),
        minute_is_10_multiple(false),
        new_day_started(false),
        animals(cfg.animals, map.get_zone(zones.get_farm())),
        zone_changed(false),
        loot_changed(false) {
    npcs.push_back(std::make_unique<Marnie>(NPC_MARNIE, cfg.npcs.marnie.x, cfg.npcs.marnie.y,
                                            cfg.shop.marnie, cfg.prices, animals, rng));
    npcs.push_back(std::make_unique<Clint>(NPC_CLINT, cfg.npcs.clint.x, cfg.npcs.clint.y,
                                           cfg.shop.clint, cfg.prices));
    npcs.push_back(std::make_unique<Pierre>(NPC_PIERRE, cfg.npcs.pierre.x, cfg.npcs.pierre.y,
                                            cfg.shop.pierre, cfg.prices));
    npcs.push_back(std::make_unique<Robin>(NPC_ROBIN, cfg.npcs.robin.x, cfg.npcs.robin.y,
                                           cfg.shop.robin, cfg.prices));
    restock_merchants();
    restock_chests();
}

void GameWorld::add_player(uint16_t player_id, const std::string& name,
                           std::vector<SkinLayerDTO> skin) {
    auto saved = offline_players.find(name);
    if (saved != offline_players.end()) {
        players.emplace(player_id, Player(player_id, saved->second, zones.get_farm(),
                                          config.player.spawn_x, config.player.spawn_y,
                                          config.player.initial_hp, config.player.initial_energy));
        offline_players.erase(saved);
    } else {
        std::uniform_int_distribution<uint16_t> gold_dist(config.player.min_initial_gold,
                                                          config.player.max_initial_gold);
        uint16_t initial_gold = gold_dist(rng);
        players.emplace(player_id, Player(player_id, name, zones.get_farm(), config.player.spawn_x,
                                          config.player.spawn_y, config.player.initial_hp,
                                          config.player.initial_energy, initial_gold, skin));
    }
    const Zone& farm = map.get_zone(zones.get_farm());
    players.at(player_id).clamp_position(farm.get_cols() * TILE_SIZE, farm.get_rows() * TILE_SIZE);
    house.assign_bed(player_id);
}

void GameWorld::remove_player(uint16_t player_id) {
    const Player& player = players.at(player_id);
    offline_players[player.get_name()] = player.to_save();
    players.erase(player_id);
    house.free_bed(player_id);
    refresh_mine_levels();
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
    const Zone& zone = map.get_zone(player.get_zone());
    player.clamp_position(zone.get_cols() * TILE_SIZE, zone.get_rows() * TILE_SIZE);
    take_warp(player_id);
    return player.build_movement_dto();
}

void GameWorld::take_warp(uint16_t player_id) {
    const Player& player = players.at(player_id);
    const Zone& zone = map.get_zone(player.get_zone());
    const int tile_x = (player.get_x() + PLAYER_WIDTH / 2) / TILE_SIZE;
    const int tile_y = (player.get_y() + PLAYER_HEIGHT - 1) / TILE_SIZE;
    const std::vector<Warp>& warps = zone.get_warps();
    auto warp = std::find_if(warps.begin(), warps.end(), [tile_x, tile_y](const Warp& w) {
        return w.x == tile_x && w.y == tile_y;
    });
    if (warp == warps.end())
        return;
    const int destination = map.zone_index(warp->to_zone);
    if (destination == -1)
        return;
    change_zone(player_id, static_cast<uint8_t>(destination),
                static_cast<uint16_t>(warp->to_x * TILE_SIZE),
                static_cast<uint16_t>(warp->to_y * TILE_SIZE));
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
    change_zone(player_id, new_zone, config.player.zone_spawn_x, config.player.zone_spawn_y);
}

void GameWorld::change_zone(uint16_t player_id, uint8_t new_zone, uint16_t x, uint16_t y) {
    Player& player = players.at(player_id);
    player.change_zone(new_zone, x, y);
    const Zone& zone = map.get_zone(new_zone);
    player.clamp_position(zone.get_cols() * TILE_SIZE, zone.get_rows() * TILE_SIZE);
    refresh_mine_levels();
}

void GameWorld::refresh_mine_levels() {
    const std::vector<uint8_t>& levels = zones.get_mine_levels();
    for (size_t depth = 0; depth < levels.size(); depth++) {
        const uint8_t zone = levels[depth];
        const bool occupied = !players_in_zone(zone).empty();
        if (occupied && !populated_levels.contains(zone)) {
            spawner.populate(map.get_zone(zone), zone, static_cast<int>(depth), next_enemy_id, rng,
                             enemies);
            populated_levels.insert(zone);
        } else if (!occupied && populated_levels.erase(zone) > 0) {
            std::erase_if(enemies, [zone](const auto& enemy) { return enemy->get_zone() == zone; });
            std::erase_if(fallen, [zone](const auto& enemy) { return enemy->get_zone() == zone; });
        }
    }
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
    if (npc_id < npcs.size() && player.get_zone() == zones.get_market() &&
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
    if (dto.target_id < npcs.size() && player.get_zone() == zones.get_market() &&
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
    if (player.get_zone() == zones.get_market()) {
        for (const auto& npc: npcs) dto.entities.push_back(npc->to_entity_dto());
    }
    if (player.get_zone() == house.get_zone()) {
        for (const auto& [owner_id, bed]: house.get_beds())
            dto.entities.push_back(bed.to_entity_dto());
    }
    if (player.get_zone() == zones.get_farm()) {
        for (const EntityDTO& soil: farm_land.to_entity_dtos()) dto.entities.push_back(soil);
        for (const StorageChest& chest: chests) dto.entities.push_back(chest.to_entity_dto());
        for (const EntityDTO& animal: animals.to_entity_dtos()) dto.entities.push_back(animal);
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
        const Player* target = enemy->melee_damage() > 0 ? chase_target(*enemy) : nullptr;
        if (target)
            enemy->chase(target->get_x(), target->get_y(), ticks_to_advance, stop_distance,
                         movement);
        else
            enemy->wander(ticks_to_advance, rng, movement);
    }
    enemies_attack(ticks_to_advance);
    revive_fallen(ticks_to_advance);
    animals.update(ticks_to_advance, rng);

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
        restore_players_stats();
        clock.start_new_day();
        wake_up_players();
        restock_merchants();
        restock_chests();
        crops_withered_today = farm_land.advance_day();
        crops_thirsty_today = farm_land.thirsty_crops();
        const AnimalsDayResult animals_day = animals.advance_day();
        for (const auto& [egg_x, egg_y]: animals_day.eggs)  // la gallina deja el huevo al lado
            drop_item(zones.get_farm(), egg_x, egg_y,
                      Item{.type = ITEM_EGG, .quality = QUALITY_BASE, .quantity = 1});
        cows_ready_today = animals_day.cows_ready;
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

void GameWorld::enemies_attack(int ticks) {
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
                enemy->start_attack_cooldown(config.enemies.attack_cooldown_ticks);
                break;
            }
        }
    }
}

ServerResponseDTO GameWorld::build_stats_update(uint16_t player_id) const {
    return players.at(player_id).build_stats_dto();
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

void GameWorld::wake_up_players() {
    const Zone& home = map.get_zone(house.get_zone());
    for (auto& [id, player]: players) {
        const Bed& bed = house.get_bed(id);
        player.change_zone(house.get_zone(), bed.get_x(), bed.get_y());
        player.clamp_position(home.get_cols() * TILE_SIZE, home.get_rows() * TILE_SIZE);
    }
    refresh_mine_levels();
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
    loot.push_back(
            LootDrop{.id = next_loot_id++, .zone = zone, .pos_x = x, .pos_y = y, .item = item});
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

void GameWorld::restock_chests() {
    std::erase_if(loot, [this](const LootDrop& d) {
        return d.zone == zones.get_mine_levels().front() && d.item.type == ITEM_CHEST;
    });
    std::uniform_int_distribution<uint16_t> x(config.chests.min_x, config.chests.max_x);
    std::uniform_int_distribution<uint16_t> y(config.chests.min_y, config.chests.max_y);
    for (uint16_t i = 0; i < config.chests.per_day; i++)
        drop_item(zones.get_mine_levels().front(), x(rng), y(rng),
                  Item{.type = ITEM_CHEST, .quality = QUALITY_BASE, .quantity = 1});
    loot_changed = true;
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
    if (reachable && drop->zone == zones.get_mine_levels().front() &&
        drop->item.type == ITEM_CHEST) {
        std::uniform_int_distribution<uint16_t> gold(config.chests.min_gold,
                                                     config.chests.max_gold);
        const uint16_t amount = gold(rng);
        player.add_gold(amount);
        loot.erase(drop);
        response.status = STATUS_OK;
        response.message = "Abriste un cofre: +" + std::to_string(amount) + " de oro";
    } else if (reachable) {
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
    for (const StorageChest& chest: chests) {
        save.chests.push_back(ChestSave{
                .x = chest.get_x(), .y = chest.get_y(), .items = chest.get_inventory().to_dto()});
    }
    save.animals = animals.to_save();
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
    if (std::none_of(loot.begin(), loot.end(), [this](const LootDrop& d) {
            return d.zone == zones.get_mine_levels().front() && d.item.type == ITEM_CHEST;
        }))
        restock_chests();
    animals.load(save.animals);
    chests.clear();
    next_chest_id = 0;
    for (const ChestSave& saved: save.chests) {
        StorageChest& chest =
                chests.emplace_back(next_chest_id++, saved.x, saved.y, config.storage_chests.slots);
        Inventory& inventory = chest.get_inventory();
        for (size_t i = 0; i < saved.items.size() && i < inventory.capacity(); i++) {
            const InventorySlotDTO& slot = saved.items[i];
            if (slot.item_id != ITEM_NONE && slot.quantity > 0)
                inventory.set(i, Item{.type = slot.item_id,
                                      .quality = slot.quality,
                                      .quantity = slot.quantity});
        }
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
    if (slot >= inventory.capacity()) {
        response.status = STATUS_ERROR;
        response.message = "Item fuera de rango";
        response.items = inventory.to_dto();
        return response;
    }

    if (try_milk(player, response)) {
        response.items = inventory.to_dto();
        return response;
    }

    // Si hay un cultivo maduro adelante, usar cualquier item lo cosecha
    if (inventory.get(slot) && try_harvest(player, response)) {
        response.items = inventory.to_dto();
        return response;
    }

    if (!inventory.get(slot)) {
        response.status = STATUS_ERROR;
        response.items = inventory.to_dto();
        return response;
    }

    const Item item = *inventory.get(slot);
    if (item.type == ITEM_CHEST) {
        place_chest(player, slot, response);
        response.items = inventory.to_dto();
        return response;
    }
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
    std::bernoulli_distribution drops_gold(
            config.enemies.gold_drop_chance);  // éxito (q dropee) = config.enemies.gold_drop_chance
    if (drops_gold(rng)) {  // fracaso ( q no dropee) = 1 - config.enemies.gold_drop_chance
        std::uniform_int_distribution<uint16_t> amount(config.enemies.min_gold_drop,
                                                       config.enemies.max_gold_drop);
        killer.add_gold(amount(rng));
    }

    if (const std::optional<Item> drop = enemy.roll_drop(rng)) {
        drop_item(enemy.get_zone(), enemy.get_x(), enemy.get_y(), *drop);
        loot_changed = true;
    }
}

void GameWorld::remove_dead_enemies() {
    auto first_dead = std::stable_partition(enemies.begin(), enemies.end(),
                                            [](const auto& enemy) { return !enemy->is_dead(); });
    if (first_dead == enemies.end())
        return;
    for (auto it = first_dead; it != enemies.end(); ++it) {
        if ((*it)->can_revive())
            fallen.push_back(std::move(*it));
    }
    enemies.erase(first_dead, enemies.end());
    zone_changed = true;
}

void GameWorld::revive_fallen(int ticks) {
    for (auto& enemy: fallen) {
        if (!enemy->is_reviving() && has_hurt_player_near(*enemy))
            enemy->start_revival(config.enemies.vampire_revive_ticks);
        if (enemy->advance_revival(ticks)) {
            enemies.push_back(std::move(enemy));
            zone_changed = true;
        }
    }
    std::erase(fallen, nullptr);
}

bool GameWorld::has_hurt_player_near(const Enemy& enemy) const {
    return std::any_of(players.begin(), players.end(), [this, &enemy](const auto& entry) {
        const Player& player = entry.second;
        return player.get_zone() == enemy.get_zone() &&
               (player.is_badly_hurt() || player.is_unconscious()) &&
               enemy.is_near(player.get_x(), player.get_y(), config.enemies.vampire_revive_range);
    });
}

void GameWorld::attack_enemy(Player& player, ServerResponseDTO& response) {
    const uint16_t damage =
            player.is_badly_hurt() ? config.player.sword_damage / 2 : config.player.sword_damage;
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

    remove_dead_enemies();
    player.decrease_hp(config.player.sword_hp_cost);  // pelear cuesta vida, no energia
    response.status = STATUS_OK;
}

std::optional<std::pair<uint16_t, uint16_t>> GameWorld::farm_tile_in_front(
        const Player& player, ServerResponseDTO& response) const {
    response.status = STATUS_ERROR;
    if (player.get_zone() != zones.get_farm()) {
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

    if (chest_at_tile(tile->first, tile->second)) {
        response.message = "Ahi hay un cofre";
        return;
    }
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

    if (!farm_land.water(tile->first, tile->second, clock.minutes_today())) {
        response.message = "No hay nada para regar ahi";
        return;
    }
    player.spend_energy(config.player.watering_energy_cost);
    zone_changed = true;  // la parcela pasa a verse regada
    response.status = STATUS_OK;
    response.message = "Regaste el cultivo";
}

// Si el jugador tiene un cultivo maduro adelante, lo cosecha y devuelve true.
// Devuelve false si no hay nada para cosechar, para que el item haga su accion normal.
bool GameWorld::try_harvest(Player& player, ServerResponseDTO& response) {
    if (player.get_zone() != zones.get_farm())
        return false;
    const auto [tile_x, tile_y] = player.facing_tile();
    if (tile_x < 0 || tile_y < 0)
        return false;
    const auto tx = static_cast<uint16_t>(tile_x);
    const auto ty = static_cast<uint16_t>(tile_y);

    if (farm_land.clear_withered(tx, ty)) {  // el cultivo seco no da nada: solo se saca
        zone_changed = true;
        response.status = STATUS_OK;
        response.message = "Sacaste el cultivo reseco";
        return true;
    }

    const std::optional<Item> harvest =
            farm_land.mature_harvest(tx, ty, clock.minutes_today(), config.crop_quality, rng);
    if (!harvest)
        return false;

    // Solo se saca de la tierra si entro en el inventario
    if (player.get_inventory().add(harvest->type, harvest->quality, harvest->quantity) > 0) {
        response.status = STATUS_ERROR;
        response.message = "No tenes lugar en el inventario";
        return true;
    }
    farm_land.clear_crop(tx, ty);
    zone_changed = true;  // la parcela vuelve a verse vacia
    response.status = STATUS_OK;
    response.message = "Cosechaste " + item_name(harvest->type);
    if (harvest->quality != QUALITY_BASE)
        response.message += " (" + quality_name(harvest->quality) + ")";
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

StorageChest* GameWorld::chest_at_tile(uint16_t tile_x, uint16_t tile_y) {
    for (StorageChest& chest: chests) {
        if (chest.get_x() == tile_x * TILE_SIZE && chest.get_y() == tile_y * TILE_SIZE)
            return &chest;
    }
    return nullptr;
}

void GameWorld::place_chest(Player& player, uint16_t slot, ServerResponseDTO& response) {
    response.status = STATUS_ERROR;
    if (player.get_zone() != zones.get_farm()) {
        response.message = "Los cofres solo se pueden colocar en la granja";
        return;
    }
    const auto tile = farm_tile_in_front(player, response);
    if (!tile)
        return;
    if (farm_land.is_tilled(tile->first, tile->second)) {
        response.message = "No se puede colocar un cofre sobre tierra arada";
        return;
    }
    if (chest_at_tile(tile->first, tile->second)) {
        response.message = "Ahi ya hay un cofre";
        return;
    }

    chests.emplace_back(next_chest_id++, static_cast<uint16_t>(tile->first * TILE_SIZE),
                        static_cast<uint16_t>(tile->second * TILE_SIZE),
                        config.storage_chests.slots);
    player.get_inventory().remove(slot, 1);
    zone_changed = true;
    response.status = STATUS_OK;
    response.message = "Colocaste un cofre";
}

ServerResponseDTO GameWorld::chest_action(uint16_t player_id, const OperationDTO& dto) {
    Player& player = players.at(player_id);
    Inventory& player_inventory = player.get_inventory();

    ServerResponseDTO response{};
    response.domain = INTERACT;
    response.action = CHEST;
    response.status = STATUS_ERROR;
    response.sub_action = dto.sub_action;
    response.target_id = dto.sub_target_id;

    auto chest = std::find_if(chests.begin(), chests.end(), [&dto](const StorageChest& c) {
        return c.get_id() == dto.sub_target_id;
    });
    if (chest == chests.end() || player.get_zone() != zones.get_farm() ||
        !chest->is_near(player.get_x(), player.get_y(), config.storage_chests.interact_range)) {
        response.message = "No hay ningun cofre cerca";
        response.items = player_inventory.to_dto();
        return response;
    }

    Inventory& chest_inventory = chest->get_inventory();
    std::string error;
    bool ok = false;
    switch (dto.sub_action) {
        case CHEST_OPEN:
            ok = true;
            break;
        case CHEST_STORE:  // target_id = slot del inventario del jugador
            ok = move_items(player_inventory, dto.target_id, chest_inventory, dto.moved_quantity,
                            "El cofre esta lleno", error);
            break;
        case CHEST_TAKE:  // target_id = slot del cofre
            ok = move_items(chest_inventory, dto.target_id, player_inventory, dto.moved_quantity,
                            "No tenes lugar en el inventario", error);
            break;
        default:
            error = "Accion de cofre invalida";
            break;
    }

    response.status = ok ? STATUS_OK : STATUS_ERROR;
    response.message = error;
    response.chest_items = chest_inventory.to_dto();
    response.items = player_inventory.to_dto();
    return response;
}

bool GameWorld::try_milk(Player& player, ServerResponseDTO& response) {
    if (player.get_zone() != zones.get_farm())
        return false;
    const auto [tile_x, tile_y] = player.facing_tile();
    const int center_x = tile_x * TILE_SIZE + TILE_SIZE / 2;
    const int center_y = tile_y * TILE_SIZE + TILE_SIZE / 2;
    Animal* cow = animals.ready_cow_near(center_x, center_y, config.animals.milk_range);
    if (!cow)
        return false;  // no hay vaca lista adelante: el item hace lo de siempre

    if (player.get_inventory().add(ITEM_MILK, QUALITY_BASE, 1) > 0) {
        response.status = STATUS_ERROR;
        response.message = "No tenes lugar en el inventario";
        return true;
    }
    cow->collect();
    player.spend_energy(config.animals.milking_energy_cost);
    zone_changed = true;  // la vaca deja de verse lista
    response.status = STATUS_OK;
    response.message = "Sacaste leche de la vaca";
    return true;
}

std::vector<ServerResponseDTO> GameWorld::build_farm_notices() const {
    std::vector<std::string> messages;
    if (cows_ready_today > 0)
        messages.push_back(cows_ready_today == 1 ? "Hay una vaca lista para ordenar" :
                                                   "Hay " + std::to_string(cows_ready_today) +
                                                           " vacas listas para ordenar");
    if (crops_withered_today > 0)
        messages.push_back(crops_withered_today == 1 ?
                                   "Se reseco un cultivo por falta de riego" :
                                   "Se resecaron " + std::to_string(crops_withered_today) +
                                           " cultivos por falta de riego");
    if (crops_thirsty_today > 0)
        messages.push_back(crops_thirsty_today == 1 ? "Hay un cultivo que necesita riego" :
                                                      "Hay " + std::to_string(crops_thirsty_today) +
                                                              " cultivos que necesitan riego");

    std::vector<ServerResponseDTO> notices;
    for (const std::string& message: messages) {
        ServerResponseDTO notice{};
        notice.domain = SERVER_IMPULSE;
        notice.action = CHAT_UPDATE;
        notice.sub_action = PUBLIC_CHAT;
        notice.sender_name = "Granja";
        notice.message = message;
        notices.push_back(notice);
    }
    return notices;
}

ServerResponseDTO GameWorld::build_animal_update() {
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = ENTITY_UPDATE;
    dto.entities = animals.take_moved();
    return dto;
}

bool GameWorld::take_animals_changed() { return animals.take_changed(); }

uint8_t GameWorld::get_farm_zone() const { return zones.get_farm(); }
