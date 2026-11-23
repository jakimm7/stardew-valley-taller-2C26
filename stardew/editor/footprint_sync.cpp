//
// Created by lorenzopuchetta on 22/11/26.
//

#include "footprint_sync.h"

FootprintSync::FootprintSync(const TileCatalog& catalog): catalog(catalog) {}

std::vector<std::string> FootprintSync::apply(WorldMap& world) const {
    std::vector<std::string> warnings;
    for (size_t i = 0; i < world.zone_count(); ++i) {
        apply(world.get_zone(i), warnings);
    }
    return warnings;
}

void FootprintSync::apply(Zone& zone, std::vector<std::string>& warnings) const {
    const std::vector<EntityPlacement> entities = zone.get_entities();
    for (const EntityPlacement& old: entities) {
        const EntityDef* def = catalog.find_entity(old.type);
        if (!def || (old.w == def->foot_w && old.h == def->foot_h))
            continue;

        EntityPlacement resized = old;
        resized.w = def->foot_w;
        resized.h = def->foot_h;
        resized.x = old.x + (old.w - resized.w) / 2;
        resized.y = old.y + old.h - resized.h;

        zone.remove_entities_by_id(old.id);
        try {
            zone.place_entity(resized);
        } catch (const std::exception&) {
            zone.place_entity(old);
            warnings.push_back("zona '" + zone.get_id() + "': '" + old.type + "' en (" +
                               std::to_string(old.x) + ", " + std::to_string(old.y) +
                               ") no entra con su tamaño actual (" + std::to_string(def->foot_w) +
                               "x" + std::to_string(def->foot_h) + "): movelo o borralo");
        }
    }
}
