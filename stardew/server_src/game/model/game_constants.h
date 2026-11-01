#ifndef __GAME_CONSTANTS_H__
#define __GAME_CONSTANTS_H__

namespace GameConstants {
// Mineral spawn frequencies
inline constexpr const char* FREQ_COAL = "high";
inline constexpr const char* FREQ_LAPISLAZULI = "medium";
inline constexpr const char* FREQ_SILVER = "low";
inline constexpr const char* FREQ_GOLD = "very low";

// Time required to mine a mineral
inline constexpr const char* TIME_COAL = "short";
inline constexpr const char* TIME_LAPISLAZULI = "medium";
inline constexpr const char* TIME_SILVER = "long";
inline constexpr const char* TIME_GOLD = "very long";

// Minerals prices
inline constexpr int PRICE_COAL = 10;
inline constexpr int PRICE_LAPISLAZULI = 40;
inline constexpr int PRICE_SILVER = 50;
inline constexpr int PRICE_GOLD = 80;

// Combat types
inline constexpr const char* MELEE = "melee";
inline constexpr const char* RANGED = "ranged";
inline constexpr const char* FLAMETHOWER = "flamethower";

// Enemy difficulties
inline constexpr const char* DIFFICULTY_EASY = "easy";
inline constexpr const char* DIFFICULTY_MEDIUM = "medium";
inline constexpr const char* DIFFICULTY_HARD = "hard";
inline constexpr const char* DIFFICULTY_UNKILLABLE = "unkillable";

// Flame types
inline constexpr const char* BLUE_FLAME = "blue flame";
inline constexpr const char* GREEN_FLAME = "green falme";

// Enemy spawn group quantities
inline constexpr int GROUP_OF_2 = 2;
inline constexpr int GROUP_OF_3 = 3;
inline constexpr int GROUP_OF_4 = 4;
inline constexpr int GROUP_OF_5 = 5;
inline constexpr int GROUP_OF_6 = 6;

// Crop states
inline constexpr const char* STATE_BASE = "base";
inline constexpr const char* STATE_GOOD = "good";
inline constexpr const char* STATE_EXCELLENT = "excellent";
inline constexpr const char* STATE_INCREDIBLE = "incredible";
inline constexpr const char* STATE_PERFECT = "perfect";

// Crop price multipliers
inline constexpr float MULTIPLIER_BASE = 1.0f;
inline constexpr float MULTIPLIER_GOOD = 1.25f;
inline constexpr float MULTIPLIER_EXCELLENT = 2.0f;
inline constexpr float MULTIPLIER_INCREDIBLE = 4.0f;
inline constexpr float MULTIPLIER_PERFECT = 8.0f;

// Inventory
inline constexpr int PLAYER_INVENTORY_SLOTS = 9;
inline constexpr int CHEST_INVENTORY_SLOTS = 30;
inline constexpr int MAX_STACK = 50;

};  // namespace GameConstants

#endif
