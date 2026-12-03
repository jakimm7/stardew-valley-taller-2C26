#include "skull.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

constexpr uint16_t SKULL_HP = 1;
constexpr uint16_t GREEN_FLAME_DAMAGE_MULTIPLIER = 2;
constexpr float GREEN_FLAME_SPEED_DIVISOR = 2.0f;

Skull::Skull(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const SkullConfig& config):
        Enemy(id, MONSTER_SKULL, zone, x, y, EnemyStats{.hp = SKULL_HP, .damage = 0}),
        config(config) {}

bool Skull::is_killable() const { return false; }

uint16_t Skull::melee_damage() const { return 0; }

std::optional<Flame> Skull::try_shoot(uint16_t target_x, uint16_t target_y, uint16_t& next_flame_id,
                                      std::mt19937& rng) {
    if (!can_attack())
        return std::nullopt;
    start_attack_cooldown(config.cooldown_ticks);

    std::bernoulli_distribution green(config.green_flame_chance);
    const bool is_green = green(rng);
    const uint8_t kind = is_green ? FLAME_GREEN : FLAME_BLUE;
    const uint16_t damage =
            is_green ? config.flame_damage * GREEN_FLAME_DAMAGE_MULTIPLIER : config.flame_damage;
    const float speed =
            is_green ? config.flame_speed / GREEN_FLAME_SPEED_DIVISOR : config.flame_speed;
    return Flame(next_flame_id++, kind, get_zone(), get_x(), get_y(), target_x, target_y, speed,
                 damage, config.flame_max_distance);
}

bool Skull::can_be_knocked_back() const { return false; }
