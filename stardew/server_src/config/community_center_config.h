#ifndef COMMUNITY_CENTER_CONFIG_H
#define COMMUNITY_CENTER_CONFIG_H

#include <cstdint>

struct MetalSetConfig {
    uint8_t coal;
    uint8_t lapislazuli;
    uint8_t silver;
    uint8_t gold;
    uint16_t reward_gold;
};

struct CropSetConfig {
    uint8_t strawberry;
    uint8_t spring_onion;
    uint8_t potato;
    uint8_t pumpkin;
    uint8_t reward_seeds;
};

struct AnimalProductSetConfig {
    uint8_t milk;
    uint8_t eggs;
    uint8_t reward_cows;
    uint8_t reward_chickens;
};

struct CombatSetConfig {
    uint8_t skeletons;
    uint8_t vampires;
    uint8_t orcs;
    uint8_t skulls;
    uint8_t stats_bonus_percent;
};

struct MoneySetConfig {
    uint16_t gold;
    uint8_t market_discount_percent;
    uint8_t sell_multiplier;
};

struct CommunityCenterConfig {
    MetalSetConfig metals;
    CropSetConfig crops;
    AnimalProductSetConfig animal_products;
    CombatSetConfig combat;
    MoneySetConfig money;
};

#endif
