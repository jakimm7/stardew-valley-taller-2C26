#ifndef ENEMIES_CONFIG_H
#define ENEMIES_CONFIG_H

#include <cstdint>

struct EnemyStats {
    uint16_t hp;
    uint16_t damage;
};

// Movimiento de los enemigos ([enemies] en server.toml). Velocidades en px por tick.
struct EnemyMovementConfig {
    float wander_speed;         // velocidad deambulando
    float wander_radius;        // cuanto se aleja de su spawn al deambular
    int wander_min_wait_ticks;  // pausa minima entre paseos
    int wander_max_wait_ticks;  // pausa maxima entre paseos
    float chase_radius;         // a cuantos px detecta a un jugador
    float chase_speed;          // velocidad persiguiendo
    float chase_stop_ratio;     // frena a attack_range * ratio del jugador (0 a 1)
};

struct SpawnCount {
    uint16_t base;
    uint16_t per_level;
};

struct SkullConfig {
    double spawn_chance;
    uint16_t shoot_range;
    int cooldown_ticks;
    uint16_t flame_damage;
    float flame_speed;
    float flame_max_distance;
    uint16_t flame_hit_range;
    double green_flame_chance;
};

struct EnemySpawnConfig {
    SpawnCount skeleton;
    SpawnCount orc_packs;
    SpawnCount vampires;
    uint16_t safe_radius;
};

struct EnemiesConfig {
    uint16_t attack_range;
    uint16_t attack_cooldown_ticks;
    EnemyMovementConfig movement;
    double gold_drop_chance;
    uint16_t min_gold_drop;
    uint16_t max_gold_drop;
    EnemyStats skeleton;
    EnemyStats orc;
    double orc_silver_drop_chance;
    uint16_t orc_pack_min;
    uint16_t orc_pack_max;
    uint16_t orc_pack_radius;
    EnemyStats vampire_female;
    EnemyStats vampire_male;
    float vampire_female_speed_factor;
    float vampire_frenzy_multiplier;
    int vampire_revive_ticks;
    uint16_t vampire_revive_range;
    float knockback_px;        // cuanto retrocede un enemigo al recibir un espadazo
    int knockback_stun_ticks;  // cuanto se queda quieto despues del golpe
    SkullConfig skull;
    EnemySpawnConfig spawn;
};

#endif
