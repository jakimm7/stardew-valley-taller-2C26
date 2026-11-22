//
// Created by lorenzopuchetta on 8/11/26.
//

#include "tile_catalog.h"

#include <stdexcept>
#include <string>
#include <utility>

#include <toml++/toml.hpp>

#include "toml_read.h"

namespace {

constexpr int MAX_PIXELS = 100000;
constexpr int MAX_FOOTPRINT = 1000;

TileLayer parse_layer(const std::string& str) {
    if (str == "ground") return TileLayer::Ground;
    if (str == "objects") return TileLayer::Objects;
    throw std::runtime_error("layer invalido '" + str + "' (debe ser 'ground' u 'objects')");
}

std::vector<ZoneKind> parse_zones(const toml::table& tbl) {
    const toml::array* arr = tbl["zones"].as_array();
    if (!arr || arr->empty()) {
        throw std::runtime_error("'zones' debe ser un arreglo no vacio");
    }
    std::vector<ZoneKind> result;
    result.reserve(arr->size());
    for (const auto& elem : *arr) {
        const auto str = elem.value<std::string>();
        if (!elem.is_string() || !str) {
            throw std::runtime_error("'zones' solo puede contener textos");
        }
        result.push_back(ZoneKindNames::from_string(*str));
    }
    return result;
}

Rgb parse_rgb(const toml::table& tbl, const std::string& key) {
    const std::string error = "'" + key + "' debe tener exactamente 3 enteros entre 0 y 255";
    const toml::array* arr = tbl[key].as_array();
    if (!arr || arr->size() != 3) {
        throw std::runtime_error(error);
    }
    int channels[3]{};
    for (size_t i = 0; i < 3; ++i) {
        const auto val = (*arr)[i].value<int64_t>();
        if (!(*arr)[i].is_integer() || !val || *val < 0 || *val > 255) {
            throw std::runtime_error(error);
        }
        channels[i] = static_cast<int>(*val);
    }
    return Rgb{channels[0], channels[1], channels[2]};
}

Rgb parse_color(const toml::table& tbl) {
    return tbl.contains("color") ? parse_rgb(tbl, "color") : Rgb{};
}

SpriteRef parse_sprite(const toml::table& tbl) {
    SpriteRef sp;
    sp.sheet = TomlRead::read_string(tbl, "sheet", "");
    sp.x = TomlRead::read_int(tbl, "x", 0, 0, MAX_PIXELS);
    sp.y = TomlRead::read_int(tbl, "y", 0, 0, MAX_PIXELS);
    const int min_size = sp.sheet.empty() ? 0 : 1;
    sp.w = TomlRead::read_int(tbl, "w", 0, min_size, MAX_PIXELS);
    sp.h = TomlRead::read_int(tbl, "h", 0, min_size, MAX_PIXELS);
    if (!sp.sheet.empty() && (sp.w == 0 || sp.h == 0)) {
        throw std::runtime_error("con 'sheet' hacen falta 'w' y 'h'");
    }
    return sp;
}

AutotileDef parse_autotile(const toml::table& tbl) {
    AutotileDef def;
    def.over = static_cast<uint16_t>(TomlRead::read_required_int(tbl, "over", 1, MAX_TILE_ID));
    def.block_x = TomlRead::read_required_int(tbl, "block_x", 0, MAX_PIXELS);
    def.block_y = TomlRead::read_required_int(tbl, "block_y", 0, MAX_PIXELS);
    def.inner_x = TomlRead::read_required_int(tbl, "inner_x", 0, MAX_PIXELS);
    def.inner_y = TomlRead::read_required_int(tbl, "inner_y", 0, MAX_PIXELS);
    TomlRead::for_each_table(tbl, "recolor", "recolor", [&def](const toml::table& swap) {
        def.recolor.push_back(ColorSwap{parse_rgb(swap, "from"), parse_rgb(swap, "to")});
    });
    return def;
}

TileDef parse_tile(const toml::table& tbl) {
    TileDef def;
    def.id = static_cast<uint16_t>(TomlRead::read_required_int(tbl, "id", 1, MAX_TILE_ID));
    try {
        def.name = TomlRead::read_required_string(tbl, "name");
        def.sprite = parse_sprite(tbl);
        def.layer = parse_layer(TomlRead::read_string(tbl, "layer", "ground"));
        def.walkable = TomlRead::read_bool(tbl, "walkable", true);
        def.zones = parse_zones(tbl);
        def.color = parse_color(tbl);
        TomlRead::for_each_table(tbl, "recolor", "recolor", [&def](const toml::table& swap) {
            def.recolor.push_back(ColorSwap{parse_rgb(swap, "from"), parse_rgb(swap, "to")});
        });
        TomlRead::for_each_table(tbl, "autotile", "autotile", [&def](const toml::table& t) {
            def.autotiles.push_back(parse_autotile(t));
        });
    } catch (const std::exception& e) {
        throw std::runtime_error("id " + std::to_string(def.id) + ": " + e.what());
    }
    return def;
}

// 'collision' opcional: foot_h textos de foot_w caracteres, cada uno '#' (bloquea) o '.' (se camina).
std::vector<std::string> parse_collision(const toml::table& tbl, int foot_w, int foot_h) {
    std::vector<std::string> rows;
    const toml::array* arr = tbl["collision"].as_array();
    if (!arr) return rows;
    if (static_cast<int>(arr->size()) != foot_h) {
        throw std::runtime_error("'collision' tiene que tener foot_h = " + std::to_string(foot_h) + " filas");
    }
    for (const auto& elem : *arr) {
        const auto row = elem.value<std::string>();
        if (!row || static_cast<int>(row->size()) != foot_w ||
            row->find_first_not_of("#.") != std::string::npos) {
            throw std::runtime_error("cada fila de 'collision' tiene que tener foot_w = " +
                                     std::to_string(foot_w) + " caracteres, solo '#' o '.'");
        }
        rows.push_back(*row);
    }
    return rows;
}

EntityDef parse_entity(const toml::table& tbl) {
    EntityDef def;
    def.type = TomlRead::read_required_string(tbl, "type");
    try {
        def.name = TomlRead::read_required_string(tbl, "name");
        def.sprite = parse_sprite(tbl);
        def.foot_w = TomlRead::read_required_int(tbl, "foot_w", 1, MAX_FOOTPRINT);
        def.foot_h = TomlRead::read_required_int(tbl, "foot_h", 1, MAX_FOOTPRINT);
        def.solid = TomlRead::read_bool(tbl, "solid", true);
        def.unique = TomlRead::read_bool(tbl, "unique", false);
        def.door_x = TomlRead::read_int(tbl, "door_x", -1, -1, MAX_FOOTPRINT - 1);
        def.collision = parse_collision(tbl, def.foot_w, def.foot_h);
        def.door_w = TomlRead::read_int(tbl, "door_w", 1, 1, MAX_FOOTPRINT);
        if (def.door_column() + def.door_w > def.foot_w) {
            throw std::runtime_error("la puerta (door_x + door_w) se sale de la huella");
        }
        def.zones = parse_zones(tbl);
        def.color = parse_color(tbl);
    } catch (const std::exception& e) {
        throw std::runtime_error("'" + def.type + "': " + e.what());
    }
    return def;
}

}  // namespace

TileCatalog TileCatalog::load(const std::string& path) {
    toml::table data;
    try {
        data = toml::parse_file(path);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error("tiles.toml: error de sintaxis: " + std::string(e.description()));
    }

    TileCatalog catalog;
    try {
        if (!data["tiles"].as_array() || data["tiles"].as_array()->empty()) {
            throw std::runtime_error("no contiene [[tiles]]");
        }
        TomlRead::for_each_table(data, "tiles", "tile",
                                 [&catalog](const toml::table& t) { catalog.add_tile(parse_tile(t)); });
        TomlRead::for_each_table(data, "entities", "entidad",
                                 [&catalog](const toml::table& t) { catalog.add_entity(parse_entity(t)); });

        const toml::table* ground = data["default_ground"].as_table();
        if (!ground) {
            throw std::runtime_error("falta la seccion [default_ground]");
        }
        for (ZoneKind kind : {ZoneKind::Farm, ZoneKind::Town, ZoneKind::Mine, ZoneKind::Interior}) {
            const std::string key = ZoneKindNames::to_string(kind);
            try {
                catalog.set_default_ground(
                        kind, static_cast<uint16_t>(TomlRead::read_required_int(*ground, key, 1, MAX_TILE_ID)));
            } catch (const std::exception& e) {
                throw std::runtime_error("[default_ground]." + key + ": " + e.what());
            }
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("tiles.toml: " + std::string(e.what()));
    }
    return catalog;
}

void TileCatalog::add_tile(TileDef def) {
    if (tile_index.contains(def.id)) {
        throw std::runtime_error("id " + std::to_string(def.id) + " duplicado");
    }
    tile_index[def.id] = tile_defs.size();
    tile_defs.push_back(std::move(def));
}

void TileCatalog::add_entity(EntityDef def) {
    if (entity_index.contains(def.type)) {
        throw std::runtime_error("type '" + def.type + "' duplicado");
    }
    entity_index[def.type] = entity_defs.size();
    entity_defs.push_back(std::move(def));
}

void TileCatalog::set_default_ground(ZoneKind kind, uint16_t tile_id) {
    const TileDef* tile = find_tile(tile_id);
    const std::string which = "el tile id " + std::to_string(tile_id);
    if (!tile) {
        throw std::runtime_error(which + " no existe");
    }
    if (tile->layer != TileLayer::Ground) {
        throw std::runtime_error(which + " no es de capa 'ground'");
    }
    if (!tile->allowed_in(kind)) {
        throw std::runtime_error(which + " no esta permitido en zonas '" + ZoneKindNames::to_string(kind) + "'");
    }
    default_ground[static_cast<size_t>(kind)] = tile_id;
}

const TileDef* TileCatalog::find_tile(uint16_t id) const {
    auto it = tile_index.find(id);
    return (it != tile_index.end()) ? &tile_defs[it->second] : nullptr;
}

const EntityDef* TileCatalog::find_entity(const std::string& type) const {
    auto it = entity_index.find(type);
    return (it != entity_index.end()) ? &entity_defs[it->second] : nullptr;
}

bool TileCatalog::is_walkable(uint16_t id) const {
    if (id == EMPTY_TILE) return true;
    const TileDef* tile = find_tile(id);
    return tile ? tile->walkable : false;
}

uint16_t TileCatalog::default_ground_for(ZoneKind kind) const {
    return default_ground[static_cast<size_t>(kind)];
}
