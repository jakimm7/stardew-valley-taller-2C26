//
// Created by lorenzopuchetta on 18/11/26.
//

#ifndef STARDEW_VALLEY_WARP_GENERATOR_H
#define STARDEW_VALLEY_WARP_GENERATOR_H

#include <string>

#include "../common_src/world_map.h"

// Genera los warps de todo el mundo a partir de las entidades portal
// Precondicion: el mundo ya paso MapValidator::validate_rules().
class WarpGenerator {
public:
    explicit WarpGenerator(WorldMap& world);
    void generate();

private:
    WorldMap& world;

    Zone& zone(const std::string& id);
    Zone& mine(int level);
    static const EntityPlacement& entity(const Zone& zone, const std::string& type);

    static int door_x(const EntityPlacement& e) { return e.x + e.w / 2; }
    static int door_y(const EntityPlacement& e) { return e.y + e.h - 1; }

    // Une el portal type_a de a con el portal type_b de b, en ambos sentidos.
    // Se llega a la celda de adelante del portal destino.
    void link_portals(Zone& a, const std::string& type_a, Zone& b, const std::string& type_b);
    // Edificio exterior <-> interior: el interior sale por (cols/2, rows-1).
    void link_building(Zone& outside, const std::string& building_type, Zone& interior);
};

#endif  // STARDEW_VALLEY_WARP_GENERATOR_H
