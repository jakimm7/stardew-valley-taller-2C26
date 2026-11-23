#ifndef __ENEMY_H__
#define __ENEMY_H__

#include <cstdint>
#include <functional>
#include <optional>
#include <random>

#include "../../../common_src/dtos.h"
#include "../../config/enemies_config.h"

#include "flame.h"
#include "item.h"

class Enemy {
private:
    uint16_t id;
    uint16_t group_id;
    uint8_t kind;  // MONSTER_*: que monstruo es
    uint8_t zone;
    float x, y;                 // posicion exacta
    uint16_t spawn_x, spawn_y;  // spawn
    float target_x, target_y;   // objetivo al que moverse
    int wait_ticks;             // cuanto le falta para moverse;
    uint8_t direction;
    uint16_t hp;
    uint16_t max_hp;
    uint16_t damage;
    bool moved;  // true si cambio desde el ultimo ENTITY_UPDATE
    int attack_cooldown;
    int revive_ticks_left;
    bool reviving;
    int stun_ticks;  // ticks que sigue aturdido por un espadazo: no se mueve

    bool stands_on_free_tile(const std::function<bool(int, int)>& can_stand) const;

protected:
    virtual void on_death();

public:
    Enemy(uint16_t id, uint8_t kind, uint8_t zone, uint16_t x, uint16_t y, const EnemyStats& stats);
    virtual ~Enemy() = default;

    EntityDTO to_entity_dto() const;
    bool move_towards(float tx, float ty, float step);
    void set_position(float x, float y);
    void wander(int ticks, std::mt19937& rng, const EnemyMovementConfig& cfg,
                const std::function<bool(int, int)>& can_stand);
    // Camina hacia el jugador (px, py) y frena a `stop_distance` de el.
    void chase(uint16_t px, uint16_t py, int ticks, float stop_distance,
               const EnemyMovementConfig& cfg, const std::function<bool(int, int)>& can_stand);
    uint16_t get_id() const;
    uint16_t get_group_id() const;
    uint8_t get_kind() const;
    void join_group(uint16_t group);
    uint8_t get_zone() const;
    uint16_t get_x() const;
    uint16_t get_y() const;
    bool has_moved() const;
    void clear_moved();
    bool is_near(uint16_t px, uint16_t py, uint16_t range) const;
    void take_damage(uint16_t damage);
    virtual bool can_be_knocked_back() const;
    // Lo empuja `distance` px alejandolo de (from_x, from_y), de a 1 px y frenando antes de una
    // baldosa ocupada, y lo deja aturdido `stun` ticks.
    void knock_back(float from_x, float from_y, float distance, int stun,
                    const std::function<bool(int, int)>& can_stand);
    // Descuenta el aturdimiento. Devuelve true si este tick todavia no se puede mover.
    bool tick_stun(int ticks);
    bool is_dead() const;
    virtual bool is_killable() const;
    virtual uint16_t melee_damage() const;
    virtual float speed_factor() const;
    void cool_down(int ticks);
    bool can_attack() const;
    void start_attack_cooldown(int ticks);
    virtual std::optional<Item> roll_drop(std::mt19937& rng) const;
    virtual bool can_revive() const;
    virtual std::optional<Flame> try_shoot(uint16_t target_x, uint16_t target_y,
                                           uint16_t& next_flame_id, std::mt19937& rng);
    void start_revival(int ticks);
    bool is_reviving() const;
    bool advance_revival(int ticks);
};

#endif
