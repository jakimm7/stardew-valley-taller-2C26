//
// Created by lorenzopuchetta on 6/11/26.
//

#ifndef STARDEW_VALLEY_MAP_TYPES_H
#define STARDEW_VALLEY_MAP_TYPES_H

#include <array>
#include <cstdint>
#include <string>

// Constantes del formato
constexpr uint16_t EMPTY_TILE = 0;
constexpr int MAX_TILE_ID = 65535;
constexpr int MAP_FORMAT_VERSION = 1;
constexpr int MINE_LEVELS = 10;
constexpr int MAX_ZONES = 255;
constexpr int MAX_DARKNESS = 100;

// Zonas obligatorias
constexpr char FARM_ZONE_ID[] = "farm";
constexpr char TOWN_ZONE_ID[] = "town";
constexpr char HOME_ZONE_ID[] = "home";
constexpr char MARKET_ZONE_ID[] = "market";
constexpr char COMMUNITY_CENTER_ZONE_ID[] = "community_center";

// Tipos de entidad con significado para el juego
constexpr char CABIN[] = "cabin";
// En la casa son las camas donde duermen los jugadores (las dibuja el servidor, no el mapa)
constexpr char BED_ENTITY[] = "bed";
constexpr char MARKET_BUILDING[] = "market";
constexpr char COMMUNITY_CENTER_BUILDING[] = "community_center";
constexpr char TO_TOWN[] = "to_town";
constexpr char TO_FARM[] = "to_farm";
constexpr char MINE_ENTRANCE[] = "mine_entrance";
constexpr char LADDER_UP[] = "ladder_up";
constexpr char LADDER_DOWN[] = "ladder_down";

// Entidad que tiene que aparecer exactamente una vez en una zona.
struct RequiredEntity {
    const char* zone;
    const char* type;
    const char* what;
};

// Lo que hace valido a un mundo (ademas de las zonas y las escaleras de las minas).
constexpr std::array<RequiredEntity, 10> REQUIRED_ENTITIES = {{
        {FARM_ZONE_ID, CABIN, "la cabaña"},
        {FARM_ZONE_ID, TO_TOWN, "la salida al pueblo"},
        {TOWN_ZONE_ID, MARKET_BUILDING, "el mercado"},
        {TOWN_ZONE_ID, COMMUNITY_CENTER_BUILDING, "el centro comunitario"},
        {TOWN_ZONE_ID, TO_FARM, "la salida a la granja"},
        {TOWN_ZONE_ID, MINE_ENTRANCE, "la entrada a la mina"},
        {MARKET_ZONE_ID, "npc_marnie", "un NPC"},
        {MARKET_ZONE_ID, "npc_clint", "un NPC"},
        {MARKET_ZONE_ID, "npc_pierre", "un NPC"},
        {MARKET_ZONE_ID, "npc_robin", "un NPC"},
}};

enum class ZoneKind { Farm, Town, Mine, Interior };

class ZoneKindNames {
public:
    static std::string to_string(ZoneKind kind);
    static ZoneKind from_string(const std::string& str);
};

struct EntityPlacement {
    std::string type;
    std::string id;
    int x = 0;
    int y = 0;
    int w = 1;
    int h = 1;
    bool covers(int cx, int cy) const { return cx >= x && cx < x + w && cy >= y && cy < y + h; }
};

struct Warp {
    int x = 0;
    int y = 0;
    std::string to_zone;
    int to_x = 0;
    int to_y = 0;
};

#endif  // STARDEW_VALLEY_MAP_TYPES_H
