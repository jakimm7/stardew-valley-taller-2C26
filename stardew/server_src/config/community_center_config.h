#ifndef COMMUNITY_CENTER_CONFIG_H
#define COMMUNITY_CENTER_CONFIG_H

#include <cstdint>

struct MetalBundleConfig {
    uint8_t coal;
    uint8_t lapislazuli;
    uint8_t silver;
    uint8_t gold;
    uint16_t reward_gold;
};

struct CropBundleConfig {
    uint8_t strawberry;
    uint8_t spring_onion;
    uint8_t potato;
    uint8_t pumpkin;
    uint8_t reward_seeds;
};

struct AnimalProductBundleConfig {
    uint8_t milk;
    uint8_t eggs;
    uint8_t reward_cows;
    uint8_t reward_chickens;
};

struct CombatBundleConfig {
    uint8_t skeletons;
    uint8_t orcs;
    uint8_t stats_bonus_percent;
    int skull_room_ticks;
};

struct MoneyBundleConfig {
    uint16_t gold;
    uint8_t market_discount_percent;
    uint8_t sell_multiplier;
};

struct CommunityCenterConfig {
    MetalBundleConfig metals;
    CropBundleConfig crops;
    AnimalProductBundleConfig animal_products;
    CombatBundleConfig combat;
    MoneyBundleConfig money;
};

#endif
