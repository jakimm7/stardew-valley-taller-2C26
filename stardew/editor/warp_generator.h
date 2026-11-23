//
// Created by lorenzopuchetta on 18/11/26.
//

#ifndef STARDEW_VALLEY_WARP_GENERATOR_H
#define STARDEW_VALLEY_WARP_GENERATOR_H

#include <string>
#include <utility>

#include "../common_src/tile_catalog.h"
#include "../common_src/world_map.h"

// Genera los warps de todo el mundo a partir de las entidades portal
// Precondicion: el mundo ya paso MapValidator::validate_rules() y tiene la colision calculada
// (se usa para elegir una celda de llegada caminable).
class WarpGenerator {
public:
    explicit WarpGenerator(WorldMap& world, const TileCatalog& catalog);
    void generate();

private:
    WorldMap& world;
    const TileCatalog& catalog;

    Zone& zone(const std::string& id);
    Zone& mine(int level);
    static const EntityPlacement& entity(const Zone& zone, const std::string& type);

    int door_x(const EntityPlacement& e) const;
    int door_w(const EntityPlacement& e) const;
    static int door_y(const EntityPlacement& e) { return e.y + e.h - 1; }

    // Celda donde aparece el jugador al llegar a la entidad e: la primera caminable entre
    // abajo, arriba, izquierda y derecha. Si ninguna lo es, abajo (y el validador lo reporta).
    std::pair<int, int> arrival(const Zone& zone, const EntityPlacement& e) const;


    // Warp de un solo sentido: pisar el portal de type_from de from lleva al lado de type_to en to
    void link_one_way(Zone& from, const std::string& type_from, Zone& to, const std::string& type_to);
    // Une el portal type_a de a con el portal type_b de b, en ambos sentidos.
    void link_portals(Zone& a, const std::string& type_a, Zone& b, const std::string& type_b);
    // Edificio exterior <-> interior: el interior sale por (cols/2, rows-1).
    void link_building(Zone& outside, const std::string& building_type, Zone& interior);
};

#endif  // STARDEW_VALLEY_WARP_GENERATOR_H
