//
// Created by lorenzopuchetta on 17/11/26.
//

#ifndef STARDEW_VALLEY_MAP_VALIDATOR_H
#define STARDEW_VALLEY_MAP_VALIDATOR_H

#include <string>
#include <vector>

#include "tile_catalog.h"
#include "world_map.h"

class MapValidator {
public:
    explicit MapValidator(const WorldMap& world);

    // Reglas del juego. La usa el servidor (no necesita el catalogo).
    std::vector<std::string> validate_rules();

    // Reglas del juego + ids del catalogo + spawn y llegadas de warps caminables.
    // La usa el editor, despues de generar los warps y la colision.
    std::vector<std::string> validate_with_catalog(const TileCatalog& catalog);

private:
    const WorldMap& world;
    std::vector<std::string> errors;

    static int count_by_type(const Zone& zone, const std::string& type);
    // Agrega un error si en la zona no hay exactamente una entidad de ese tipo.
    void check_exactly_one(const Zone& zone, const std::string& type, const std::string& what);

    void check_required_zones();
    void check_start_zone_kind();
    void check_required_entities();
    void check_mines();
    void check_catalog_ids(const Zone& zone, const TileCatalog& catalog);
    void check_walkable_points();
};

#endif  // STARDEW_VALLEY_MAP_VALIDATOR_H
