//
// Created by lorenzopuchetta on 6/11/26.
//

#include "zone.h"

#include <algorithm>
#include <stdexcept>

Zone::Zone(std::string zone_id, ZoneKind zone_kind, int zone_cols, int zone_rows, uint16_t ground_fill)
: id(std::move(zone_id)), kind(zone_kind), level(zone_kind == ZoneKind::Mine ? 1 : 0), cols(zone_cols),
rows(zone_rows) {
    if (id.empty()) {
        throw std::invalid_argument("El id de la zona no puede ser vacío");
    }
    if (cols <= 0 || rows <= 0) {
        throw std::invalid_argument("Las dimensiones de la zona deben ser mayores a 0");
    }
    const size_t total = static_cast<size_t>(cols) * static_cast<size_t>(rows);
    ground.assign(total, ground_fill);
    objects.assign(total, EMPTY_TILE);
    collision.assign(total, 0);
}

void Zone::set_level(int new_level) {
    if (kind == ZoneKind::Mine) {
        if (new_level < 1 || new_level > MINE_LEVELS) {
            throw std::invalid_argument("El nivel de mina debe estar entre 1 y MINE_LEVELS");
        }
    } else if (new_level != 0) {
        throw std::invalid_argument("Las zonas que no son minas debe tener level = 0");
    }
    level = new_level;
}

void Zone::set_darkness(int new_darkness) {
    if (new_darkness < 0 || new_darkness > MAX_DARKNESS) {
        throw std::invalid_argument("La oscuridad debe estar entre 0 y 100");
    }
    darkness = new_darkness;
}

void Zone::resize(int new_cols, int new_rows, uint16_t ground_fill) {
    if (new_cols <= 0 || new_rows <= 0) {
        throw std::invalid_argument("Las dimensiones de la zona deben ser mayores a 0");
    }

    const size_t new_total = static_cast<size_t>(new_cols) * static_cast<size_t>(new_rows);
    std::vector<uint16_t> new_ground(new_total, ground_fill);
    std::vector<uint16_t> new_objects(new_total, EMPTY_TILE);
    std::vector<uint8_t> new_collision(new_total, 0);

    const int copy_cols = std::min(cols, new_cols);
    const int copy_rows = std::min(rows, new_rows);

    for (int y = 0; y < copy_rows; y++) {
        for (int x = 0; x < copy_cols; x++) {
            const size_t old_idx = index(x, y);
            const size_t new_idx = static_cast<size_t>(y * new_cols + x);
            new_ground[new_idx] = ground[old_idx];
            new_objects[new_idx] = objects[old_idx];
            new_collision[new_idx] = collision[old_idx];
        }
    }

    cols = new_cols;
    rows = new_rows;
    ground = std::move(new_ground);
    objects = std::move(new_objects);
    collision = std::move(new_collision);

    std::erase_if(entities, [new_cols, new_rows](const EntityPlacement& e) {
        return e.x < 0 || e.y < 0 || e.x + e.w > new_cols || e.y + e.h > new_rows;
    });

    std::erase_if(warps, [new_cols, new_rows](const Warp& w) {
        return w.x < 0 || w.x >= new_cols || w.y < 0 || w.y >= new_rows;
    });

    spawn_x = std::clamp(spawn_x, 0, cols - 1);
    spawn_y = std::clamp(spawn_y, 0, rows - 1);
}

void Zone::set_ground(int x, int y, uint16_t tile_id) {
    if (!in_bounds(x, y)) {
        throw std::out_of_range("Coordenadas fuera de rango en set_ground");
    }
    ground[index(x,y)] = tile_id;
}

void Zone::set_object(int x, int y, uint16_t tile_id) {
    if (!in_bounds(x, y)) {
        throw std::out_of_range("Coordenadas de rango en set_object");
    }
    objects[index(x,y)] = tile_id;
}

void Zone::clear_cell(int x, int y) {
    if (!in_bounds(x, y)) {
        throw std::out_of_range("Coordenadas de rango en set_cell");
    }
    objects[index(x, y)] = EMPTY_TILE;

    std::erase_if(entities, [x, y](const EntityPlacement& e) {
        return covers(e, x, y);
    });

    std::erase_if(warps, [x, y](const Warp& w) {
        return w.x == x && w.y == y;
    });
}

void Zone::set_cells(std::vector<uint16_t> new_ground,
                     std::vector<uint16_t> new_objects,
                     std::vector<uint8_t> new_collision) {
    const size_t expected = static_cast<size_t>(cols) * static_cast<size_t>(rows);
    if (new_ground.size() != expected ||
        new_objects.size() != expected ||
        new_collision.size() != expected) {
        throw std::invalid_argument("El tamaño de los vectores de celdas no coincide con cols * rows");
        }
    ground = std::move(new_ground);
    objects = std::move(new_objects);
    collision = std::move(new_collision);
}

void Zone::set_collision(std::vector<uint8_t> new_collision) {
    const size_t expected = static_cast<size_t>(cols) * static_cast<size_t>(rows);
    if (new_collision.size() != expected) {
        throw std::invalid_argument("El tamaño de collision no coincide con cols * rows");
    }
    collision = std::move(new_collision);
}

void Zone::set_spawn(int x, int y) {
    if (!in_bounds(x, y)) {
        throw std::invalid_argument("El punto de spawn esta fuera de los limites de la zona");
    }
    spawn_x = x;
    spawn_y = y;
}

void Zone::place_entity(const EntityPlacement &entity) {
    if (entity.type.empty()) {
        throw std::invalid_argument("La entidad debe tener un type valido");
    }
    if (entity.w <= 0 || entity.h <= 0) {
        throw std::invalid_argument("Las dimensiones de la entidad deben ser mayores a 0");
    }
    if (!in_bounds(entity.x, entity.y) || !in_bounds(entity.x + entity.w - 1, entity.y + entity.h - 1)) {
        throw std::out_of_range("La huella de la entidad se sale de los limites de la zona");
    }

    for (const auto& existing : entities) {
        const bool overlaps_x = entity.x < existing.x + existing.w && existing.x < entity.x + entity.w;
        const bool overlaps_y = entity.y < existing.y + existing.h && existing.y < entity.y + entity.h;
        if (overlaps_x && overlaps_y) {
            throw std::runtime_error("La entidad se superpone con otra existente");
        }
    }

    entities.push_back(entity);
}

void Zone::remove_entities_by_id(const std::string &entity_id) {
    std::erase_if(entities, [&entity_id](const EntityPlacement& e) {
        return e.id == entity_id;
    });
}

void Zone::add_warp(const Warp& warp) {
    if (!in_bounds(warp.x, warp.y)) {
        throw std::out_of_range("El origen del warp esta fuera de los limites de la zona");
    }
    if (warp.to_zone.empty()) {
        throw std::invalid_argument("El warp debe especificar una zona de destino (to_zone)");
    }

    std::erase_if(warps, [&warp](const Warp& existing) {
        return existing.x == warp.x && existing.y == warp.y;
    });
    warps.push_back(warp);
}
