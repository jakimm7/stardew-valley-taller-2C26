//
// Created by lorenzopuchetta on 6/11/26.
//

#ifndef STARDEW_VALLEY_MAP_TYPES_H
#define STARDEW_VALLEY_MAP_TYPES_H

#include <cstdint>
#include <string>
constexpr uint16_t EMPTY_TILE = 0;
constexpr int MAP_FORMAT_VERSION = 1;
constexpr int MINE_LEVELS = 10;
constexpr int MAX_ZONES = 255;
constexpr int MAX_DARKNESS = 100;

enum class ZoneKind {
    Farm,
    Town,
    Mine,
    Interior
};

std::string zone_kind_to_string(ZoneKind kind);

ZoneKind zone_kind_from_string(const std::string& str);

struct EntityPlacement {
    std::string type;
    std::string id;
    int x = 0;
    int y = 0;
    int w = 1;
    int h = 1;
};

bool covers(const EntityPlacement& e, int x, int y);

struct Warp {
    int x = 0;
    int y = 0;
    std::string to_zone;
    int to_x = 0;
    int to_y = 0;
};


#endif //STARDEW_VALLEY_MAP_TYPES_H
