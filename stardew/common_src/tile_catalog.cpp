//
// Created by lorenzopuchetta on 8/11/26.
//

#include "tile_catalog.h"

#include <algorithm>
#include <stdexcept>
#include <string>

#include <toml++/toml.hpp>

#include "toml_read.h"

namespace {

using TomlRead::for_each_table;
using TomlRead::read_bool;
using TomlRead::read_int;
using TomlRead::read_required_int;
using TomlRead::read_required_string;
using TomlRead::read_string;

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
        result.push_back(zone_kind_from_string(*str));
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
    if (!tbl.contains("color")) {
        return Rgb{};
    }
    return parse_rgb(tbl, "color");
}

SpriteRef parse_sprite(const toml::table& tbl) {
    SpriteRef sp;
    sp.sheet = read_string(tbl, "sheet", "");
    sp.x = read_int(tbl, "x", 0, 0, MAX_PIXELS);
    sp.y = read_int(tbl, "y", 0, 0, MAX_PIXELS);
    if (sp.sheet.empty()) {
        sp.w = read_int(tbl, "w", 0, 0, MAX_PIXELS);
        sp.h = read_int(tbl, "h", 0, 0, MAX_PIXELS);
    } else {
        sp.w = read_required_int(tbl, "w", 1, MAX_PIXELS);
        sp.h = read_required_int(tbl, "h", 1, MAX_PIXELS);
    }
    return sp;
}

std::vector<AutotileDef> parse_autotiles(const toml::table& tbl) {
    std::vector<AutotileDef> autotiles;
    const toml::array* arr = tbl["autotile"].as_array();
    if (!arr)
        return autotiles;
    for (const toml::node& node: *arr) {
        const toml::table* fields = node.as_table();
        if (!fields)
            throw std::runtime_error("'autotile' debe ser una lista de tablas");
        AutotileDef def;
        def.over = static_cast<uint16_t>(read_required_int(*fields, "over", 1, 65535));
        def.block_x = read_required_int(*fields, "block_x", 0, MAX_PIXELS);
        def.block_y = read_required_int(*fields, "block_y", 0, MAX_PIXELS);
        def.inner_x = read_required_int(*fields, "inner_x", 0, MAX_PIXELS);
        def.inner_y = read_required_int(*fields, "inner_y", 0, MAX_PIXELS);
        if (const toml::array* swaps = (*fields)["recolor"].as_array()) {
            for (const toml::node& swap_node: *swaps) {
                const toml::table* swap = swap_node.as_table();
                if (!swap)
                    throw std::runtime_error("'recolor' debe ser una lista de {from, to}");
                def.recolor.push_back(ColorSwap{parse_rgb(*swap, "from"), parse_rgb(*swap, "to")});
            }
        }
        autotiles.push_back(def);
    }
    return autotiles;
}

}  // namespace

bool TileDef::allowed_in(ZoneKind k) const {
    return std::find(zones.begin(), zones.end(), k) != zones.end();
}

bool EntityDef::allowed_in(ZoneKind k) const {
    return std::find(zones.begin(), zones.end(), k) != zones.end();
}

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
        for_each_table(data, "tiles", "tile", [&catalog](const toml::table& tbl) {
            TileDef def;
            def.id = static_cast<uint16_t>(read_required_int(tbl, "id", 1, 65535));
            if (catalog.tile_index_.contains(def.id)) {
                throw std::runtime_error("id " + std::to_string(def.id) + " duplicado");
            }
            try {
                def.name = read_required_string(tbl, "name");
                def.sprite = parse_sprite(tbl);
                def.layer = parse_layer(read_string(tbl, "layer", "ground"));
                def.walkable = read_bool(tbl, "walkable", true);
                def.zones = parse_zones(tbl);
                def.color = parse_color(tbl);
                def.autotiles = parse_autotiles(tbl);
            } catch (const std::exception& e) {
                throw std::runtime_error("id " + std::to_string(def.id) + ": " + e.what());
            }
            catalog.tile_index_[def.id] = catalog.tiles_.size();
            catalog.tiles_.push_back(std::move(def));
        });

        for_each_table(data, "entities", "entidad", [&catalog](const toml::table& tbl) {
            EntityDef def;
            def.type = read_required_string(tbl, "type");
            if (catalog.entity_index_.contains(def.type)) {
                throw std::runtime_error("type '" + def.type + "' duplicado");
            }
            try {
                def.name = read_required_string(tbl, "name");
                def.sprite = parse_sprite(tbl);
                def.foot_w = read_required_int(tbl, "foot_w", 1, MAX_FOOTPRINT);
                def.foot_h = read_required_int(tbl, "foot_h", 1, MAX_FOOTPRINT);
                def.solid = read_bool(tbl, "solid", true);
                def.unique = read_bool(tbl, "unique", false);
                def.needs_id = read_bool(tbl, "needs_id", false);
                def.zones = parse_zones(tbl);
                def.color = parse_color(tbl);
            } catch (const std::exception& e) {
                throw std::runtime_error("'" + def.type + "': " + e.what());
            }
            catalog.entity_index_[def.type] = catalog.entities_.size();
            catalog.entities_.push_back(std::move(def));
        });

        const toml::table* def_ground = data["default_ground"].as_table();
        if (!def_ground) {
            throw std::runtime_error("falta la seccion [default_ground]");
        }
        constexpr std::array<ZoneKind, 4> all_kinds = {ZoneKind::Farm, ZoneKind::Town, ZoneKind::Mine,
                                                       ZoneKind::Interior};
        for (ZoneKind kind : all_kinds) {
            const std::string key = zone_kind_to_string(kind);
            const std::string ctx = "[default_ground]." + key;
            uint16_t tile_id = 0;
            try {
                tile_id = static_cast<uint16_t>(read_required_int(*def_ground, key, 1, 65535));
            } catch (const std::exception& e) {
                throw std::runtime_error(ctx + ": " + e.what());
            }
            const TileDef* tile = catalog.find_tile(tile_id);
            if (!tile) {
                throw std::runtime_error(ctx + ": el tile id " + std::to_string(tile_id) + " no existe");
            }
            if (tile->layer != TileLayer::Ground) {
                throw std::runtime_error(ctx + ": el tile id " + std::to_string(tile_id) +
                                         " no es de capa 'ground'");
            }
            if (!tile->allowed_in(kind)) {
                throw std::runtime_error(ctx + ": el tile id " + std::to_string(tile_id) +
                                         " no esta permitido en zonas '" + key + "'");
            }
            catalog.default_ground_[static_cast<size_t>(kind)] = tile_id;
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("tiles.toml: " + std::string(e.what()));
    }

    return catalog;
}

const TileDef* TileCatalog::find_tile(uint16_t id) const {
    auto it = tile_index_.find(id);
    return (it != tile_index_.end()) ? &tiles_[it->second] : nullptr;
}

const EntityDef* TileCatalog::find_entity(const std::string& type) const {
    auto it = entity_index_.find(type);
    return (it != entity_index_.end()) ? &entities_[it->second] : nullptr;
}

bool TileCatalog::is_walkable(uint16_t id) const {
    if (id == EMPTY_TILE) return true;
    const TileDef* tile = find_tile(id);
    return tile ? tile->walkable : false;
}

uint16_t TileCatalog::default_ground_for(ZoneKind kind) const {
    return default_ground_[static_cast<size_t>(kind)];
}
