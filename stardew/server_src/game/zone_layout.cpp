#include "zone_layout.h"

#include <algorithm>
#include <stdexcept>

uint8_t ZoneLayout::require_zone(const WorldMap& map, const std::string& zone_id) {
    const int index = map.zone_index(zone_id);
    if (index == -1)
        throw std::runtime_error("el mapa no tiene la zona '" + zone_id + "'");
    return static_cast<uint8_t>(index);
}

ZoneLayout::ZoneLayout(const WorldMap& map):
        zone_count(static_cast<uint8_t>(map.zone_count())),
        farm(require_zone(map, map.get_start_zone())),
        home(require_zone(map, HOME_ZONE_ID)),
        market(require_zone(map, MARKET_ZONE_ID)),
        community_center(require_zone(map, COMMUNITY_CENTER_ZONE_ID)) {
    const std::vector<Zone>& zones = map.get_zones();
    for (size_t i = 0; i < zones.size(); i++) {
        if (zones[i].get_level() > 0)
            mine_levels.push_back(static_cast<uint8_t>(i));
    }
    if (mine_levels.empty())
        throw std::runtime_error("el mapa no tiene ninguna zona de mina");
    std::sort(mine_levels.begin(), mine_levels.end(), [&zones](uint8_t a, uint8_t b) {
        return zones[a].get_level() < zones[b].get_level();
    });
}
