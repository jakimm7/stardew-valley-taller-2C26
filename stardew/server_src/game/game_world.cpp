#include "game_world.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>
#include <utility>

#include "../../common_src/map_constants.h"
#include "../../common_src/protocol_constants.h"
#include "model/item.h"
#include "model/npcs/clint.h"
#include "model/npcs/marnie.h"
#include "model/npcs/pierre.h"
#include "model/npcs/robin.h"

#include "rock_spawner.h"
using namespace Protocol_constants;
using namespace MapConstants;

namespace {
constexpr int MAX_CHEST_TILE_TRIES = 50;
constexpr int WARP_REACH_TILES = 2;

ServerResponseDTO combat_notice(uint16_t player_id, const std::string& message) {
    ServerResponseDTO notice{};
    notice.domain = SERVER_IMPULSE;
    notice.action = CHAT_UPDATE;
    notice.sub_action = PUBLIC_CHAT;
    notice.actor_id = player_id;
    notice.sender_name = "Centro comunitario";
    notice.message = message;
    return notice;
}

std::pair<uint16_t, uint16_t> npc_position(const Zone& market, const std::string& type,
                                           uint16_t fallback_x, uint16_t fallback_y) {
    for (const EntityPlacement& e: market.get_entities()) {
        if (e.type == type) {
            const int x = e.x * TILE_SIZE + (TILE_SIZE - PLAYER_WIDTH) / 2;
            const int y = std::max(0, e.y * TILE_SIZE + TILE_SIZE - PLAYER_HEIGHT);
            return {static_cast<uint16_t>(x), static_cast<uint16_t>(y)};
        }
    }
    return {fallback_x, fallback_y};
}

// Si no se puede pisar (mapas guardados cuando la cama bloqueaba), no se podria dormir en ella
std::vector<BedPosition> beds_from_map(const Zone& home) {
    std::vector<BedPosition> beds;
    for (const EntityPlacement& e: home.get_entities()) {
        if (e.type == BED_ENTITY && home.is_walkable(e.x, e.y + 1))
            beds.push_back(BedPosition{.x = static_cast<uint16_t>(e.x * TILE_SIZE),
                                       .y = static_cast<uint16_t>(e.y * TILE_SIZE)});
    }
    return beds;
}
}  // namespace

GameWorld::GameWorld(const GameConfig& cfg, const WorldMap& map, const ZoneLayout& zones):
        config(cfg),
        map(map),
        zones(zones),
        rng(std::random_device{}()),
        house(zones.get_home(), cfg.house, beds_from_map(map.get_zone(zones.get_home()))),
        market(cfg.community_center.money),
        decorations(cfg.house.furniture),
        mine(cfg, map, zones),
        clock(cfg.server.ticks_per_second, cfg.day.real_minutes_per_day),
        minute_is_10_multiple(false),
        new_day_started(false),
        farm(cfg, zones.get_farm(), map.get_zone(zones.get_farm())),
        community_center(cfg.community_center, cfg.prices),
        animals(cfg.animals, map.get_zone(zones.get_farm())),
        gifts(cfg.gifts, cfg.server.ticks_per_second),
        zone_changed(false),
        loot_changed(false) {
    const Zone& market_zone = map.get_zone(zones.get_market());
    const auto [marnie_x, marnie_y] =
            npc_position(market_zone, "npc_marnie", cfg.npcs.marnie.x, cfg.npcs.marnie.y);
    const auto [clint_x, clint_y] =
            npc_position(market_zone, "npc_clint", cfg.npcs.clint.x, cfg.npcs.clint.y);
    const auto [pierre_x, pierre_y] =
            npc_position(market_zone, "npc_pierre", cfg.npcs.pierre.x, cfg.npcs.pierre.y);
    const auto [robin_x, robin_y] =
            npc_position(market_zone, "npc_robin", cfg.npcs.robin.x, cfg.npcs.robin.y);

    npcs.push_back(std::make_unique<Marnie>(NPC_MARNIE, marnie_x, marnie_y, cfg.shop.marnie,
                                            cfg.prices, market, animals, rng));
    npcs.push_back(std::make_unique<Clint>(NPC_CLINT, clint_x, clint_y, cfg.shop.clint, cfg.prices,
                                           market));
    npcs.push_back(std::make_unique<Pierre>(NPC_PIERRE, pierre_x, pierre_y, cfg.shop.pierre,
                                            cfg.prices, market));
    npcs.push_back(std::make_unique<Robin>(NPC_ROBIN, robin_x, robin_y, cfg.shop.robin, cfg.prices,
                                           market));
    restock_merchants();
    restock_chests();
}

void GameWorld::add_player(uint16_t player_id, const std::string& name,
                           std::vector<SkinLayerDTO> skin) {
    const Zone& farm = map.get_zone(zones.get_farm());
    const auto spawn_x = static_cast<uint16_t>(farm.get_spawn_x() * TILE_SIZE +
                                           (TILE_SIZE - PLAYER_WIDTH) / 2);
    const auto spawn_y = static_cast<uint16_t>(
            std::max(0, farm.get_spawn_y() * TILE_SIZE + TILE_SIZE - PLAYER_HEIGHT));
    auto saved = offline_players.find(name);
    if (saved != offline_players.end()) {
        players.emplace(player_id, Player(player_id, saved->second, zones.get_farm(),
                                          spawn_x, spawn_y,
                                          config.player.initial_hp, config.player.initial_energy));
        offline_players.erase(saved);
    } else {
        std::uniform_int_distribution<uint16_t> gold_dist(config.player.min_initial_gold,
                                                          config.player.max_initial_gold);
        uint16_t initial_gold = gold_dist(rng);
        players.emplace(player_id, Player(player_id, name, zones.get_farm(), spawn_x, spawn_y, config.player.initial_hp,
                                          config.player.initial_energy, initial_gold, skin));
    }
    players.at(player_id).clamp_position(farm.get_cols() * TILE_SIZE, farm.get_rows() * TILE_SIZE);
    auto spot = bed_spots.find(name);
    house.assign_bed(player_id, spot != bed_spots.end() ? std::optional<BedPosition>(spot->second) :
                                                          std::nullopt);
}

void GameWorld::remove_player(uint16_t player_id) {
    for (GiftDelivery& notice: gifts.cancel_for(player_id, players))
        gift_notices.push_back(std::move(notice));
    const Player& player = players.at(player_id);
    offline_players[player.get_name()] = player.to_save();
    players.erase(player_id);
    sent_hints.erase(player_id);
    house.free_bed(player_id);
    refresh_mine_levels();
}

bool GameWorld::has_player(uint16_t player_id) const { return players.contains(player_id); }

uint8_t GameWorld::get_player_zone(uint16_t player_id) const {
    return players.at(player_id).get_zone();
}

uint8_t GameWorld::get_player_direction(uint16_t player_id) const {
    return players.at(player_id).get_direction();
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
    const uint16_t previous_x = player.get_x();
    const uint16_t previous_y = player.get_y();
    const bool was_blocked = feet_blocked(player);
    player.move(direction, config.player.player_step, config.player.exhausted_percent);
    const Zone& zone = map.get_zone(player.get_zone());
    player.clamp_position(zone.get_cols() * TILE_SIZE, zone.get_rows() * TILE_SIZE);
    if (!was_blocked && feet_blocked(player))
        player.place_at(previous_x, previous_y);
    return player.build_movement_dto();
}

bool GameWorld::feet_blocked(const Player& player) const {
    const Zone& zone = map.get_zone(player.get_zone());
    const int left = (player.get_x() + FEET_INSET_X) / TILE_SIZE;
    const int right = (player.get_x() + PLAYER_WIDTH - 1 - FEET_INSET_X) / TILE_SIZE;
    const int top = (player.get_y() + PLAYER_HEIGHT - FEET_HEIGHT) / TILE_SIZE;
    const int bottom = (player.get_y() + PLAYER_HEIGHT - 1) / TILE_SIZE;
    for (int tile_y = top; tile_y <= bottom; tile_y++) {
        for (int tile_x = left; tile_x <= right; tile_x++) {
            if (!zone.is_walkable(tile_x, tile_y) ||
                mine.has_rock_at(player.get_zone(), tile_x, tile_y) ||
                decorations.blocks_walking(player.get_zone(), tile_x * TILE_SIZE,
                                           tile_y * TILE_SIZE, TILE_SIZE, TILE_SIZE))
                return true;
        }
    }
    return false;
}

ServerResponseDTO GameWorld::use_warp(uint16_t player_id, uint16_t warp_id) {
    ServerResponseDTO response{};
    response.domain = INTERACT;
    response.action = WARP;
    response.status = STATUS_ERROR;
    const Player& player = players.at(player_id);
    const std::vector<Warp>& warps = map.get_zone(player.get_zone()).get_warps();
    const int destination = warp_id < warps.size() ? map.zone_index(warps[warp_id].to_zone) : -1;
    if (destination == -1) {
        response.message = "Ahi no hay ninguna salida";
        return response;
    }
    const Warp& warp = warps[warp_id];
    if (!warp_in_reach(player, warp)) {
        response.message = "Tenes que acercarte para usar esa salida";
        return response;
    }
    change_zone_to_tile(player_id, static_cast<uint8_t>(destination), warp.to_x, warp.to_y);
    response.status = STATUS_OK;
    return response;
}

void GameWorld::change_zone_to_tile(uint16_t player_id, uint8_t zone, int tile_x, int tile_y) {
    const int x = tile_x * TILE_SIZE + (TILE_SIZE - PLAYER_WIDTH) / 2;
    const int y = std::max(0, tile_y * TILE_SIZE + TILE_SIZE - PLAYER_HEIGHT);
    change_zone(player_id, zone, static_cast<uint16_t>(x), static_cast<uint16_t>(y));
}

bool GameWorld::apply_cheat(uint16_t player_id, const OperationDTO& dto) {
    Player& player = players.at(player_id);
    switch (dto.action) {
        case SET_HP:
            player.set_hp(dto.cheat_amount);
            return true;
        case SET_ENERGY:
            player.set_energy(dto.cheat_amount);
            return true;
        case ADD_GOLD:
            player.add_gold(dto.cheat_amount);
            return true;
        case REMOVE_GOLD:
            player.remove_gold(dto.cheat_amount);
            return true;
        case COMPLETE_BUNDLE:
            return cheat_complete_bundle(dto.sub_action);
        case COMPLETE_ALL_BUNDLES:
            return cheat_complete_all_bundles();
        case COMPLETE_DUNGEON_LVL:
            return cheat_next_mine_level(player_id);
        case CARE_ALL_CROPS:
            return farm.water_all();
        case CARE_ALL_ANIMALS:
            return animals.care_all();
        default:
            return false;
    }
}

bool GameWorld::cheat_complete_bundle(uint8_t set_number) {
    if (set_number == 0)
        return false;
    RewardContext context(players, animals, market, rng);
    if (!community_center.force_complete(set_number - 1, context))
        return false;
    deliver_bundle_rewards(context);
    return true;
}

bool GameWorld::cheat_complete_all_bundles() {
    RewardContext context(players, animals, market, rng);
    if (!community_center.force_complete_all(context))
        return false;
    deliver_bundle_rewards(context);
    return true;
}

bool GameWorld::cheat_next_mine_level(uint16_t player_id) {
    const std::vector<uint8_t>& levels = zones.get_mine_levels();
    const auto current = std::find(levels.begin(), levels.end(), players.at(player_id).get_zone());
    if (current == levels.end() || std::next(current) == levels.end())
        return false;
    const uint8_t next = *std::next(current);
    const std::vector<Warp>& warps = map.get_zone(*current).get_warps();
    const auto stairs = std::find_if(warps.begin(), warps.end(), [this, next](const Warp& warp) {
        return map.zone_index(warp.to_zone) == next;
    });
    const Zone& level = map.get_zone(next);
    const bool has_stairs = stairs != warps.end();
    change_zone_to_tile(player_id, next, has_stairs ? stairs->to_x : level.get_spawn_x(),
                        has_stairs ? stairs->to_y : level.get_spawn_y());
    return true;
}

void GameWorld::deliver_bundle_rewards(const RewardContext& context) {
    for (const PendingDrop& drop: context.get_drops()) {
        drop_item(drop.zone, drop.pos_x, drop.pos_y, drop.item);
        loot_changed = true;
    }
    bundle_completed_pending = true;
    if (community_center.is_complete())
        center_completed_pending = true;
}

void GameWorld::change_zone(uint16_t player_id, uint8_t new_zone, uint16_t x, uint16_t y) {
    Player& player = players.at(player_id);
    if (mine.survived_room(player)) {
        if (std::optional<std::string> notice = community_center.record_room_survived(player_id))
            combat_notices.push_back(combat_notice(player_id, *notice));
    }
    player.change_zone(new_zone, x, y);
    const Zone& zone = map.get_zone(new_zone);
    player.clamp_position(zone.get_cols() * TILE_SIZE, zone.get_rows() * TILE_SIZE);
    refresh_mine_levels();
}

void GameWorld::refresh_mine_levels() { mine.refresh_levels(players, rng, loot); }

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
    if (npc_id < npcs.size() && can_talk_to(player, *npcs[npc_id]))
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
    if (dto.target_id < npcs.size() && can_talk_to(player, *npcs[dto.target_id]))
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
    for (const EntityDTO& enemy: mine.to_entity_dtos(player.get_zone()))
        dto.entities.push_back(enemy);
    if (player.get_zone() == zones.get_market()) {
        for (const auto& npc: npcs) dto.entities.push_back(npc->to_entity_dto());
    }
    if (player.get_zone() == house.get_zone()) {
        for (const auto& [owner_id, bed]: house.get_beds())
            dto.entities.push_back(bed.to_entity_dto());
    }
    for (const EntityDTO& decoration: decorations.to_entity_dtos(player.get_zone()))
        dto.entities.push_back(decoration);
    const std::vector<Warp>& warps = map.get_zone(player.get_zone()).get_warps();
    for (size_t i = 0; i < warps.size(); i++) {
        EntityDTO warp{};
        warp.entity_id = static_cast<uint16_t>(i);
        warp.type = ENTITY_TYPE_WARP;
        warp.pos_x = static_cast<uint16_t>(warps[i].x * TILE_SIZE);
        warp.pos_y = static_cast<uint16_t>(warps[i].y * TILE_SIZE);
        dto.entities.push_back(warp);
    }
    if (player.get_zone() == zones.get_farm()) {
        for (const EntityDTO& entity: farm.to_entity_dtos()) dto.entities.push_back(entity);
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
    mine.update(ticks_to_advance, players, rng);
    animals.update(ticks_to_advance, rng);
    for (GiftDelivery& notice: gifts.update(ticks_to_advance, players))
        gift_notices.push_back(std::move(notice));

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
        market.start_new_day();
        restock_chests();
        crops_withered_today = farm.advance_day();
        crops_thirsty_today = farm.thirsty_crops();
        const AnimalsDayResult animals_day = animals.advance_day();
        for (const auto& [egg_x, egg_y]: animals_day.eggs)  // la gallina deja el huevo al lado
            drop_item(zones.get_farm(), egg_x, egg_y,
                      Item{.type = ITEM_EGG, .quality = QUALITY_BASE, .quantity = 1});
        cows_ready_today = animals_day.cows_ready;
        new_day_started = true;
    }

    // En cada ventana de riego los cultivos vuelven a pedir agua (el dia nuevo ya avisa aparte)
    if (farm.update_time(clock.minutes_today()) && !new_day_started) {
        farm_refresh_pending = true;
        crops_thirsty_now = farm.thirsty_crops();
        thirst_notice_pending = crops_thirsty_now > 0;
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

bool GameWorld::has_zone_changed() const {
    return zone_changed || farm.has_changed() || mine.has_changed();
}

bool GameWorld::has_loot_changed() const { return loot_changed; }

const std::unordered_set<uint16_t>& GameWorld::get_hurt_players() const {
    return mine.get_hurt_players();
}

ServerResponseDTO GameWorld::build_stats_update(uint16_t player_id) const {
    return players.at(player_id).build_stats_dto();
}

ServerResponseDTO GameWorld::build_inventory_update(uint16_t player_id) const {
    return players.at(player_id).build_inventory_dto();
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

ServerResponseDTO GameWorld::build_chest_notice(const std::string& message) const {
    ServerResponseDTO notice{};
    notice.domain = SERVER_IMPULSE;
    notice.action = CHAT_UPDATE;
    notice.sub_action = PUBLIC_CHAT;
    notice.sender_name = "Cofre";
    notice.message = message;
    return notice;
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
    notice.sub_action = PUBLIC_CHAT;
    notice.sender_name = player.get_name();
    notice.message = notice.sender_name + action + std::to_string(ready) + "/" +
                     std::to_string(players.size()) + ")";
    return notice;
}

ServerResponseDTO GameWorld::build_presence_notice(uint16_t player_id, bool joined) const {
    const std::string& name = players.at(player_id).get_name();
    ServerResponseDTO notice{};
    notice.domain = SERVER_IMPULSE;
    notice.action = CHAT_UPDATE;
    notice.sub_action = PUBLIC_CHAT;
    notice.actor_id = player_id;
    notice.sender_name = "Partida";
    notice.message = name + (joined ? " se unio a la partida" : " se desconecto de la partida");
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
    const uint8_t first_level = zones.get_mine_levels().front();
    std::erase_if(loot, [first_level](const LootDrop& d) {
        return d.zone == first_level && d.item.type == ITEM_CHEST;
    });
    const Zone& level = map.get_zone(first_level);
    std::uniform_int_distribution<int> col(0, level.get_cols() - 1);
    std::uniform_int_distribution<int> row(0, level.get_rows() - 1);
    std::set<std::pair<int, int>> used;
    for (uint16_t i = 0; i < config.chests.per_day; i++) {
        for (int tries = 0; tries < MAX_CHEST_TILE_TRIES; tries++) {
            const int tile_x = col(rng);
            const int tile_y = row(rng);
            if (!level.is_walkable(tile_x, tile_y) ||
                RockSpawner::is_reserved(level, tile_x, tile_y) ||
                mine.has_rock_at(first_level, tile_x, tile_y) ||
                !used.insert({tile_x, tile_y}).second)
                continue;
            drop_item(first_level, static_cast<uint16_t>(tile_x * TILE_SIZE),
                      static_cast<uint16_t>(tile_y * TILE_SIZE),
                      Item{.type = ITEM_CHEST, .quality = QUALITY_BASE, .quantity = 1});
            break;
        }
    }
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
    const bool reachable = drop != loot.end() && in_reach(player, *drop);
    if (reachable && is_gold_chest(*drop)) {
        std::uniform_int_distribution<uint16_t> gold(config.chests.min_gold,
                                                     config.chests.max_gold);
        const uint16_t amount = gold(rng);
        player.add_gold(amount);
        loot.erase(drop);
        response.status = STATUS_OK;
        response.sub_action = LOOT_GOLD_CHEST;
        response.message = "Abriste un cofre: +" + std::to_string(amount) + " de oro";
    } else if (reachable && give_loot(player, *drop)) {
        response.status = STATUS_OK;
        if (drop->item.quantity == 0)
            loot.erase(drop);
    }
    response.items = player.get_inventory().to_dto();
    return response;
}

std::set<uint16_t> GameWorld::collect_nearby_loot() {
    std::set<uint16_t> collectors;
    for (auto& [id, player]: players) {
        if (player.is_unconscious() || player.is_sleeping_right_now())
            continue;
        for (LootDrop& drop: loot) {
            if (drop.item.quantity > 0 && !is_gold_chest(drop) && in_reach(player, drop) &&
                give_loot(player, drop))
                collectors.insert(id);
        }
    }
    std::erase_if(loot, [](const LootDrop& drop) { return drop.item.quantity == 0; });
    return collectors;
}

bool GameWorld::in_reach(const Player& player, const LootDrop& drop) const {
    if (drop.zone != player.get_zone())
        return false;
    const uint16_t range = config.player.loot_pickup_range;
    const int item_x = drop.pos_x + TILE_SIZE / 2;
    const int item_y = drop.pos_y + TILE_SIZE / 2;
    const auto [body_x, body_y] = player.closest_body_point(item_y);
    return std::abs(item_x - body_x) <= range && std::abs(item_y - body_y) <= range;
}

bool GameWorld::is_gold_chest(const LootDrop& drop) const {
    return drop.zone == zones.get_mine_levels().front() && drop.item.type == ITEM_CHEST;
}

bool GameWorld::give_loot(Player& player, LootDrop& drop) {
    const uint8_t left =
            player.get_inventory().add(drop.item.type, drop.item.quality, drop.item.quantity);
    if (left == drop.item.quantity)
        return false;
    drop.item.quantity = left;
    return true;
}

ServerResponseDTO GameWorld::build_enemy_update(uint8_t zone) {
    return mine.build_enemy_update(zone);
}

ServerResponseDTO GameWorld::build_players_location() const {
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = PLAYERS_LOCATION;
    for (const auto& [id, player]: players) {
        dto.locations.push_back(PlayerLocationDTO{.player_id = id,
                                                  .zone = player.get_zone(),
                                                  .pos_x = player.get_x(),
                                                  .pos_y = player.get_y(),
                                                  .name = player.get_name(),
                                                  .skin = player.get_skin()});
    }
    return dto;
}

std::set<uint8_t> GameWorld::take_hazard_zones_changed() {
    return mine.take_hazard_zones_changed();
}

std::vector<ServerResponseDTO> GameWorld::build_night_faint_notices() const {
    std::vector<ServerResponseDTO> notices;
    for (const std::string& name: fainted_at_night) {
        ServerResponseDTO notice{};
        notice.domain = SERVER_IMPULSE;
        notice.action = CHAT_UPDATE;
        notice.sub_action = PUBLIC_CHAT;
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
    farm.save_to(save);
    for (const LootDrop& drop: loot) {
        save.loot.push_back(LootSave{.zone = drop.zone,
                                     .x = drop.pos_x,
                                     .y = drop.pos_y,
                                     .item_type = drop.item.type,
                                     .quality = drop.item.quality,
                                     .quantity = drop.item.quantity});
    }
    save.animals = animals.to_save();
    save.community_center = community_center.progress();
    save.market = market.to_save();
    save.furniture = decorations.to_save();
    for (const auto& [name, spot]: bed_spots)
        save.beds.push_back(BedSave{.player_name = name, .x = spot.x, .y = spot.y});
    return save;
}

void GameWorld::load_save(const WorldSave& save) {
    clock.set_day(save.day);
    farm.load(save);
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
    community_center.restore(save.community_center);
    market.load(save.market);
    decorations.load(save.furniture);
    bed_spots.clear();
    for (const BedSave& bed: save.beds) bed_spots[bed.player_name] = {.x = bed.x, .y = bed.y};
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
    farm.reset_changed();
    mine.reset_changed();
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
    if (inventory.get(slot) && farm.try_harvest(player, clock.minutes_today(), rng, response)) {
        response.items = inventory.to_dto();
        return response;
    }

    if (!inventory.get(slot)) {
        response.status = STATUS_ERROR;
        response.items = inventory.to_dto();
        return response;
    }

    const Item item = *inventory.get(slot);
    if (decorations.is_furniture(item.type)) {
        const auto [tile_x, tile_y] = player.facing_tile();
        place_furniture(player, slot, tile_x, tile_y, response);
        response.items = inventory.to_dto();
        return response;
    }
    if (item.type == ITEM_CHEST) {
        const auto [tile_x, tile_y] = player.facing_tile();
        if (decoration_at_tile(player.get_zone(), tile_x, tile_y)) {
            response.status = STATUS_ERROR;
            response.message = "Ahi hay un mueble";
            response.items = inventory.to_dto();
            return response;
        }
        farm.place_chest(player, slot, response);
        response.items = inventory.to_dto();
        return response;
    }
    using enum ItemCategory;
    switch (item_category(item.type)) {
        case TOOL:
            use_tool(player, item.type, response);
            if (response.status == STATUS_OK)
                player.register_tool_use(item.type);
            break;
        case SEED:
            farm.plant_seed(player, slot, item.type, response);
            break;
        default:
            response.status = STATUS_ERROR;
            response.message = "Item no usable";
            break;
    }

    response.items = inventory.to_dto();
    return response;
}

ServerResponseDTO GameWorld::place_furniture_at(uint16_t player_id, uint16_t slot, uint16_t x,
                                                uint16_t y) {
    ServerResponseDTO response{};
    response.domain = INTERACT;
    response.action = INVENTORY;
    response.sub_action = FURNITURE;
    response.target_id = slot;
    response.pos_x = x;
    response.pos_y = y;
    zone_changed = false;
    farm.reset_changed();
    mine.reset_changed();
    loot_changed = false;

    Player& player = players.at(player_id);
    Inventory& inventory = player.get_inventory();
    if (slot >= inventory.capacity() || !inventory.get(slot)) {
        response.status = STATUS_ERROR;
        response.message = "Elegi un mueble del inventario";
    } else {
        place_furniture(player, slot, x / TILE_SIZE, y / TILE_SIZE, response);
    }
    response.items = inventory.to_dto();
    return response;
}

std::optional<std::string> GameWorld::check_furniture_spot(
        uint8_t zone, int tile_x, int tile_y, int w, int h,
        std::optional<uint16_t> ignore_decoration, std::optional<uint16_t> ignore_bed) const {
    if (zone != house.get_zone())
        return "Los muebles solo se pueden colocar dentro de la cabaña";
    const Zone& area = map.get_zone(zone);
    if (tile_x < 0 || tile_y < 0 || tile_x + w > area.get_cols() || tile_y + h > area.get_rows())
        return "No entra ahi";
    const int x = tile_x * TILE_SIZE;
    const int y = tile_y * TILE_SIZE;
    if (decorations.overlaps(zone, x, y, w * TILE_SIZE, h * TILE_SIZE, ignore_decoration))
        return "Ese lugar ya esta ocupado";
    if (house.overlaps_bed(x, y, w * TILE_SIZE, h * TILE_SIZE, ignore_bed))
        return "Ese lugar ya esta ocupado";
    const std::vector<Warp>& warps = area.get_warps();
    if (std::any_of(warps.begin(), warps.end(), [&](const Warp& warp) {
            return warp.x >= tile_x && warp.x < tile_x + w && warp.y >= tile_y &&
                   warp.y < tile_y + h;
        }))
        return "No se puede tapar una salida";
    const bool on_player = std::any_of(players.begin(), players.end(), [&](const auto& entry) {
        const Player& p = entry.second;
        const int feet_left = p.get_x() + FEET_INSET_X;
        const int feet_right = p.get_x() + PLAYER_WIDTH - FEET_INSET_X;
        const int feet_top = p.get_y() + PLAYER_HEIGHT - FEET_HEIGHT;
        const int feet_bottom = p.get_y() + PLAYER_HEIGHT;
        return p.get_zone() == zone && feet_left < x + w * TILE_SIZE && x < feet_right &&
               feet_top < y + h * TILE_SIZE && y < feet_bottom;
    });
    if (on_player)
        return "Hay alguien parado ahi";
    return std::nullopt;
}

bool GameWorld::decoration_at_tile(uint8_t zone, int tile_x, int tile_y) const {
    return decorations.overlaps(zone, tile_x * TILE_SIZE, tile_y * TILE_SIZE, TILE_SIZE, TILE_SIZE);
}

void GameWorld::place_furniture(Player& player, uint16_t slot, int tile_x, int tile_y,
                                ServerResponseDTO& response) {
    response.status = STATUS_ERROR;
    const uint16_t item_type = player.get_inventory().get(slot)->type;
    if (!decorations.is_furniture(item_type)) {
        response.message = "Ese item no es un mueble";
        return;
    }
    const FurnitureSize size = decorations.size_of(item_type);
    if (auto error = check_furniture_spot(player.get_zone(), tile_x, tile_y, size.width,
                                          size.height, std::nullopt, std::nullopt)) {
        response.message = *error;
        return;
    }
    decorations.add(player.get_zone(), item_type, static_cast<uint16_t>(tile_x * TILE_SIZE),
                    static_cast<uint16_t>(tile_y * TILE_SIZE));
    player.get_inventory().remove(slot, 1);
    zone_changed = true;
    response.status = STATUS_OK;
}

ServerResponseDTO GameWorld::decoration_action(uint16_t player_id, const OperationDTO& dto) {
    ServerResponseDTO response{};
    response.domain = INTERACT;
    response.action = DECORATION;
    response.status = STATUS_ERROR;
    response.sub_action = dto.sub_action;
    response.target_id = dto.target_id;
    zone_changed = false;
    farm.reset_changed();
    mine.reset_changed();
    loot_changed = false;

    Player& player = players.at(player_id);
    switch (dto.sub_action) {
        case DECORATION_PICK_UP:
            pick_up_decoration(player, dto.target_id, response);
            break;
        case DECORATION_MOVE:
            move_decoration(player, dto.target_id, dto.pos_x, dto.pos_y, response);
            break;
        case BED_MOVE:
            move_bed(player_id, dto.pos_x, dto.pos_y, response);
            break;
        default:
            response.message = "Accion de mueble invalida";
            break;
    }
    response.items = player.get_inventory().to_dto();
    return response;
}

void GameWorld::pick_up_decoration(Player& player, uint16_t id, ServerResponseDTO& response) {
    const Decoration* decoration = decorations.find(id);
    if (!decoration || decoration->get_zone() != player.get_zone()) {
        response.message = "No hay ningun mueble asi aca";
        return;
    }
    const uint16_t item_type = decoration->get_item_type();
    if (!player.get_inventory().can_add(item_type, QUALITY_BASE, 1)) {
        response.message = "No tenes lugar en el inventario";
        return;
    }
    decorations.remove(id);
    player.get_inventory().add(item_type, QUALITY_BASE, 1);
    zone_changed = true;
    response.status = STATUS_OK;
}

void GameWorld::move_decoration(Player& player, uint16_t id, uint16_t x, uint16_t y,
                                ServerResponseDTO& response) {
    Decoration* decoration = decorations.find(id);
    if (!decoration || decoration->get_zone() != player.get_zone()) {
        response.message = "No hay ningun mueble asi aca";
        return;
    }
    const FurnitureSize size = decorations.size_of(decoration->get_item_type());
    const int tile_x = x / TILE_SIZE;
    const int tile_y = y / TILE_SIZE;
    if (auto error = check_furniture_spot(player.get_zone(), tile_x, tile_y, size.width,
                                          size.height, id, std::nullopt)) {
        response.message = *error;
        return;
    }
    decoration->move_to(static_cast<uint16_t>(tile_x * TILE_SIZE),
                        static_cast<uint16_t>(tile_y * TILE_SIZE));
    zone_changed = true;
    response.status = STATUS_OK;
}

void GameWorld::move_bed(uint16_t player_id, uint16_t x, uint16_t y, ServerResponseDTO& response) {
    Player& player = players.at(player_id);
    if (player.get_zone() != house.get_zone()) {
        response.message = "Tenes que estar en la casa para mover la cama";
        return;
    }
    if (player.is_sleeping_right_now()) {
        response.message = "No podes mover la cama mientras dormis";
        return;
    }
    const int w = (house.get_bed_width() + TILE_SIZE - 1) / TILE_SIZE;
    const int h = (house.get_bed_height() + TILE_SIZE - 1) / TILE_SIZE;
    const int tile_x = x / TILE_SIZE;
    const int tile_y = y / TILE_SIZE;
    if (auto error = check_furniture_spot(house.get_zone(), tile_x, tile_y, w, h, std::nullopt,
                                          player_id)) {
        response.message = *error;
        return;
    }
    const BedPosition spot{.x = static_cast<uint16_t>(tile_x * TILE_SIZE),
                           .y = static_cast<uint16_t>(tile_y * TILE_SIZE)};
    house.move_bed(player_id, spot.x, spot.y);
    bed_spots[player.get_name()] = spot;
    zone_changed = true;
    response.status = STATUS_OK;
}

void GameWorld::use_tool(Player& player, uint16_t tool_type, ServerResponseDTO& response) {
    switch (tool_type) {
        case ITEM_SWORD: {
            std::vector<KillInfo> kills;
            for (const PendingDrop& drop: mine.attack(player, rng, response, kills)) {
                drop_item(drop.zone, drop.pos_x, drop.pos_y, drop.item);
                loot_changed = true;
            }
            for (const KillInfo& kill: kills) {
                if (std::optional<std::string> notice = community_center.record_kill(kill))
                    combat_notices.push_back(combat_notice(player.get_id(), *notice));
            }
            break;
        }
        case ITEM_PICKAXE:
            for (const PendingDrop& drop: mine.mine_rock(player, rng, response)) {
                drop_item(drop.zone, drop.pos_x, drop.pos_y, drop.item);
                loot_changed = true;
            }
            break;
        case ITEM_SHOVEL: {
            const auto [tile_x, tile_y] = player.facing_tile();
            if (decoration_at_tile(player.get_zone(), tile_x, tile_y)) {
                response.status = STATUS_ERROR;
                response.message = "Ahi hay un mueble";
                break;
            }
            farm.till_soil(player, response);
            break;
        }
        case ITEM_WATERING_CAN:
            farm.water_crop(player, clock.minutes_today(), response);
            break;
        default:
            response.status = STATUS_ERROR;
            response.message = "Todavia no implementado";
            break;
    }
}

ServerResponseDTO GameWorld::chest_action(uint16_t player_id, const OperationDTO& dto) {
    return farm.chest_action(players.at(player_id), dto);
}

bool GameWorld::try_milk(Player& player, ServerResponseDTO& response) {
    if (player.get_zone() != zones.get_farm())
        return false;
    const auto [center_x, center_y] = facing_center(player);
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
    response.sub_action = COW_MILKED;
    return true;
}

namespace {
std::string thirst_message(uint16_t thirsty) {
    return thirsty == 1 ? "Hay un cultivo que necesita riego" :
                          "Hay " + std::to_string(thirsty) + " cultivos que necesitan riego";
}

ServerResponseDTO farm_notice(const std::string& message) {
    ServerResponseDTO notice{};
    notice.domain = SERVER_IMPULSE;
    notice.action = CHAT_UPDATE;
    notice.sub_action = PUBLIC_CHAT;
    notice.sender_name = "Granja";
    notice.message = message;
    return notice;
}
}  // namespace

std::vector<ServerResponseDTO> GameWorld::take_combat_notices() {
    std::vector<ServerResponseDTO> notices = std::move(combat_notices);
    combat_notices.clear();
    return notices;
}

std::vector<GiftDelivery> GameWorld::gift_action(uint16_t player_id, const OperationDTO& dto) {
    return gifts.handle(player_id, dto, players);
}

std::vector<GiftDelivery> GameWorld::take_gift_notices() {
    std::vector<GiftDelivery> notices = std::move(gift_notices);
    gift_notices.clear();
    return notices;
}

std::vector<ServerResponseDTO> GameWorld::take_thirst_notices() {
    std::vector<ServerResponseDTO> notices;
    if (thirst_notice_pending)
        notices.push_back(farm_notice(thirst_message(crops_thirsty_now)));
    thirst_notice_pending = false;
    return notices;
}

bool GameWorld::take_farm_refresh() {
    const bool refresh = farm_refresh_pending;
    farm_refresh_pending = false;
    return refresh;
}

ServerResponseDTO GameWorld::community_center_action(uint16_t player_id, const OperationDTO& dto) {
    Player& player = players.at(player_id);
    loot_changed = false;  // por si quedó de una función anterior

    ServerResponseDTO response{};
    response.domain = INTERACT;
    response.action = COMMUNITY_CENTER;
    response.sub_action = dto.sub_action;
    response.status = STATUS_ERROR;

    if (player.get_zone() != zones.get_community_center()) {
        response.message = "Tenes que estar en el centro comunitario";
    } else if (dto.sub_action == CC_STATUS) {
        response.status = STATUS_OK;
    } else if (dto.sub_action == CC_DONATE_ITEM) {
        std::optional<Item> item = player.get_item(dto.target_id);
        RewardContext context(players, animals, market, rng);
        DonationResult result = community_center.donate_item(player, dto.target_id, context);
        if (!item || result.accepted == NOTHING_ACCEPTED) {
            response.message = "El centro comunitario no necesita ese item";
        } else {
            response.status = STATUS_OK;
            response.message =
                    "Donaste " + std::to_string(result.accepted) + " " + item_name(item->type);
            if (result.bundle_completed)
                bundle_completed_pending = true;

            for (const PendingDrop& drop: context.get_drops()) {
                drop_item(drop.zone, drop.pos_x, drop.pos_y, drop.item);
                loot_changed = true;
            }
        }
    } else if (dto.sub_action == CC_CLAIM) {
        RewardContext context(players, animals, market, rng);
        if (community_center.claim(context)) {
            response.status = STATUS_OK;
            response.message = "Reclamaste el set de pelea";
            bundle_completed_pending = true;
        } else {
            response.message = "No hay ningun set listo para reclamar";
        }
    } else if (dto.sub_action == CC_START_COMBAT) {
        if (community_center.start_combat()) {
            response.status = STATUS_OK;
            response.message = "Empezo la busqueda del set de pelea";
        } else {
            response.message = "El set de pelea ya estaba empezado";
        }
    } else if (dto.sub_action == CC_DONATE_GOLD) {
        RewardContext context(players, animals, market, rng);
        if (community_center.donate_gold(player, context)) {
            response.status = STATUS_OK;
            response.message = "Completaste el set de dinero";
            bundle_completed_pending = true;
        } else {
            response.message = "No te alcanza el oro para el set de dinero";
        }
    }

    if (bundle_completed_pending && community_center.is_complete())
        center_completed_pending = true;

    response.items = player.inventory_to_dto();
    response.gold = player.get_gold();
    response.bundles = community_center.to_dto();
    return response;
}

bool GameWorld::take_bundle_completed() {
    const bool completed = bundle_completed_pending;
    bundle_completed_pending = false;
    return completed;
}

bool GameWorld::take_center_completed() {
    const bool completed = center_completed_pending;
    center_completed_pending = false;
    return completed;
}

bool GameWorld::is_center_complete() const { return community_center.is_complete(); }

ServerResponseDTO GameWorld::build_center_completed(bool multiplayer) const {
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = CENTER_COMPLETED;
    dto.message = "El centro comunitario fue completado!";
    dto.bundles = community_center.to_dto();
    dto.multiplayer = multiplayer;
    dto.day = clock.get_day_time().day;
    for (const auto& [id, player]: players) dto.participants.push_back(player.get_name());
    return dto;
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
        messages.push_back(thirst_message(crops_thirsty_today));

    std::vector<ServerResponseDTO> notices;
    for (const std::string& message: messages) notices.push_back(farm_notice(message));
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

void GameWorld::set_player_movement(uint16_t id, uint8_t action) {
    if (action == STOP) {
        players.at(id).stop_moving();
    } else {
        players.at(id).start_moving(action);
    }
}

std::vector<uint16_t> GameWorld::get_moving_players() const {
    std::vector<uint16_t> moving_players;
    for (const auto& [id, player]: players) {
        if (player.is_moving())
            moving_players.push_back(id);
    }
    return moving_players;
}

std::pair<int, int> GameWorld::facing_center(const Player& player) const {
    const auto [tile_x, tile_y] = player.facing_tile();
    return {tile_x * TILE_SIZE + TILE_SIZE / 2, tile_y * TILE_SIZE + TILE_SIZE / 2};
}

bool GameWorld::can_talk_to(const Player& player, const NPC& npc) const {
    return player.get_zone() == zones.get_market() &&
           npc.is_near(player.get_x(), player.get_y(), config.npcs.interact_range);
}

uint8_t GameWorld::interaction_hint(uint16_t player_id) const {
    const Player& player = players.at(player_id);
    if (player.is_unconscious() || player.is_sleeping_right_now())
        return HINT_NONE;
    if (can_sleep(player))
        return HINT_SLEEP;
    if (can_talk(player))
        return HINT_TALK;
    if (can_open_gold_chest(player))
        return HINT_OPEN_GOLD_CHEST;
    if (can_open_chest(player))
        return HINT_OPEN_CHEST;
    if (can_milk(player))
        return HINT_MILK;
    if (can_use_warp(player))
        return HINT_WARP;
    if (can_gift(player))
        return HINT_GIFT;
    if (is_in_community_center(player))
        return HINT_COMMUNITY_CENTER;
    return HINT_NONE;
}

std::vector<ServerResponseDTO> GameWorld::take_hint_updates() {
    std::vector<ServerResponseDTO> updates;
    for (const auto& [id, player]: players) {
        const uint8_t hint = interaction_hint(id);
        auto sent = sent_hints.try_emplace(id, HINT_NONE).first;
        if (sent->second == hint)
            continue;
        sent->second = hint;
        ServerResponseDTO update{};
        update.domain = SERVER_IMPULSE;
        update.action = HINT_UPDATE;
        update.sub_action = hint;
        update.actor_id = id;
        updates.push_back(update);
    }
    return updates;
}

bool GameWorld::can_sleep(const Player& player) const {
    const auto& beds = house.get_beds();
    auto bed = beds.find(player.get_id());
    return player.get_zone() == house.get_zone() && bed != beds.end() && player.is_on(bed->second);
}

bool GameWorld::can_talk(const Player& player) const {
    return std::any_of(npcs.begin(), npcs.end(),
                       [this, &player](const auto& npc) { return can_talk_to(player, *npc); });
}

bool GameWorld::can_open_gold_chest(const Player& player) const {
    return std::any_of(loot.begin(), loot.end(), [this, &player](const LootDrop& drop) {
        return is_gold_chest(drop) && in_reach(player, drop);
    });
}

bool GameWorld::can_open_chest(const Player& player) const { return farm.has_chest_near(player); }

bool GameWorld::warp_in_reach(const Player& player, const Warp& warp) const {
    const int feet_x = (player.get_x() + PLAYER_WIDTH / 2) / TILE_SIZE;
    const int feet_y = (player.get_y() + PLAYER_HEIGHT - 1) / TILE_SIZE;
    return std::abs(feet_x - warp.x) <= WARP_REACH_TILES &&
           std::abs(feet_y - warp.y) <= WARP_REACH_TILES;
}

bool GameWorld::can_use_warp(const Player& player) const {
    const std::vector<Warp>& warps = map.get_zone(player.get_zone()).get_warps();
    return std::any_of(warps.begin(), warps.end(), [this, &player](const Warp& warp) {
        return map.zone_index(warp.to_zone) != -1 && warp_in_reach(player, warp);
    });
}

bool GameWorld::can_milk(const Player& player) const {
    const auto [center_x, center_y] = facing_center(player);
    return player.get_zone() == zones.get_farm() &&
           animals.has_ready_cow_near(center_x, center_y, config.animals.milk_range);
}

bool GameWorld::can_gift(const Player& player) const {
    return std::any_of(players.begin(), players.end(), [this, &player](const auto& entry) {
        const Player& other = entry.second;
        return other.get_id() != player.get_id() && gifts.can_reach(player, other);
    });
}

bool GameWorld::is_in_community_center(const Player& player) const {
    return player.get_zone() == zones.get_community_center();
}
