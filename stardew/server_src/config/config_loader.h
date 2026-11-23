#ifndef CONFIG_LOADER_H
#define CONFIG_LOADER_H

#include <string>

#include <toml++/toml.hpp>

#include "game_config.h"

class ConfigLoader {
private:
    toml::table data;

    ServerConfig load_server() const;
    PlayerConfig load_player() const;
    DayConfig load_day() const;
    HouseConfig load_house() const;
    NpcsConfig load_npcs() const;
    PricesConfig load_prices() const;
    ShopConfig load_shop() const;
    EnemiesConfig load_enemies() const;
    CropsConfig load_crops() const;
    CropQualityConfig load_crop_quality() const;
    ChestsConfig load_chests() const;
    StorageChestsConfig load_storage_chests() const;
    AnimalsConfig load_animals() const;
    GiftsConfig load_gifts() const;
    MineralsConfig load_minerals() const;
    CommunityCenterConfig load_community_center() const;
    TrapsConfig load_traps() const;

public:
    explicit ConfigLoader(const std::string& path);
    GameConfig load() const;
};

#endif
