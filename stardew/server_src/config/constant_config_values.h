#ifndef DEFAULT_CONFIG_VALUES_H
#define DEFAULT_CONFIG_VALUES_H

#include <cstdint>

#include "enemies_config.h"

constexpr const char* SECTION_SERVER = "server";
constexpr const char* SECTION_PLAYER = "player";
constexpr const char* SECTION_DAY = "day";
constexpr const char* SECTION_PRICES = "prices";
constexpr const char* SECTION_ENEMIES = "enemies";

constexpr const char* KEY_TICKS_PER_SECOND = "ticks_per_second";
constexpr const char* KEY_MAX_PLAYERS = "max_players";
constexpr const char* KEY_MAPS = "maps";

constexpr const char* KEY_INITIAL_HP = "initial_hp";
constexpr const char* KEY_INITIAL_ENERGY = "initial_energy";
constexpr const char* KEY_MIN_INITIAL_GOLD = "min_initial_gold";
constexpr const char* KEY_MAX_INITIAL_GOLD = "max_initial_gold";
constexpr const char* KEY_SPAWN_X = "spawn_x";
constexpr const char* KEY_SPAWN_Y = "spawn_y";
constexpr const char* KEY_ZONE_SPAWN_X = "zone_spawn_x";
constexpr const char* KEY_ZONE_SPAWN_Y = "zone_spawn_y";
constexpr const char* KEY_PLAYER_STEP = "player_step";
constexpr const char* KEY_SWORD_DAMAGE = "sword_damage";

constexpr const char* KEY_DAY_SPEED = "speed";
constexpr const char* KEY_SLOW_MINUTES = "slow_minutes";
constexpr const char* KEY_MEDIUM_MINUTES = "medium_minutes";
constexpr const char* KEY_FAST_MINUTES = "fast_minutes";
constexpr const char* DAY_SPEED_SLOW = "lento";
constexpr const char* DAY_SPEED_MEDIUM = "medio";
constexpr const char* DAY_SPEED_FAST = "rapido";

constexpr const char* KEY_PRICE_COAL = "coal";
constexpr const char* KEY_PRICE_LAPISLAZULI = "lapislazuli";
constexpr const char* KEY_PRICE_SILVER = "silver";
constexpr const char* KEY_PRICE_GOLD = "gold";
constexpr const char* KEY_PRICE_STRAWBERRY = "strawberry";
constexpr const char* KEY_PRICE_SPRING_ONION = "spring_onion";
constexpr const char* KEY_PRICE_POTATO = "potato";
constexpr const char* KEY_PRICE_PUMPKIN = "pumpkin";
constexpr const char* KEY_PRICE_MILK = "milk";
constexpr const char* KEY_PRICE_EGG = "egg";
constexpr const char* KEY_PRICE_COW = "cow";
constexpr const char* KEY_PRICE_CHICKEN = "chicken";

constexpr const char* KEY_SKELETON = "skeleton";
constexpr const char* KEY_ORC = "orc";
constexpr const char* KEY_VAMPIRE_FEMALE = "vampire_female";
constexpr const char* KEY_VAMPIRE_MALE = "vampire_male";
constexpr const char* KEY_SKULL = "skull";
constexpr const char* KEY_ENEMY_HP = "hp";
constexpr const char* KEY_ENEMY_DAMAGE = "damage";
constexpr const char* KEY_SKULL_FLAME_DAMAGE = "flame_damage";

constexpr int DEFAULT_TPS = 30;
constexpr uint8_t DEFAULT_MAX_PLAYERS = 4;

constexpr uint16_t DEFAULT_INITIAL_HP = 100;
constexpr uint16_t DEFAULT_INITIAL_ENERGY = 100;
constexpr uint16_t DEFAULT_MIN_GOLD = 0;
constexpr uint16_t DEFAULT_MAX_GOLD = 100;
constexpr uint16_t DEFAULT_SPAWN_X = 10;
constexpr uint16_t DEFAULT_SPAWN_Y = 10;
constexpr uint16_t DEFAULT_ZONE_SPAWN_X = 5;
constexpr uint16_t DEFAULT_ZONE_SPAWN_Y = 5;
constexpr uint16_t DEFAULT_PLAYER_STEP = 1;
constexpr uint16_t DEFAULT_SWORD_DAMAGE = 10;

constexpr const char* DEFAULT_DAY_SPEED = DAY_SPEED_MEDIUM;
constexpr uint16_t DEFAULT_SLOW_MINUTES = 20;
constexpr uint16_t DEFAULT_MEDIUM_MINUTES = 14;
constexpr uint16_t DEFAULT_FAST_MINUTES = 8;

constexpr uint16_t DEFAULT_PRICE_COAL = 10;
constexpr uint16_t DEFAULT_PRICE_LAPISLAZULI = 40;
constexpr uint16_t DEFAULT_PRICE_SILVER = 50;
constexpr uint16_t DEFAULT_PRICE_GOLD = 80;
constexpr uint16_t DEFAULT_PRICE_STRAWBERRY = 25;
constexpr uint16_t DEFAULT_PRICE_SPRING_ONION = 12;
constexpr uint16_t DEFAULT_PRICE_POTATO = 18;
constexpr uint16_t DEFAULT_PRICE_PUMPKIN = 50;
constexpr uint16_t DEFAULT_PRICE_MILK = 30;
constexpr uint16_t DEFAULT_PRICE_EGG = 3;
constexpr uint16_t DEFAULT_PRICE_COW = 80;
constexpr uint16_t DEFAULT_PRICE_CHICKEN = 20;

constexpr EnemyStats DEFAULT_SKELETON = {30, 5};
constexpr EnemyStats DEFAULT_ORC = {60, 10};
constexpr EnemyStats DEFAULT_VAMPIRE_FEMALE = {80, 12};
constexpr EnemyStats DEFAULT_VAMPIRE_MALE = {100, 20};
constexpr uint16_t DEFAULT_SKULL_FLAME_DAMAGE = 15;

#endif
