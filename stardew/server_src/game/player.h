#ifndef PLAYER_H
#define PLAYER_H

#include <cstdint>
#include <string>

#include "../../common_src/dtos.h"

class Player {
private:
    uint16_t id;
    std::string name;
    uint8_t current_zone;
    uint16_t pos_x;
    uint16_t pos_y;
    uint8_t direction;
    uint16_t hp;
    uint16_t energy;
    uint16_t gold;
    std::vector<SkinLayerDTO> skin;
    uint16_t max_hp;
    uint16_t max_energy;

public:
    Player(uint16_t id, const std::string& name, uint8_t initial_zone, uint16_t x, uint16_t y,
           uint16_t hp, uint16_t energy, uint16_t gold, std::vector<SkinLayerDTO> skin);

    void move(uint8_t new_direction, uint16_t step);
    void change_zone(uint8_t new_zone, uint16_t spawn_x, uint16_t spawn_y);
    void decrease_hp(uint16_t damage);

    ServerResponseDTO build_movement_dto() const;
    EntityDTO to_entity_dto() const;

    const std::string& get_name() const { return name; }
    uint8_t get_zone() const { return current_zone; }
    uint16_t get_hp() const { return hp; }
    uint16_t get_energy() const { return energy; }
    uint16_t get_gold() const { return gold; }

    void spend_energy(uint16_t amount);
    void take_damage(uint16_t amount);
    bool is_exhausted() const;
    bool is_badly_hurt() const;
    bool is_unconscious() const;
    void restore_full();
    void restore_half();
};

#endif
