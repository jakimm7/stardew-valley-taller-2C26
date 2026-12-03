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

void GameSaver::write_slots(std::ofstream& out, const std::vector<InventorySlotDTO>& slots) {
    write_value<uint16_t>(out, static_cast<uint16_t>(slots.size()));
    for (const InventorySlotDTO& slot: slots) {
        write_value<uint16_t>(out, slot.item_id);
        write_value<uint8_t>(out, slot.quality);
        write_value<uint8_t>(out, slot.quantity);
    }
}

std::vector<InventorySlotDTO> GameSaver::read_slots(std::ifstream& in) {
    std::vector<InventorySlotDTO> slots(read_value<uint16_t>(in));
    for (InventorySlotDTO& slot: slots) {
        slot.item_id = read_value<uint16_t>(in);
        slot.quality = read_value<uint8_t>(in);
        slot.quantity = read_value<uint8_t>(in);
    }
    return slots;
}

void GameSaver::write_player(std::ofstream& out, const PlayerSave& player) {
    write_string(out, player.name);
    write_value<uint16_t>(out, static_cast<uint16_t>(player.skin.size()));
    for (const SkinLayerDTO& layer: player.skin) {
        write_value<uint8_t>(out, layer.layer_id);
        write_value<uint16_t>(out, layer.custo_id);
    }
    write_value<uint16_t>(out, player.hp);
    write_value<uint16_t>(out, player.energy);
    write_value<uint16_t>(out, player.gold);
    write_value<uint16_t>(out, player.max_hp);
    write_value<uint16_t>(out, player.max_energy);
    write_slots(out, player.inventory);
}

PlayerSave GameSaver::read_player(std::ifstream& in) {
    PlayerSave player;
    player.name = read_string(in);
    player.skin.resize(read_value<uint16_t>(in));
    for (SkinLayerDTO& layer: player.skin) {
        layer.layer_id = read_value<uint8_t>(in);
        layer.custo_id = read_value<uint16_t>(in);
    }
    player.hp = read_value<uint16_t>(in);
    player.energy = read_value<uint16_t>(in);
    player.gold = read_value<uint16_t>(in);
    player.max_hp = read_value<uint16_t>(in);
    player.max_energy = read_value<uint16_t>(in);
    player.inventory = read_slots(in);
    return player;
}

void GameSaver::write_tile(std::ofstream& out, const TileSave& tile) {
    write_value<uint16_t>(out, tile.x);
    write_value<uint16_t>(out, tile.y);
    write_value<uint16_t>(out, tile.seed);
    write_value<uint16_t>(out, tile.days_grown);
    write_value<uint8_t>(out, tile.watered ? 1 : 0);
    write_value<uint16_t>(out, tile.days_dry);
    write_value<uint8_t>(out, tile.withered ? 1 : 0);
    write_value<uint32_t>(out, tile.water_delay_total);
    write_value<uint16_t>(out, tile.days_needing_water);
    write_value<uint16_t>(out, tile.days_waiting_harvest);
    write_value<uint8_t>(out, tile.waterings_today);
    write_value<int8_t>(out, tile.last_watered_window);
}

TileSave GameSaver::read_tile(std::ifstream& in) {
    TileSave tile;
    tile.x = read_value<uint16_t>(in);
    tile.y = read_value<uint16_t>(in);
    tile.seed = read_value<uint16_t>(in);
    tile.days_grown = read_value<uint16_t>(in);
    tile.watered = read_value<uint8_t>(in) != 0;
    tile.days_dry = read_value<uint16_t>(in);
    tile.withered = read_value<uint8_t>(in) != 0;
    tile.water_delay_total = read_value<uint32_t>(in);
    tile.days_needing_water = read_value<uint16_t>(in);
    tile.days_waiting_harvest = read_value<uint16_t>(in);
    tile.waterings_today = read_value<uint8_t>(in);
    tile.last_watered_window = read_value<int8_t>(in);
    return tile;
}

void GameSaver::write_loot(std::ofstream& out, const LootSave& drop) {
    write_value<uint8_t>(out, drop.zone);
    write_value<uint16_t>(out, drop.x);
    write_value<uint16_t>(out, drop.y);
    write_value<uint16_t>(out, drop.item_type);
    write_value<uint8_t>(out, drop.quality);
    write_value<uint8_t>(out, drop.quantity);
}

LootSave GameSaver::read_loot(std::ifstream& in) {
    LootSave drop;
    drop.zone = read_value<uint8_t>(in);
    drop.x = read_value<uint16_t>(in);
    drop.y = read_value<uint16_t>(in);
    drop.item_type = read_value<uint16_t>(in);
    drop.quality = read_value<uint8_t>(in);
    drop.quantity = read_value<uint8_t>(in);
    return drop;
}

void GameSaver::write_chest(std::ofstream& out, const ChestSave& chest) {
    write_value<uint16_t>(out, chest.x);
    write_value<uint16_t>(out, chest.y);
    write_slots(out, chest.items);
}

ChestSave GameSaver::read_chest(std::ifstream& in) {
    ChestSave chest;
    chest.x = read_value<uint16_t>(in);
    chest.y = read_value<uint16_t>(in);
    chest.items = read_slots(in);
    return chest;
}

void GameSaver::write_animal(std::ofstream& out, const AnimalSave& animal) {
    write_value<uint8_t>(out, animal.kind);
    write_value<uint16_t>(out, animal.x);
    write_value<uint16_t>(out, animal.y);
    write_value<uint16_t>(out, animal.days_since_product);
    write_value<uint8_t>(out, animal.product_ready ? 1 : 0);
}

AnimalSave GameSaver::read_animal(std::ifstream& in) {
    AnimalSave animal;
    animal.kind = read_value<uint8_t>(in);
    animal.x = read_value<uint16_t>(in);
    animal.y = read_value<uint16_t>(in);
    animal.days_since_product = read_value<uint16_t>(in);
    animal.product_ready = read_value<uint8_t>(in) != 0;
    return animal;
}

void GameSaver::write_furniture(std::ofstream& out, const FurnitureSave& furniture) {
    write_value<uint8_t>(out, furniture.zone);
    write_value<uint16_t>(out, furniture.item_type);
    write_value<uint16_t>(out, furniture.x);
    write_value<uint16_t>(out, furniture.y);
}

FurnitureSave GameSaver::read_furniture(std::ifstream& in) {
    FurnitureSave furniture;
    furniture.zone = read_value<uint8_t>(in);
    furniture.item_type = read_value<uint16_t>(in);
    furniture.x = read_value<uint16_t>(in);
    furniture.y = read_value<uint16_t>(in);
    return furniture;
}

void GameSaver::write_bed(std::ofstream& out, const BedSave& bed) {
    write_string(out, bed.player_name);
    write_value<uint16_t>(out, bed.x);
    write_value<uint16_t>(out, bed.y);
}

BedSave GameSaver::read_bed(std::ifstream& in) {
    BedSave bed;
    bed.player_name = read_string(in);
    bed.x = read_value<uint16_t>(in);
    bed.y = read_value<uint16_t>(in);
    return bed;
}

void GameSaver::write_community_center(std::ofstream& out, const WorldSave& state) {
    write_value<uint16_t>(out, static_cast<uint16_t>(state.community_center.size()));
    for (const std::vector<uint32_t>& set_progress: state.community_center) {
        write_value<uint16_t>(out, static_cast<uint16_t>(set_progress.size()));
        for (uint32_t value: set_progress) write_value<uint32_t>(out, value);
    }
    write_value<uint8_t>(out, state.market.pending ? 1 : 0);
    write_value<uint8_t>(out, state.market.active ? 1 : 0);
}

void GameSaver::read_community_center(std::ifstream& in, WorldSave& state) {
    state.community_center.resize(read_value<uint16_t>(in));
    for (std::vector<uint32_t>& set_progress: state.community_center) {
        set_progress.resize(read_value<uint16_t>(in));
        for (uint32_t& value: set_progress) value = read_value<uint32_t>(in);
    }
    state.market.pending = read_value<uint8_t>(in) != 0;
    state.market.active = read_value<uint8_t>(in) != 0;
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
        for (const PlayerSave& player: state.players) write_player(out, player);

        write_value<uint16_t>(out, static_cast<uint16_t>(state.tilled_tiles.size()));
        for (const TileSave& tile: state.tilled_tiles) write_tile(out, tile);

        write_value<uint16_t>(out, static_cast<uint16_t>(state.loot.size()));
        for (const LootSave& drop: state.loot) write_loot(out, drop);

        write_value<uint16_t>(out, static_cast<uint16_t>(state.chests.size()));
        for (const ChestSave& chest: state.chests) write_chest(out, chest);

        write_value<uint16_t>(out, static_cast<uint16_t>(state.animals.size()));
        for (const AnimalSave& animal: state.animals) write_animal(out, animal);

        write_community_center(out, state);

        write_value<uint16_t>(out, static_cast<uint16_t>(state.furniture.size()));
        for (const FurnitureSave& furniture: state.furniture) write_furniture(out, furniture);

        write_value<uint16_t>(out, static_cast<uint16_t>(state.beds.size()));
        for (const BedSave& bed: state.beds) write_bed(out, bed);

        if (!out) {
            std::cerr << "Error escribiendo " << tmp_path << "\n";
            return;
        }
    }
    std::filesystem::rename(tmp_path, path);

    std::cout << "Guardado dia " << state.day << " en " << path << ": " << state.players.size()
              << " jugadores, " << state.tilled_tiles.size() << " tiles tratados, "
              << state.loot.size() << " items en el piso, " << state.chests.size() << " cofres, "
              << state.animals.size() << " animales, " << state.furniture.size() << " muebles\n";
}

std::optional<WorldSave> GameSaver::load() const {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return std::nullopt;

    WorldSave state;
    read_header_from(in);
    state.day = read_value<uint16_t>(in);

    state.players.resize(read_value<uint16_t>(in));
    for (PlayerSave& player: state.players) player = read_player(in);

    state.tilled_tiles.resize(read_value<uint16_t>(in));
    for (TileSave& tile: state.tilled_tiles) tile = read_tile(in);

    state.loot.resize(read_value<uint16_t>(in));
    for (LootSave& drop: state.loot) drop = read_loot(in);

    state.chests.resize(read_value<uint16_t>(in));
    for (ChestSave& chest: state.chests) chest = read_chest(in);

    state.animals.resize(read_value<uint16_t>(in));
    for (AnimalSave& animal: state.animals) animal = read_animal(in);

    read_community_center(in, state);

    state.furniture.resize(read_value<uint16_t>(in));
    for (FurnitureSave& furniture: state.furniture) furniture = read_furniture(in);

    state.beds.resize(read_value<uint16_t>(in));
    for (BedSave& bed: state.beds) bed = read_bed(in);

    if (!in) {
        std::cerr << "Archivo de guardado corrupto: " << path << "\n";
        return std::nullopt;
    }
    return state;
}
