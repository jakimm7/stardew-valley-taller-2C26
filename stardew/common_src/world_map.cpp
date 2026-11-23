//
// Created by lorenzopuchetta on 6/11/26.
//

#include "world_map.h"

#include <stdexcept>

void WorldMap::set_name(std::string new_name) {
    if (new_name.empty()) {
        throw std::invalid_argument("El nombre del mundo no puede ser vacio");
    }
    name = std::move(new_name);
}

void WorldMap::set_start_zone(std::string new_start_zone) {
    if (new_start_zone.empty()) {
        throw std::invalid_argument("start_zone no puede ser vacio");
    }
    start_zone = std::move(new_start_zone);
}

void WorldMap::add_zone(Zone zone) {
    if (zones.size() >= static_cast<size_t>(MAX_ZONES)) {
        throw std::runtime_error("Se alcanzo el maximo permitido de zonas");
    }
    if (zone_index(zone.get_id()) != -1) {
        throw std::runtime_error("ID de zona duplicado: " + zone.get_id());
    }
    zones.push_back(std::move(zone));
}

void WorldMap::remove_zone(const std::string& zone_id) {
    if (zone_id == start_zone) {
        throw std::invalid_argument("No se puede eliminar la zona inicial (start_zone): " +
                                    zone_id);
    }
    const int idx = zone_index(zone_id);
    if (idx == -1) {
        throw std::invalid_argument("No existe la zona: " + zone_id);
    }
    zones.erase(zones.begin() + idx);
}

int WorldMap::zone_index(const std::string& zone_id) const {
    for (size_t i = 0; i < zones.size(); i++) {
        if (zones[i].get_id() == zone_id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

const Zone* WorldMap::find_zone(const std::string& zone_id) const {
    const int idx = zone_index(zone_id);
    return (idx != -1) ? &zones[static_cast<size_t>(idx)] : nullptr;
}

Zone* WorldMap::find_zone(const std::string& zone_id) {
    const int idx = zone_index(zone_id);
    return (idx != -1) ? &zones[static_cast<size_t>(idx)] : nullptr;
}
