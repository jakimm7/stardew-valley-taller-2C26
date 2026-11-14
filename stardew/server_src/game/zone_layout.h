#ifndef ZONE_LAYOUT_H
#define ZONE_LAYOUT_H

#include <cstdint>
#include <string>
#include <vector>

#include "../../common_src/world_map.h"

constexpr char HOME_ZONE_ID[] = "home";
constexpr char MARKET_ZONE_ID[] = "market";
constexpr char COMMUNITY_CENTER_ZONE_ID[] = "community_center";

class ZoneLayout {
private:
    uint8_t zone_count;
    uint8_t farm;
    uint8_t home;
    uint8_t market;
    uint8_t community_center;
    std::vector<uint8_t> mine_levels;

    static uint8_t require_zone(const WorldMap& map, const std::string& zone_id);

public:
    explicit ZoneLayout(const WorldMap& map);

    uint8_t count() const { return zone_count; }
    uint8_t get_farm() const { return farm; }
    uint8_t get_home() const { return home; }
    uint8_t get_market() const { return market; }
    uint8_t get_community_center() const { return community_center; }
    const std::vector<uint8_t>& get_mine_levels() const { return mine_levels; }
};

#endif
