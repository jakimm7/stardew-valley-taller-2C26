//
// Created by lorenzopuchetta on 3/11/26.
//

#include "world_map_io.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <toml++/toml.hpp>

#include "toml_read.h"

namespace {

constexpr int MAX_COORD = 10000;
constexpr int64_t MAX_COLLISION = 1;

// Lee una grilla de cols*rows enteros en [0, max_val]. Es template porque hay grillas de
// uint16_t (ground, objects) y de uint8_t (collision).
template <typename T>
std::vector<T> read_cells(const toml::table& tbl, std::string_view key, size_t total,
                          int64_t max_val) {
    const std::string field = "campo '" + std::string(key) + "'";
    const toml::array* arr = tbl[key].as_array();
    if (!arr) {
        throw std::runtime_error("falta el " + field + " (arreglo de cols * rows)");
    }
    if (arr->size() != total) {
        throw std::runtime_error(field + " tiene " + std::to_string(arr->size()) +
                                 " celdas y se esperaban cols * rows = " + std::to_string(total));
    }
    std::vector<T> result;
    result.reserve(total);
    for (size_t i = 0; i < arr->size(); i++) {
        const toml::node& elem = (*arr)[i];
        const auto val = elem.value<int64_t>();
        if (!elem.is_integer() || !val || *val < 0 || *val > max_val) {
            throw std::runtime_error(field + ": valor invalido en la celda " + std::to_string(i));
        }
        result.push_back(static_cast<T>(*val));
    }
    return result;
}

template <typename T>
toml::array write_cells(const std::vector<T>& cells) {
    toml::array arr;
    arr.reserve(cells.size());
    for (T val: cells) {
        arr.push_back(static_cast<int64_t>(val));
    }
    return arr;
}


EntityPlacement parse_entity(const toml::table& tbl) {
    EntityPlacement e;
    e.type = TomlRead::read_required_string(tbl, "type");
    e.id = TomlRead::read_string(tbl, "id", "");
    e.x = TomlRead::read_required_int(tbl, "x", 0, MAX_COORD);
    e.y = TomlRead::read_required_int(tbl, "y", 0, MAX_COORD);
    e.w = TomlRead::read_int(tbl, "w", 1, 1, MAX_COORD);
    e.h = TomlRead::read_int(tbl, "h", 1, 1, MAX_COORD);
    return e;
}

Warp parse_warp(const toml::table& tbl) {
    Warp w;
    w.x = TomlRead::read_required_int(tbl, "x", 0, MAX_COORD);
    w.y = TomlRead::read_required_int(tbl, "y", 0, MAX_COORD);
    w.to_zone = TomlRead::read_required_string(tbl, "to");
    w.to_x = TomlRead::read_required_int(tbl, "to_x", 0, MAX_COORD);
    w.to_y = TomlRead::read_required_int(tbl, "to_y", 0, MAX_COORD);
    return w;
}

Zone parse_zone(const toml::table& tbl, size_t index) {
    std::string ctx = "zona #" + std::to_string(index);
    try {
        const std::string id = TomlRead::read_required_string(tbl, "id");
        ctx = "zona '" + id + "'";

        const ZoneKind kind =
                ZoneKindNames::from_string(TomlRead::read_required_string(tbl, "kind"));
        const int cols = TomlRead::read_required_int(tbl, "cols", 1, MAX_COORD);
        const int rows = TomlRead::read_required_int(tbl, "rows", 1, MAX_COORD);

        Zone zone(id, kind, cols, rows, EMPTY_TILE);

        const int default_level = (kind == ZoneKind::Mine) ? 1 : 0;
        zone.set_level(TomlRead::read_int(tbl, "level", default_level, 0, MAX_COORD));
        zone.set_spawn(TomlRead::read_int(tbl, "spawn_x", 0, 0, MAX_COORD),
                       TomlRead::read_int(tbl, "spawn_y", 0, 0, MAX_COORD));
        zone.set_music(TomlRead::read_string(tbl, "music", ""));
        zone.set_ambient(TomlRead::read_string(tbl, "ambient", ""));
        zone.set_darkness(TomlRead::read_int(tbl, "darkness", 0, 0, MAX_DARKNESS));
        zone.set_backdrop(TomlRead::read_string(tbl, "backdrop", ""));
        zone.set_door(TomlRead::read_int(tbl, "door_x", -1, -1, MAX_COORD),
                      TomlRead::read_int(tbl, "door_y", -1, -1, MAX_COORD));

        const size_t total = static_cast<size_t>(cols) * static_cast<size_t>(rows);
        zone.set_cells(read_cells<uint16_t>(tbl, "ground", total, MAX_TILE_ID),
                       read_cells<uint16_t>(tbl, "objects", total, MAX_TILE_ID),
                       read_cells<uint8_t>(tbl, "collision", total, MAX_COLLISION));

        TomlRead::for_each_table(tbl, "entities", "entidad", [&zone](const toml::table& t) {
            zone.place_entity(parse_entity(t));
        });
        TomlRead::for_each_table(tbl, "warps", "warp",
                                 [&zone](const toml::table& t) { zone.add_warp(parse_warp(t)); });

        return zone;
    } catch (const std::exception& e) {
        throw std::runtime_error(ctx + ": " + e.what());
    }
}

toml::table entity_to_table(const EntityPlacement& e) {
    toml::table tbl;
    tbl.insert("type", e.type);
    tbl.insert("id", e.id);
    tbl.insert("x", static_cast<int64_t>(e.x));
    tbl.insert("y", static_cast<int64_t>(e.y));
    tbl.insert("w", static_cast<int64_t>(e.w));
    tbl.insert("h", static_cast<int64_t>(e.h));
    return tbl;
}

toml::table warp_to_table(const Warp& w) {
    toml::table tbl;
    tbl.insert("x", static_cast<int64_t>(w.x));
    tbl.insert("y", static_cast<int64_t>(w.y));
    tbl.insert("to", w.to_zone);
    tbl.insert("to_x", static_cast<int64_t>(w.to_x));
    tbl.insert("to_y", static_cast<int64_t>(w.to_y));
    return tbl;
}

toml::table zone_to_table(const Zone& z) {
    toml::table tbl;
    tbl.insert("id", z.get_id());
    tbl.insert("kind", ZoneKindNames::to_string(z.get_kind()));
    tbl.insert("level", static_cast<int64_t>(z.get_level()));
    tbl.insert("cols", static_cast<int64_t>(z.get_cols()));
    tbl.insert("rows", static_cast<int64_t>(z.get_rows()));
    tbl.insert("spawn_x", static_cast<int64_t>(z.get_spawn_x()));
    tbl.insert("spawn_y", static_cast<int64_t>(z.get_spawn_y()));
    tbl.insert("music", z.get_music());
    tbl.insert("ambient", z.get_ambient());
    tbl.insert("darkness", static_cast<int64_t>(z.get_darkness()));
    if (!z.get_backdrop().empty())
        tbl.insert("backdrop", z.get_backdrop());
    if (z.has_door()) {
        tbl.insert("door_x", static_cast<int64_t>(z.get_door_x()));
        tbl.insert("door_y", static_cast<int64_t>(z.get_door_y()));
    }

    tbl.insert("ground", write_cells(z.get_ground()));
    tbl.insert("objects", write_cells(z.get_objects()));
    tbl.insert("collision", write_cells(z.get_collision()));

    toml::array entities;
    for (const auto& e: z.get_entities()) {
        entities.push_back(entity_to_table(e));
    }
    tbl.insert("entities", std::move(entities));

    toml::array warps;
    for (const auto& w: z.get_warps()) {
        warps.push_back(warp_to_table(w));
    }
    tbl.insert("warps", std::move(warps));
    return tbl;
}


void check_structure(const WorldMap& world) {
    if (world.get_name().empty()) {
        throw std::runtime_error("el mundo debe tener nombre");
    }
    if (world.zone_count() == 0) {
        throw std::runtime_error("el mundo debe tener al menos una zona");
    }
    if (!world.find_zone(world.get_start_zone())) {
        throw std::runtime_error("start_zone '" + world.get_start_zone() + "' no existe");
    }
    for (const auto& z: world.get_zones()) {
        for (const auto& w: z.get_warps()) {
            const std::string where = "zona '" + z.get_id() + "', warp en (" + std::to_string(w.x) +
                                      ", " + std::to_string(w.y) + ")";
            const Zone* target = world.find_zone(w.to_zone);
            if (!target) {
                throw std::runtime_error(where + ": apunta a la zona inexistente '" + w.to_zone +
                                         "'");
            }
            if (!target->in_bounds(w.to_x, w.to_y)) {
                throw std::runtime_error(where + ": el destino (" + std::to_string(w.to_x) + ", " +
                                         std::to_string(w.to_y) + ") esta fuera de '" + w.to_zone +
                                         "'");
            }
        }
    }
}

WorldMap world_from_table(const toml::table& data) {
    const int version = TomlRead::read_required_int(data, "version", 1, MAX_COORD);
    if (version != MAP_FORMAT_VERSION) {
        throw std::runtime_error(
                "version de formato de mapa no soportada: " + std::to_string(version) +
                " (se esperaba " + std::to_string(MAP_FORMAT_VERSION) + ")");
    }

    WorldMap world;
    world.set_name(TomlRead::read_required_string(data, "name"));
    world.set_description(TomlRead::read_string(data, "description", ""));
    world.set_author(TomlRead::read_string(data, "author", ""));
    world.set_start_zone(TomlRead::read_string(data, "start_zone", FARM_ZONE_ID));

    const toml::array* zones = data["zones"].as_array();
    if (!zones || zones->empty()) {
        throw std::runtime_error("el archivo no contiene [[zones]]");
    }
    for (size_t i = 0; i < zones->size(); i++) {
        const toml::table* zone_tbl = (*zones)[i].as_table();
        if (!zone_tbl) {
            throw std::runtime_error("zona #" + std::to_string(i) + ": no es una tabla");
        }
        world.add_zone(parse_zone(*zone_tbl, i));
    }

    check_structure(world);
    return world;
}

// Escribe primero a un archivo temporal y despues lo renombra sobre el destino.
void write_atomically(const std::string& filepath, const toml::table& root) {
    const std::string tmp_path = filepath + ".tmp";
    {
        std::ofstream file(tmp_path, std::ios::trunc);
        if (!file.is_open()) {
            throw std::runtime_error("no se pudo abrir para escritura: " + tmp_path);
        }
        file << root << "\n";
        file.flush();
        if (!file.good()) {
            file.close();
            std::filesystem::remove(tmp_path);
            throw std::runtime_error("error al escribir: " + tmp_path);
        }
    }
    std::error_code ec;
    std::filesystem::rename(tmp_path, filepath, ec);
    if (ec) {
        std::filesystem::remove(tmp_path);
        throw std::runtime_error("no se pudo reemplazar '" + filepath + "': " + ec.message());
    }
}

}  // namespace

WorldMap WorldMapIO::load(const std::string& filepath) {
    try {
        return world_from_table(toml::parse_file(filepath));
    } catch (const toml::parse_error& e) {
        throw std::runtime_error("error de sintaxis TOML en '" + filepath +
                                 "': " + std::string(e.description()));
    }
}

WorldMap WorldMapIO::load_from_string(const std::string& text) {
    try {
        return world_from_table(toml::parse(text));
    } catch (const toml::parse_error& e) {
        throw std::runtime_error("error de sintaxis TOML en el mapa recibido: " +
                                 std::string(e.description()));
    }
}

void WorldMapIO::save(const std::string& filepath, const WorldMap& world) {
    check_structure(world);

    toml::table root;
    root.insert("name", world.get_name());
    root.insert("description", world.get_description());
    root.insert("author", world.get_author());
    root.insert("version", static_cast<int64_t>(MAP_FORMAT_VERSION));
    root.insert("start_zone", world.get_start_zone());

    toml::array zones;
    for (const auto& z: world.get_zones()) {
        zones.push_back(zone_to_table(z));
    }
    root.insert("zones", std::move(zones));

    write_atomically(filepath, root);
}
