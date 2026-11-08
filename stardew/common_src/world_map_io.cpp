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

namespace {

// Tope de sanidad para coordenadas y dimensiones leidas del archivo.
// Los rangos especificos (spawn dentro de la zona, darkness 0..100, etc.)
// los validan los setters de Zone, asi hay una sola fuente de verdad.
constexpr int MAX_COORD = 10000;
constexpr int64_t MAX_TILE_ID = 65535;
constexpr int64_t MAX_COLLISION = 1;

// ---------------------------------------------------------------------------
// Lectura de campos
// Los mensajes solo nombran el campo; el contexto (zona, entidad) lo agrega
// quien llama, envolviendo la excepcion.
// ---------------------------------------------------------------------------

std::string field(std::string_view key) {
    return "campo '" + std::string(key) + "'";
}

int checked_int(const toml::node_view<const toml::node>& node, std::string_view key, int min_val, int max_val) {
    if (!node.is_integer()) {
        throw std::runtime_error(field(key) + " debe ser un entero");
    }
    const int64_t val = *node.value<int64_t>();
    if (val < min_val || val > max_val) {
        throw std::runtime_error(field(key) + " fuera de rango [" + std::to_string(min_val) + ", " +
                                 std::to_string(max_val) + "]: " + std::to_string(val));
    }
    return static_cast<int>(val);
}

int read_int(const toml::table& tbl, std::string_view key, int def, int min_val, int max_val) {
    const auto node = tbl[key];
    if (!node) {
        return def;
    }
    return checked_int(node, key, min_val, max_val);
}

int read_required_int(const toml::table& tbl, std::string_view key, int min_val, int max_val) {
    const auto node = tbl[key];
    if (!node) {
        throw std::runtime_error("falta el " + field(key));
    }
    return checked_int(node, key, min_val, max_val);
}

std::string read_string(const toml::table& tbl, std::string_view key, std::string_view def) {
    const auto node = tbl[key];
    if (!node) {
        return std::string(def);
    }
    if (!node.is_string()) {
        throw std::runtime_error(field(key) + " debe ser un texto");
    }
    return *node.value<std::string>();
}

std::string read_required_string(const toml::table& tbl, std::string_view key) {
    std::string val = read_string(tbl, key, "");
    if (val.empty()) {
        throw std::runtime_error("falta el " + field(key) + " o esta vacio");
    }
    return val;
}

template <typename T>
std::vector<T> read_cells(const toml::table& tbl, std::string_view key, size_t total, int64_t max_val) {
    const toml::array* arr = tbl[key].as_array();
    if (!arr) {
        throw std::runtime_error("falta el " + field(key) + " (arreglo de cols * rows)");
    }
    if (arr->size() != total) {
        throw std::runtime_error(field(key) + " tiene " + std::to_string(arr->size()) +
                                 " celdas y se esperaban cols * rows = " + std::to_string(total));
    }
    std::vector<T> result;
    result.reserve(total);
    for (size_t i = 0; i < arr->size(); i++) {
        const toml::node& elem = (*arr)[i];
        const auto val = elem.value<int64_t>();
        if (!elem.is_integer() || !val || *val < 0 || *val > max_val) {
            throw std::runtime_error(field(key) + ": valor invalido en la celda " + std::to_string(i));
        }
        result.push_back(static_cast<T>(*val));
    }
    return result;
}

template <typename T>
toml::array write_cells(const std::vector<T>& cells) {
    toml::array arr;
    arr.reserve(cells.size());
    for (T val : cells) {
        arr.push_back(static_cast<int64_t>(val));
    }
    return arr;
}

// Recorre un arreglo de tablas ([[...]]) y llama a `fn` con cada una.
template <typename Fn>
void for_each_table(const toml::table& tbl, std::string_view key, std::string_view item_name, Fn fn) {
    const toml::array* arr = tbl[key].as_array();
    if (!arr) {
        return;
    }
    for (size_t i = 0; i < arr->size(); i++) {
        const std::string ctx = std::string(item_name) + " #" + std::to_string(i);
        const toml::table* item = (*arr)[i].as_table();
        if (!item) {
            throw std::runtime_error(ctx + ": no es una tabla");
        }
        try {
            fn(*item);
        } catch (const std::exception& e) {
            throw std::runtime_error(ctx + ": " + e.what());
        }
    }
}

EntityPlacement parse_entity(const toml::table& tbl) {
    EntityPlacement e;
    e.type = read_required_string(tbl, "type");
    e.id = read_string(tbl, "id", "");
    e.x = read_required_int(tbl, "x", 0, MAX_COORD);
    e.y = read_required_int(tbl, "y", 0, MAX_COORD);
    e.w = read_int(tbl, "w", 1, 1, MAX_COORD);
    e.h = read_int(tbl, "h", 1, 1, MAX_COORD);
    return e;
}

Warp parse_warp(const toml::table& tbl) {
    Warp w;
    w.x = read_required_int(tbl, "x", 0, MAX_COORD);
    w.y = read_required_int(tbl, "y", 0, MAX_COORD);
    w.to_zone = read_required_string(tbl, "to");
    w.to_x = read_required_int(tbl, "to_x", 0, MAX_COORD);
    w.to_y = read_required_int(tbl, "to_y", 0, MAX_COORD);
    return w;
}

Zone parse_zone(const toml::table& tbl, size_t index) {
    std::string ctx = "zona #" + std::to_string(index);
    try {
        const std::string id = read_required_string(tbl, "id");
        ctx = "zona '" + id + "'";

        const ZoneKind kind = zone_kind_from_string(read_required_string(tbl, "kind"));
        const int cols = read_required_int(tbl, "cols", 1, MAX_COORD);
        const int rows = read_required_int(tbl, "rows", 1, MAX_COORD);

        Zone zone(id, kind, cols, rows, EMPTY_TILE);

        const int default_level = (kind == ZoneKind::Mine) ? 1 : 0;
        zone.set_level(read_int(tbl, "level", default_level, 0, MAX_COORD));
        zone.set_spawn(read_int(tbl, "spawn_x", 0, 0, MAX_COORD), read_int(tbl, "spawn_y", 0, 0, MAX_COORD));
        zone.set_music(read_string(tbl, "music", ""));
        zone.set_ambient(read_string(tbl, "ambient", ""));
        zone.set_darkness(read_int(tbl, "darkness", 0, 0, MAX_COORD));

        const size_t total = static_cast<size_t>(cols) * static_cast<size_t>(rows);
        zone.set_cells(read_cells<uint16_t>(tbl, "ground", total, MAX_TILE_ID),
                       read_cells<uint16_t>(tbl, "objects", total, MAX_TILE_ID),
                       read_cells<uint8_t>(tbl, "collision", total, MAX_COLLISION));

        for_each_table(tbl, "entities", "entidad",
                       [&zone](const toml::table& t) { zone.place_entity(parse_entity(t)); });
        for_each_table(tbl, "warps", "warp", [&zone](const toml::table& t) { zone.add_warp(parse_warp(t)); });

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
    tbl.insert("kind", zone_kind_to_string(z.get_kind()));
    tbl.insert("level", static_cast<int64_t>(z.get_level()));
    tbl.insert("cols", static_cast<int64_t>(z.get_cols()));
    tbl.insert("rows", static_cast<int64_t>(z.get_rows()));
    tbl.insert("spawn_x", static_cast<int64_t>(z.get_spawn_x()));
    tbl.insert("spawn_y", static_cast<int64_t>(z.get_spawn_y()));
    tbl.insert("music", z.get_music());
    tbl.insert("ambient", z.get_ambient());
    tbl.insert("darkness", static_cast<int64_t>(z.get_darkness()));

    tbl.insert("ground", write_cells(z.get_ground()));
    tbl.insert("objects", write_cells(z.get_objects()));
    tbl.insert("collision", write_cells(z.get_collision()));

    toml::array entities;
    for (const auto& e : z.get_entities()) {
        entities.push_back(entity_to_table(e));
    }
    tbl.insert("entities", std::move(entities));

    toml::array warps;
    for (const auto& w : z.get_warps()) {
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
    for (const auto& z : world.get_zones()) {
        for (const auto& w : z.get_warps()) {
            const std::string where = "zona '" + z.get_id() + "', warp en (" + std::to_string(w.x) + ", " +
                                      std::to_string(w.y) + ")";
            const Zone* target = world.find_zone(w.to_zone);
            if (!target) {
                throw std::runtime_error(where + ": apunta a la zona inexistente '" + w.to_zone + "'");
            }
            if (!target->in_bounds(w.to_x, w.to_y)) {
                throw std::runtime_error(where + ": el destino (" + std::to_string(w.to_x) + ", " +
                                         std::to_string(w.to_y) + ") esta fuera de '" + w.to_zone + "'");
            }
        }
    }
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

namespace WorldMapIO {

WorldMap load(const std::string& filepath) {
    toml::table data;
    try {
        data = toml::parse_file(filepath);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error("error de sintaxis TOML en '" + filepath + "': " + std::string(e.description()));
    }

    const int version = read_required_int(data, "version", 1, MAX_COORD);
    if (version != MAP_FORMAT_VERSION) {
        throw std::runtime_error("version de formato de mapa no soportada: " + std::to_string(version) +
                                 " (se esperaba " + std::to_string(MAP_FORMAT_VERSION) + ")");
    }

    WorldMap world;
    world.set_name(read_required_string(data, "name"));
    world.set_description(read_string(data, "description", ""));
    world.set_author(read_string(data, "author", ""));
    world.set_start_zone(read_string(data, "start_zone", "farm"));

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

void save(const std::string& filepath, const WorldMap& world) {
    check_structure(world);

    toml::table root;
    root.insert("name", world.get_name());
    root.insert("description", world.get_description());
    root.insert("author", world.get_author());
    root.insert("version", static_cast<int64_t>(MAP_FORMAT_VERSION));
    root.insert("start_zone", world.get_start_zone());

    toml::array zones;
    for (const auto& z : world.get_zones()) {
        zones.push_back(zone_to_table(z));
    }
    root.insert("zones", std::move(zones));

    write_atomically(filepath, root);
}

}  // namespace WorldMapIO
