#include "game_saver.h"

#include <filesystem>
#include <iostream>

GameSaver::GameSaver(const SaveHeader& header): header(header), path(path_for(header.join_code)) {}

std::string GameSaver::path_for(const std::string& join_code) {
    return std::string(SAVES_DIR) + "/" + join_code + SAVE_EXTENSION;
}

SaveHeader GameSaver::read_header_from(std::ifstream& in) {
    SaveHeader header;
    header.join_code = read_string(in);
    header.name = read_string(in);
    header.map_file = read_string(in);
    header.multiplayer = read_value<uint8_t>(in) != 0;
    return header;
}

std::optional<SaveHeader> GameSaver::read_header(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return std::nullopt;
    SaveHeader header = read_header_from(in);
    if (!in)
        return std::nullopt;
    return header;
}

void GameSaver::set_multiplayer(bool multiplayer) { header.multiplayer = multiplayer; }

void GameSaver::write_string(std::ofstream& out, const std::string& str) {
    write_value<uint16_t>(out, static_cast<uint16_t>(str.size()));
    out.write(str.data(), static_cast<std::streamsize>(str.size()));
}

std::string GameSaver::read_string(std::ifstream& in) {
    uint16_t size = read_value<uint16_t>(in);
    std::string str(size, '\0');
    in.read(str.data(), size);
    return str;
}

void GameSaver::save(const WorldSave& state) {
    std::filesystem::path file(path);
    if (file.has_parent_path())
        std::filesystem::create_directories(file.parent_path());

    std::string tmp_path = path + ".tmp";
    {
        std::ofstream out(tmp_path, std::ios::binary | std::ios::trunc);
        if (!out) {
            std::cerr << "No se pudo abrir " << tmp_path << " para guardar\n";
            return;
        }

        write_string(out, header.join_code);
        write_string(out, header.name);
        write_string(out, header.map_file);
        write_value<uint8_t>(out, header.multiplayer ? 1 : 0);
        write_value<uint16_t>(out, state.day);
        write_value<uint16_t>(out, static_cast<uint16_t>(state.players.size()));
        for (const PlayerSave& player: state.players) {
            write_string(out, player.name);

            write_value<uint16_t>(out, static_cast<uint16_t>(player.skin.size()));
            for (const SkinLayerDTO& layer: player.skin) {
                write_value<uint8_t>(out, layer.layer_id);
                write_value<uint16_t>(out, layer.custo_id);
            }

            write_value<uint16_t>(out, player.hp);
            write_value<uint16_t>(out, player.energy);
            write_value<uint16_t>(out, player.gold);

            write_value<uint16_t>(out, static_cast<uint16_t>(player.inventory.size()));
            for (const InventorySlotDTO& slot: player.inventory) {
                write_value<uint16_t>(out, slot.item_id);
                write_value<uint8_t>(out, slot.quality);
                write_value<uint8_t>(out, slot.quantity);
            }
        }

        write_value<uint16_t>(out, static_cast<uint16_t>(state.tilled_tiles.size()));
        for (const TileSave& tile: state.tilled_tiles) {
            write_value<uint16_t>(out, tile.x);
            write_value<uint16_t>(out, tile.y);
            write_value<uint16_t>(out, tile.seed);
            write_value<uint16_t>(out, tile.days_grown);
            write_value<uint8_t>(out, tile.watered ? 1 : 0);
        }

        write_value<uint16_t>(out, static_cast<uint16_t>(state.loot.size()));
        for (const LootSave& drop: state.loot) {
            write_value<uint8_t>(out, drop.zone);
            write_value<uint16_t>(out, drop.x);
            write_value<uint16_t>(out, drop.y);
            write_value<uint16_t>(out, drop.item_type);
            write_value<uint8_t>(out, drop.quality);
            write_value<uint8_t>(out, drop.quantity);
        }

        // Los cofres van al final: un save de antes de los cofres simplemente termina antes
        write_value<uint16_t>(out, static_cast<uint16_t>(state.chests.size()));
        for (const ChestSave& chest: state.chests) {
            write_value<uint16_t>(out, chest.x);
            write_value<uint16_t>(out, chest.y);
            write_value<uint16_t>(out, static_cast<uint16_t>(chest.items.size()));
            for (const InventorySlotDTO& slot: chest.items) {
                write_value<uint16_t>(out, slot.item_id);
                write_value<uint8_t>(out, slot.quality);
                write_value<uint8_t>(out, slot.quantity);
            }
        }

        // Los animales van despues de los cofres (un save sin animales termina antes)
        write_value<uint16_t>(out, static_cast<uint16_t>(state.animals.size()));
        for (const AnimalSave& animal: state.animals) {
            write_value<uint8_t>(out, animal.kind);
            write_value<uint16_t>(out, animal.x);
            write_value<uint16_t>(out, animal.y);
            write_value<uint16_t>(out, animal.days_since_product);
            write_value<uint8_t>(out, animal.product_ready ? 1 : 0);
        }

        // Sequia de cada tile, en el mismo orden que los tiles (un save de antes termina antes)
        write_value<uint16_t>(out, static_cast<uint16_t>(state.tilled_tiles.size()));
        for (const TileSave& tile: state.tilled_tiles) {
            write_value<uint16_t>(out, tile.days_dry);
            write_value<uint8_t>(out, tile.withered ? 1 : 0);
        }

        // Datos para la calidad de cada tile, en el mismo orden (un save de antes termina antes)
        write_value<uint16_t>(out, static_cast<uint16_t>(state.tilled_tiles.size()));
        for (const TileSave& tile: state.tilled_tiles) {
            write_value<uint16_t>(out, 0);  // antes watered_at: ya no se usa
            write_value<uint32_t>(out, tile.water_delay_total);
            write_value<uint16_t>(out, tile.days_needing_water);
            write_value<uint16_t>(out, tile.days_waiting_harvest);
        }

        // Riegos de hoy por ventana de cada tile, en el mismo orden (un save de antes termina
        // antes)
        write_value<uint16_t>(out, static_cast<uint16_t>(state.tilled_tiles.size()));
        for (const TileSave& tile: state.tilled_tiles) {
            write_value<uint8_t>(out, tile.waterings_today);
            write_value<uint8_t>(out, static_cast<uint8_t>(tile.last_watered_window));
        }

        write_community_center(out, state);

        if (!out) {
            std::cerr << "Error escribiendo " << tmp_path << "\n";
            return;
        }
    }
    std::filesystem::rename(tmp_path, path);

    std::cout << "Guardado dia " << state.day << " en " << path << ": " << state.players.size()
              << " jugadores, " << state.tilled_tiles.size() << " tiles tratados, "
              << state.loot.size() << " items en el piso, " << state.chests.size() << " cofres, "
              << state.animals.size() << " animales\n";
}

std::optional<WorldSave> GameSaver::load() const {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return std::nullopt;

    WorldSave state;
    read_header_from(in);
    state.day = read_value<uint16_t>(in);
    uint16_t players_count = read_value<uint16_t>(in);
    for (uint16_t i = 0; i < players_count; i++) {
        PlayerSave player;
        player.name = read_string(in);

        uint16_t skin_count = read_value<uint16_t>(in);
        for (uint16_t j = 0; j < skin_count; j++) {
            SkinLayerDTO layer;
            layer.layer_id = read_value<uint8_t>(in);
            layer.custo_id = read_value<uint16_t>(in);
            player.skin.push_back(layer);
        }

        player.hp = read_value<uint16_t>(in);
        player.energy = read_value<uint16_t>(in);
        player.gold = read_value<uint16_t>(in);

        uint16_t inventory_count = read_value<uint16_t>(in);
        for (uint16_t j = 0; j < inventory_count; j++) {
            InventorySlotDTO slot;
            slot.item_id = read_value<uint16_t>(in);
            slot.quality = read_value<uint8_t>(in);
            slot.quantity = read_value<uint8_t>(in);
            player.inventory.push_back(slot);
        }

        state.players.push_back(player);
    }

    uint16_t tiles_count = read_value<uint16_t>(in);
    for (uint16_t i = 0; i < tiles_count; i++) {
        TileSave tile;
        tile.x = read_value<uint16_t>(in);
        tile.y = read_value<uint16_t>(in);
        tile.seed = read_value<uint16_t>(in);
        tile.days_grown = read_value<uint16_t>(in);
        tile.watered = read_value<uint8_t>(in) != 0;
        state.tilled_tiles.push_back(tile);
    }

    uint16_t loot_count = read_value<uint16_t>(in);
    for (uint16_t i = 0; i < loot_count; i++) {
        LootSave drop;
        drop.zone = read_value<uint8_t>(in);
        drop.x = read_value<uint16_t>(in);
        drop.y = read_value<uint16_t>(in);
        drop.item_type = read_value<uint16_t>(in);
        drop.quality = read_value<uint8_t>(in);
        drop.quantity = read_value<uint8_t>(in);
        state.loot.push_back(drop);
    }

    // Save de antes de los cofres: el archivo termina aca y no hay cofres
    const bool has_chests = in && in.peek() != std::ifstream::traits_type::eof();
    const uint16_t chests_count = has_chests ? read_value<uint16_t>(in) : 0;
    for (uint16_t i = 0; i < chests_count; i++) {
        ChestSave chest;
        chest.x = read_value<uint16_t>(in);
        chest.y = read_value<uint16_t>(in);
        uint16_t slots_count = read_value<uint16_t>(in);
        for (uint16_t j = 0; j < slots_count; j++) {
            InventorySlotDTO slot;
            slot.item_id = read_value<uint16_t>(in);
            slot.quality = read_value<uint8_t>(in);
            slot.quantity = read_value<uint8_t>(in);
            chest.items.push_back(slot);
        }
        state.chests.push_back(chest);
    }

    // Save de antes de los animales: el archivo termina aca y no hay animales
    const bool has_animals = in && in.peek() != std::ifstream::traits_type::eof();
    const uint16_t animals_count = has_animals ? read_value<uint16_t>(in) : 0;
    for (uint16_t i = 0; i < animals_count; i++) {
        AnimalSave animal;
        animal.kind = read_value<uint8_t>(in);
        animal.x = read_value<uint16_t>(in);
        animal.y = read_value<uint16_t>(in);
        animal.days_since_product = read_value<uint16_t>(in);
        animal.product_ready = read_value<uint8_t>(in) != 0;
        state.animals.push_back(animal);
    }

    // Save de antes de que los cultivos se resequen: todos arrancan sin dias secos
    const bool has_dryness = in && in.peek() != std::ifstream::traits_type::eof();
    const uint16_t dryness_count = has_dryness ? read_value<uint16_t>(in) : 0;
    for (uint16_t i = 0; i < dryness_count; i++) {
        const uint16_t days_dry = read_value<uint16_t>(in);
        const bool withered = read_value<uint8_t>(in) != 0;
        if (i < state.tilled_tiles.size()) {
            state.tilled_tiles[i].days_dry = days_dry;
            state.tilled_tiles[i].withered = withered;
        }
    }

    // Save de antes de la calidad: los cultivos cuentan como regados y cosechados a tiempo
    const bool has_quality = in && in.peek() != std::ifstream::traits_type::eof();
    const uint16_t quality_count = has_quality ? read_value<uint16_t>(in) : 0;
    for (uint16_t i = 0; i < quality_count; i++) {
        const uint16_t watered_at = read_value<uint16_t>(in);
        const uint32_t water_delay_total = read_value<uint32_t>(in);
        const uint16_t days_needing_water = read_value<uint16_t>(in);
        const uint16_t days_waiting_harvest = read_value<uint16_t>(in);
        if (i < state.tilled_tiles.size()) {
            TileSave& tile = state.tilled_tiles[i];
            tile.watered_at = watered_at;
            tile.water_delay_total = water_delay_total;
            tile.days_needing_water = days_needing_water;
            tile.days_waiting_harvest = days_waiting_harvest;
        }
    }

    // Save de antes del riego por ventanas: "regado hoy" cuenta como regado en la primera
    // ventana, y el retraso de ese riego (que antes se sumaba al terminar el dia) se suma ahora
    const bool has_windows = in && in.peek() != std::ifstream::traits_type::eof();
    if (!has_windows) {
        for (TileSave& tile: state.tilled_tiles) {
            if (!tile.watered)
                continue;
            tile.waterings_today = 1;
            tile.last_watered_window = 0;
            tile.water_delay_total += tile.watered_at;
        }
    }
    const uint16_t windows_count = has_windows ? read_value<uint16_t>(in) : 0;
    for (uint16_t i = 0; i < windows_count; i++) {
        const uint8_t waterings_today = read_value<uint8_t>(in);
        const auto last_window = static_cast<int8_t>(read_value<uint8_t>(in));
        if (i < state.tilled_tiles.size()) {
            state.tilled_tiles[i].waterings_today = waterings_today;
            state.tilled_tiles[i].last_watered_window = last_window;
        }
    }

    if (has_more_data(in))
        read_community_center(in, state);

    if (!in) {
        std::cerr << "Archivo de guardado corrupto: " << path << "\n";
        return std::nullopt;
    }
    return state;
}

bool GameSaver::has_more_data(std::ifstream& in) {
    return in && in.peek() != std::ifstream::traits_type::eof();
}

void GameSaver::write_community_center(std::ofstream& out, const WorldSave& state) {
    write_value<uint16_t>(out, static_cast<uint16_t>(state.community_center.size()));
    for (const std::vector<uint32_t>& set_progress: state.community_center) {
        write_value<uint16_t>(out, static_cast<uint16_t>(set_progress.size()));
        for (uint32_t value: set_progress) write_value<uint32_t>(out, value);
    }

    write_value<uint8_t>(out, state.market.pending ? 1 : 0);
    write_value<uint8_t>(out, state.market.active ? 1 : 0);

    write_value<uint16_t>(out, static_cast<uint16_t>(state.players.size()));
    for (const PlayerSave& player: state.players) {
        write_value<uint16_t>(out, player.max_hp);
        write_value<uint16_t>(out, player.max_energy);
    }
}

void GameSaver::read_community_center(std::ifstream& in, WorldSave& state) {
    const uint16_t sets_count = read_value<uint16_t>(in);
    for (uint16_t i = 0; i < sets_count; i++) {
        const uint16_t values_count = read_value<uint16_t>(in);
        std::vector<uint32_t> set_progress;
        for (uint16_t j = 0; j < values_count; j++)
            set_progress.push_back(read_value<uint32_t>(in));
        state.community_center.push_back(set_progress);
    }

    state.market.pending = read_value<uint8_t>(in) != 0;
    state.market.active = read_value<uint8_t>(in) != 0;

    const uint16_t players_count = read_value<uint16_t>(in);
    for (uint16_t i = 0; i < players_count && i < state.players.size(); i++) {
        state.players[i].max_hp = read_value<uint16_t>(in);
        state.players[i].max_energy = read_value<uint16_t>(in);
    }
}
