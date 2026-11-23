#include "game_loop.h"

#include <chrono>
#include <iostream>
#include <thread>

#include "../../common_src/protocol_constants.h"
using namespace Protocol_constants;

namespace {
constexpr int LOCATION_EVERY_TIKS = 6;
}


GameLoop::GameLoop(Queue<PlayerOperation>& incoming, ClientsManager& monitor, const GameConfig& cfg,
                   GameSaver& saver, const WorldMap& map, const ZoneLayout& zones):
        incoming(incoming),
        clients_manager(monitor),
        zones(zones),
        zone_shortcuts({{GO_FARM, zones.get_farm()},
                        {GO_MARKET, zones.get_market()},
                        {GO_HOME, zones.get_home()},
                        {GO_MINE, zones.get_mine_levels().front()}}),
        world(cfg, map, zones),
        ticks_per_second(cfg.server.ticks_per_second),
        saver(saver) {}

void GameLoop::load_save(const WorldSave& save) { world.load_save(save); }

void GameLoop::run() {
    using namespace std::chrono;

    const auto rate =
            duration_cast<steady_clock::duration>(duration<double>(1.0 / ticks_per_second));

    auto actual_time = steady_clock::now();
    int ticks_to_advance = 1;

    try {
        while (should_keep_running()) {
            process_pending_commands();
            if (!paused)
                update_game_state(ticks_to_advance);
            ticks_to_advance = 1;

            auto elapsed = steady_clock::now() - actual_time;
            auto rest = rate - elapsed;

            if (rest < steady_clock::duration::zero()) {
                auto behind = -rest;
                rest = rate - (behind % rate);
                auto lost = behind + rest;
                actual_time += lost;
                ticks_to_advance += static_cast<int>(lost / rate);
            }

            std::this_thread::sleep_for(rest);
            actual_time += rate;
        }
    } catch (const ClosedQueue&) {
        // La partida se cerró
    } catch (const std::exception& e) {
        std::cerr << "Game loop: " << e.what() << "\n";
    }

    WorldSave final_save = world.build_save();
    if (!final_save.players.empty())
        saver.save(final_save);
}

void GameLoop::process_pending_commands() {
    PlayerOperation cmd;
    while (incoming.try_pop(cmd)) {
        handle_operation(cmd);
    }
}

void GameLoop::handle_operation(const PlayerOperation& cmd) {
    uint16_t player_id = cmd.player_id;
    const OperationDTO& dto = cmd.dto;

    if (dto.domain == SESSION_ADMIN) {
        handle_join(player_id, dto);
        return;
    }

    if (dto.domain == SETTINGS && dto.action == MULTIPLAYER) {
        saver.set_multiplayer(true);
        saver.save(world.build_save());
        return;
    }

    if (dto.domain == SETTINGS && dto.action == PAUSE_GAME) {
        if (!has_several_players())
            paused = true;
        return;
    }

    if (dto.domain == SETTINGS && dto.action == RESUME_GAME) {
        paused = false;
        return;
    }

    if (!world.has_player(player_id))
        return;

    if (world.is_player_unconscious(player_id) && dto.domain != SETTINGS && dto.domain != CHAT && dto.domain != CHEAT)
        return;

    bool was_unconscious = world.is_player_unconscious(player_id);

    switch (dto.domain) {
        case MOVEMENT:
            world.set_player_movement(player_id, dto.action);
            break;
        case MAP: {
            if (dto.action == OPEN_WORLD_MAP || dto.action == CLOSE_WORLD_MAP) {
                handle_world_map(player_id, dto.action);
                break;
            }
            auto shortcut = zone_shortcuts.find(dto.action);
            if (shortcut == zone_shortcuts.end())
                break;
            uint8_t old_zone = world.get_player_zone(player_id);
            world.change_zone(player_id, shortcut->second);
            send_zone_snapshots(old_zone);
            send_zone_snapshots(shortcut->second);
            break;
        }
        case INTERACT:
            handle_interact(player_id, dto);
            break;
        case CHEAT:
            handle_cheat(player_id, dto);
            break;
        case CHAT:
            if (dto.action == PLAYER_CHAT) {
                std::string sender_name = world.get_player_name(player_id);
                if (sender_name.empty()) {
                    break;
                }
                auto connected_players = world.get_active_players();

                auto deliveries =
                        chat_router.route_message(player_id, sender_name, dto, connected_players);
                for (const auto& delivery: deliveries) {
                    clients_manager.send_to(delivery.receive_id, delivery.response);
                }
            } else if (dto.action == MERCHANT_CHAT) {
                clients_manager.send_to(player_id, world.send_npc_command(player_id, dto));
                if (world.take_animals_changed())  // compro o vendio animales a Marnie
                    send_zone_snapshots(world.get_farm_zone());
            }
            break;
        case SETTINGS:
            if (dto.action == EXIT_GAME)
                handle_leave(player_id);
            break;
        default:
            std::cerr << "GameLoop: dominio desconocido " << int(dto.domain) << "\n";
    }

    if (world.has_player(player_id) && !was_unconscious &&
        world.is_player_unconscious(
                player_id)) {  // le mando a todos q un jugador esta inconsciente
        handle_faint(player_id);
    }
    send_combat_notices();
}

void GameLoop::step_player(uint16_t player_id) {
    uint8_t old_zone = world.get_player_zone(player_id);
    ServerResponseDTO response =
            world.move_player(player_id, world.get_player_direction(player_id));
    uint8_t new_zone = world.get_player_zone(player_id);
    if (new_zone != old_zone) {
        world.set_player_movement(player_id, STOP);
        send_zone_snapshots(old_zone);
        send_zone_snapshots(new_zone);
        return;
    }
    clients_manager.send_to(player_id, response);
    send_to_zone_except(world.get_player_zone(player_id), player_id,
                        world.build_player_update(player_id));
}

void GameLoop::handle_faint(uint16_t player_id) {
    world.set_player_movement(player_id, STOP);
    clients_manager.send_to(player_id, world.build_stats_update(player_id));
    send_zone_snapshots(world.get_player_zone(player_id));
    clients_manager.broadcast(world.build_rest_notice(player_id));
}

void GameLoop::handle_join(uint16_t player_id, const OperationDTO& dto) {
    if (world.has_player(player_id))
        return;
    paused = false;
    world.add_player(player_id, dto.player_name, dto.skin);
    world.set_player_movement(player_id, STOP);
    saver.save(world.build_save());
    clients_manager.send_to(player_id, world.build_time_change());
    send_zone_snapshots(world.get_player_zone(player_id));
    if (world.is_center_complete())
        clients_manager.send_to(player_id, world.build_center_completed(saver.is_multiplayer()));
}

void GameLoop::handle_cheat(uint16_t player_id, const OperationDTO& dto) {
    const uint8_t old_zone = world.get_player_zone(player_id);
    const bool was_unconscious = world.is_player_unconscious(player_id);
    if (!world.apply_cheat(player_id, dto))
        return;
    clients_manager.send_to(player_id, world.build_stats_update(player_id));
    const uint8_t new_zone = world.get_player_zone(player_id);
    if (new_zone != old_zone) {
        world.set_player_movement(player_id, STOP);
        send_zone_snapshots(old_zone);
        send_zone_snapshots(new_zone);
    }
    if (was_unconscious && !world.is_player_unconscious(player_id))
        send_zone_snapshots(new_zone);  // para que los demas no lo sigan viendo desmayado
    if (dto.action == CARE_ALL_CROPS)
        send_zone_snapshots(world.get_farm_zone());
    send_bundle_rewards();
}

void GameLoop::send_bundle_rewards() {
    if (world.take_bundle_completed()) {
        for (const ServerResponseDTO& stats: world.build_stats_updates()) {
            const uint16_t id = stats.actor_id;
            clients_manager.send_to(id, stats);
            clients_manager.send_to(id, world.build_zone_snapshot(id));
            clients_manager.send_to(id, world.build_loot_update(world.get_player_zone(id)));
        }
        world.take_animals_changed();
    }
    if (world.take_center_completed())
        clients_manager.broadcast(world.build_center_completed(saver.is_multiplayer()));
}

void GameLoop::handle_interact(uint16_t player_id, const OperationDTO& dto) {
    switch (dto.action) {
        case BED: {
            bool was_sleeping = world.is_player_sleeping(player_id);
            clients_manager.send_to(player_id, world.player_sleep(player_id));
            if (!was_sleeping && world.is_player_sleeping(player_id)) {
                send_zone_snapshots(zones.get_home());
                clients_manager.broadcast(world.build_rest_notice(player_id));
            }
            break;
        }
        case MERCHANT:
            clients_manager.send_to(player_id, world.talk_to_npc(player_id, dto.target_id));
            break;
        case PLAYER:  // regalos: ofrecer, aceptar o rechazar
            for (const GiftDelivery& delivery: world.gift_action(player_id, dto))
                clients_manager.send_to(delivery.player_id, delivery.response);
            break;
        case DECORATION:
            clients_manager.send_to(player_id, world.decoration_action(player_id, dto));
            if (world.has_zone_changed())
                send_zone_snapshots(world.get_player_zone(player_id));
            break;
        case CHEST:
            clients_manager.send_to(player_id, world.chest_action(player_id, dto));
            break;
        case COMMUNITY_CENTER:
            clients_manager.send_to(player_id, world.community_center_action(player_id, dto));
            send_bundle_rewards();
            break;
        case LOOT: {
            ServerResponseDTO response = world.pick_up_loot(player_id, dto.target_id);
            clients_manager.send_to(player_id, response);
            if (response.status == STATUS_OK) {
                const uint8_t zone = world.get_player_zone(player_id);
                send_to_zone(zone, world.build_loot_update(zone));
            }
            if (!response.message.empty()) {
                clients_manager.send_to(player_id, world.build_stats_update(player_id));
                clients_manager.send_to(player_id, ServerResponseDTO{.domain = SERVER_IMPULSE,
                                                                     .action = CHAT_UPDATE,
                                                                     .sub_action = PUBLIC_CHAT,
                                                                     .sender_name = "Cofre",
                                                                     .message = response.message});
            }
            break;
        }
        case INVENTORY: {
            clients_manager.send_to(
                    player_id, dto.sub_action == FURNITURE ?
                                       world.place_furniture_at(player_id, dto.target_id, dto.pos_x,
                                                                dto.pos_y) :
                                       world.use_item(player_id, dto.target_id));
            clients_manager.send_to(player_id, world.build_stats_update(player_id));
            const uint8_t zone = world.get_player_zone(player_id);
            send_to_zone_except(zone, player_id, world.build_player_update(player_id));
            if (world.has_zone_changed())
                send_zone_snapshots(zone);
            if (world.has_loot_changed())
                send_to_zone(zone, world.build_loot_update(zone));
            break;
        }
        default:
            break;
    }
}

void GameLoop::handle_leave(uint16_t player_id) {
    world_map_viewers.erase(player_id);
    paused = false;
    uint8_t zone = world.get_player_zone(player_id);
    world.remove_player(player_id);
    saver.save(world.build_save());
    send_zone_snapshots(zone);
    send_gift_notices();  // al otro jugador de un regalo pendiente: se cancelo
}

void GameLoop::handle_world_map(uint16_t player_id, uint8_t action) {
    if (action == CLOSE_WORLD_MAP) {
        world_map_viewers.erase(player_id);
        return;
    }
    world_map_viewers.insert(player_id);
    clients_manager.send_to(player_id, world.build_players_location());
}

void GameLoop::send_players_location() {
    if (world_map_viewers.empty())
        return;
    const ServerResponseDTO locations = world.build_players_location();
    for (uint16_t viewer: world_map_viewers) {
        clients_manager.send_to(viewer, locations);
    }
}

void GameLoop::send_combat_notices() {
    for (const ServerResponseDTO& notice: world.take_combat_notices())
        clients_manager.send_to(notice.actor_id, notice);
}

void GameLoop::send_gift_notices() {
    for (const GiftDelivery& notice: world.take_gift_notices())
        clients_manager.send_to(notice.player_id, notice.response);
}

void GameLoop::update_game_state(int ticks_to_advance) {
    for (uint16_t player_id: world.get_moving_players()) step_player(player_id);

    world.update(ticks_to_advance);
    for (uint16_t player_id: world.get_hurt_players()) {
        if (world.is_player_unconscious(player_id))
            handle_faint(player_id);
        else {
            clients_manager.send_to(player_id, world.build_stats_update(player_id));
            send_to_zone_except(world.get_player_zone(player_id), player_id,
                                world.build_player_update(player_id));
        }
    }

    for (uint16_t player_id: world.collect_nearby_loot()) {
        clients_manager.send_to(player_id, world.build_inventory_update(player_id));
        const uint8_t zone = world.get_player_zone(player_id);
        send_to_zone(zone, world.build_loot_update(zone));
    }

    for (uint8_t mine: zones.get_mine_levels()) {
        ServerResponseDTO enemies = world.build_enemy_update(mine);
        if (!enemies.entities.empty())
            send_to_zone(mine, enemies);
    }
    for (uint8_t zone: world.take_hazard_zones_changed()) send_zone_snapshots(zone);

    for (const ServerResponseDTO& hint: world.take_hint_updates())
        clients_manager.send_to(hint.actor_id, hint);

    ServerResponseDTO animals = world.build_animal_update();
    if (!animals.entities.empty())
        send_to_zone(world.get_farm_zone(), animals);

    send_gift_notices();
    send_combat_notices();

    // Empezo una ventana de riego: los cultivos vuelven a pedir agua
    for (const ServerResponseDTO& notice: world.take_thirst_notices())
        clients_manager.broadcast(notice);
    if (world.take_farm_refresh())
        send_zone_snapshots(world.get_farm_zone());

    if (world.is_minute_10_multiple() || world.is_new_day())
        clients_manager.broadcast(world.build_time_change());

    tick_since_locations += ticks_to_advance;
    if (tick_since_locations >= LOCATION_EVERY_TIKS) {
        tick_since_locations = 0;
        send_players_location();
    }

    if (world.is_new_day())
        handle_new_day();
}

void GameLoop::handle_new_day() {
    saver.save(world.build_save());
    for (const ServerResponseDTO& notice: world.build_night_faint_notices()) {
        clients_manager.broadcast(notice);
    }
    for (const ServerResponseDTO& notice: world.build_farm_notices()) {
        clients_manager.broadcast(notice);
    }
    for (const ServerResponseDTO& stats: world.build_stats_updates()) {
        clients_manager.send_to(stats.actor_id, stats);
    }

    for (uint8_t zone = 0; zone < zones.count(); zone++) {
        send_zone_snapshots(zone);
    }
}

bool GameLoop::has_several_players() const { return world.get_active_players().size() > 1; }

void GameLoop::send_to_zone(uint8_t zone, const ServerResponseDTO& dto) {
    for (uint16_t id: world.players_in_zone(zone)) {
        clients_manager.send_to(id, dto);
    }
}

void GameLoop::send_to_zone_except(uint8_t zone, uint16_t excluded, const ServerResponseDTO& dto) {
    for (uint16_t id: world.players_in_zone(zone)) {
        if (id != excluded)
            clients_manager.send_to(id, dto);
    }
}

void GameLoop::send_zone_snapshots(uint8_t zone) {
    for (uint16_t id: world.players_in_zone(zone)) {
        clients_manager.send_to(id, world.build_zone_snapshot(id));
        // el snapshot no trae el loot: va justo despues, asi el que entra ve lo que hay en el piso
        clients_manager.send_to(id, world.build_loot_update(zone));
    }
}
