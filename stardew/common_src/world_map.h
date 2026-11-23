#ifndef STARDEW_VALLEY_WORLD_MAP_H
#define STARDEW_VALLEY_WORLD_MAP_H
#include <string>
#include <vector>

#include "zone.h"

class WorldMap {
public:
    const std::string& get_name() const { return name; }
    void set_name(std::string new_name);

    const std::string& get_description() const { return description; }
    void set_description(std::string new_description) { description = std::move(new_description); }

    const std::string& get_author() const { return author; }
    void set_author(std::string new_author) { author = std::move(new_author); }

    const std::string& get_start_zone() const { return start_zone; }
    void set_start_zone(std::string new_start_zone);

    void add_zone(Zone zone);

    void remove_zone(const std::string& zone_id);

    size_t zone_count() const { return zones.size(); }
    const std::vector<Zone>& get_zones() const { return zones; }
    Zone& get_zone(size_t i) { return zones.at(i); }
    const Zone& get_zone(size_t i) const { return zones.at(i); }

    int zone_index(const std::string& zone_id) const;
    const Zone* find_zone(const std::string& zone_id) const;
    Zone* find_zone(const std::string& zone_id);

private:
    std::string name;
    std::string description;
    std::string author;
    std::string start_zone = FARM_ZONE_ID;
    std::vector<Zone> zones;
};
#endif
