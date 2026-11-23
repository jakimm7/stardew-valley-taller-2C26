//
// Created by lorenzopuchetta on 17/11/26.
//

#include "map_validator.h"

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <string>
#include <vector>

MapValidator::MapValidator(const WorldMap& world): world(world) {}

std::vector<std::string> MapValidator::validate_rules() {
    errors.clear();
    check_required_zones();
    check_start_zone_kind();
    check_required_entities();
    check_mines();
    return errors;
}

std::vector<std::string> MapValidator::validate_with_catalog(const TileCatalog& catalog) {
    validate_rules();
    for (const Zone& zone: world.get_zones()) {
        check_catalog_ids(zone, catalog);
    }
    check_walkable_points();
    return errors;
}

int MapValidator::count_by_type(const Zone& zone, const std::string& type) {
    const auto& ents = zone.get_entities();
    return static_cast<int>(
            std::count_if(ents.begin(), ents.end(),
                          [&type](const EntityPlacement& e) { return e.type == type; }));
}

void MapValidator::check_exactly_one(const Zone& zone, const std::string& type,
                                     const std::string& what) {
    const int n = count_by_type(zone, type);
    if (n == 0) {
        errors.push_back("zona '" + zone.get_id() + "': falta " + what + " ('" + type + "')");
    } else if (n > 1) {
        errors.push_back("zona '" + zone.get_id() + "': hay " + std::to_string(n) + " " + what +
                         " ('" + type + "'), debe haber 1");
    }
}

void MapValidator::check_required_zones() {
    const std::string& start_id = world.get_start_zone();
    if (!world.find_zone(start_id)) {
        errors.push_back("Falta la zona '" + start_id + "'");
    }

    constexpr std::array<const char*, 4> required = {TOWN_ZONE_ID, HOME_ZONE_ID, MARKET_ZONE_ID,
                                                     COMMUNITY_CENTER_ZONE_ID};
    for (const char* id: required) {
        if (start_id != id && !world.find_zone(id)) {
            errors.push_back("Falta la zona '" + std::string(id) + "'");
        }
    }
}

void MapValidator::check_start_zone_kind() {
    const Zone* start = world.find_zone(world.get_start_zone());
    if (start && start->get_kind() != ZoneKind::Farm) {
        errors.push_back("La zona inicial '" + start->get_id() + "' debe ser de tipo 'farm'");
    }
}

// Si falta la zona no se revisa su contenido: ya hay un error por la zona (evita errores en
// cascada).
void MapValidator::check_required_entities() {
    for (const RequiredEntity& req: REQUIRED_ENTITIES) {
        if (const Zone* zone = world.find_zone(req.zone)) {
            check_exactly_one(*zone, req.type, req.what);
        }
    }
}

void MapValidator::check_mines() {
    std::set<int> seen_levels;
    for (const Zone& zone: world.get_zones()) {
        if (zone.get_kind() != ZoneKind::Mine)
            continue;

        const int level = zone.get_level();
        if (!seen_levels.insert(level).second) {
            errors.push_back("Hay más de una mina de nivel " + std::to_string(level));
        }

        check_exactly_one(zone, LADDER_UP, "la escalera de subida");
        if (level < MINE_LEVELS) {
            check_exactly_one(zone, LADDER_DOWN, "la escalera de bajada");
        }
    }

    for (int level = 1; level <= MINE_LEVELS; ++level) {
        if (!seen_levels.contains(level)) {
            errors.push_back("Falta la mina de nivel " + std::to_string(level));
        }
    }
}

void MapValidator::check_catalog_ids(const Zone& zone, const TileCatalog& catalog) {
    std::map<uint16_t, int> unknown_tiles;
    for (uint16_t id: zone.get_ground()) {
        if (!catalog.find_tile(id))
            ++unknown_tiles[id];
    }
    for (uint16_t id: zone.get_objects()) {
        if (id != EMPTY_TILE && !catalog.find_tile(id))
            ++unknown_tiles[id];
    }
    for (const auto& [id, count]: unknown_tiles) {
        errors.push_back("zona '" + zone.get_id() + "': tile " + std::to_string(id) +
                         " no existe en el catalogo (" + std::to_string(count) + " celdas)");
    }

    std::set<std::string> unknown_entities;
    for (const EntityPlacement& e: zone.get_entities()) {
        if (!catalog.find_entity(e.type))
            unknown_entities.insert(e.type);
    }
    for (const std::string& type: unknown_entities) {
        errors.push_back("zona '" + zone.get_id() + "': entidad '" + type +
                         "' no existe en el catalogo");
    }
}

// Necesita la colision ya calculada. Que el destino de cada warp exista ya lo garantiza
// WorldMapIO (check_structure); aca solo se mira que se pueda caminar donde se aparece.
void MapValidator::check_walkable_points() {
    for (const Zone& zone: world.get_zones()) {
        if (!zone.is_walkable(zone.get_spawn_x(), zone.get_spawn_y())) {
            errors.push_back("zona '" + zone.get_id() + "': el spawn (" +
                             std::to_string(zone.get_spawn_x()) + ", " +
                             std::to_string(zone.get_spawn_y()) + ") no es caminable");
        }

        for (const Warp& w: zone.get_warps()) {
            const Zone* target = world.find_zone(w.to_zone);
            if (target && !target->is_walkable(w.to_x, w.to_y)) {
                errors.push_back("zona '" + zone.get_id() + "': la llegada del warp hacia '" +
                                 w.to_zone + "' en (" + std::to_string(w.to_x) + ", " +
                                 std::to_string(w.to_y) + ") no es caminable");
            }
        }
    }
}
