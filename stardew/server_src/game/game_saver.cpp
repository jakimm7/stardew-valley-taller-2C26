#include "game_saver.h"

#include <filesystem>
#include <iostream>

GameSaver::GameSaver(const SaveHeader& header):
        header(header), path(path_for(header.join_code)) {}

std::string GameSaver::path_for(const std::string& join_code) {
    return std::string(SAVES_DIR) + "/" + join_code + SAVE_EXTENSION;
}

SaveHeader GameSaver::read_header_from(std::ifstream& in) {
    SaveHeader header;
    header.join_code = read_string(in);
    header.name = read_string(in);
    header.map_id = read_value<uint8_t>(in);
    header.multiplayer = read_value<uint8_t>(in) != 0;
    return header;
}

bool GameSaver::read_version(std::ifstream& in, const std::string& path) {
    const uint8_t version = read_value<uint8_t>(in);
    if (in && version == SAVE_VERSION)
        return true;
    std::cerr << "El guardado " << path << " es de otra version del formato (se esperaba la "
              << static_cast<int>(SAVE_VERSION) << "): se ignora\n";
    return false;
}

std::optional<SaveHeader> GameSaver::read_header(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in || !read_version(in, path))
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

        write_value<uint8_t>(out, SAVE_VERSION);
        write_string(out, header.join_code);
        write_string(out, header.name);
        write_value<uint8_t>(out, header.map_id);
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

        if (!out) {
            std::cerr << "Error escribiendo " << tmp_path << "\n";
            return;
        }
    }
    std::filesystem::rename(tmp_path, path);

    std::cout << "Guardado dia " << state.day << " en " << path << ": " << state.players.size()
              << " jugadores, " << state.tilled_tiles.size() << " tiles tratados, "
              << state.loot.size() << " items en el piso\n";
}

std::optional<WorldSave> GameSaver::load() const {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return std::nullopt;

    if (!read_version(in, path))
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

    if (!in) {
        std::cerr << "Archivo de guardado corrupto: " << path << "\n";
        return std::nullopt;
    }
    return state;
}
