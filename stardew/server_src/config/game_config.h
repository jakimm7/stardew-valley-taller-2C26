#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

#include "animals_config.h"
#include "chests_config.h"
#include "community_center_config.h"
#include "crops_config.h"
#include "day_config.h"
#include "enemies_config.h"
#include "gifts_config.h"
#include "minerals_config.h"
#include "house_config.h"
#include "npcs_config.h"
#include "player_config.h"
#include "prices_config.h"
#include "server_config.h"
#include "shop_config.h"
#include "traps_config.h"

struct GameConfig {
    ServerConfig server;
    PlayerConfig player;
    DayConfig day;
    HouseConfig house;
    NpcsConfig npcs;
    PricesConfig prices;
    ShopConfig shop;
    EnemiesConfig enemies;
    CropsConfig crops;
    CropQualityConfig crop_quality;
    ChestsConfig chests;
    StorageChestsConfig storage_chests;
    AnimalsConfig animals;
    GiftsConfig gifts;
    MineralsConfig minerals;
    CommunityCenterConfig community_center;
    TrapsConfig traps;
};

#endif
