#ifndef PLAYER_H
#define PLAYER_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../common_src/dtos.h"
#include "model/furniture/bed.h"
#include "model/inventory.h"

#include "game_saver.h"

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
    bool is_sleeping;
    Inventory inventory;
    bool moving;
    uint16_t held_tool = 0;
    uint8_t tool_uses = 0;

    void give_starter_kit();

public:
    // constructor para jugador q nunca entró
    Player(uint16_t id, const std::string& name, uint8_t initial_zone, uint16_t x, uint16_t y,
           uint16_t hp, uint16_t energy, uint16_t gold, std::vector<SkinLayerDTO> skin);
    // constructor para jugador q ya se había unido
    Player(uint16_t id, const PlayerSave& save, uint8_t initial_zone, uint16_t x, uint16_t y,
           uint16_t max_hp, uint16_t max_energy);

    void move(uint8_t new_direction, uint16_t step, uint8_t exhausted_percent);
    void clamp_position(int zone_width, int zone_height);
    void place_at(uint16_t x, uint16_t y);
    void change_zone(uint8_t new_zone, uint16_t spawn_x, uint16_t spawn_y);

    ServerResponseDTO build_movement_dto() const;
    ServerResponseDTO build_stats_dto() const;
    ServerResponseDTO build_inventory_dto() const;
    EntityDTO to_entity_dto() const;
    void register_tool_use(uint16_t tool);

    uint16_t get_id() const { return id; }
    const std::string& get_name() const { return name; }
    const std::vector<SkinLayerDTO>& get_skin() const { return skin; }
    uint8_t get_zone() const { return current_zone; }
    uint8_t get_direction() const { return direction; }
    uint16_t get_x() const { return pos_x; }
    uint16_t get_y() const { return pos_y; }
    uint16_t get_hp() const { return hp; }
    uint16_t get_energy() const { return energy; }
    uint16_t get_gold() const { return gold; }
    std::pair<int, int> facing_tile() const;
    std::vector<std::pair<int, int>> reach_tiles() const;
    std::pair<int, int> closest_body_point(int y) const;
    const Inventory& get_inventory() const;
    Inventory& get_inventory() { return inventory; }
    std::optional<Item> get_item(size_t slot) const;
    bool remove_item(size_t slot, uint8_t quantity);
    bool add_item(size_t slot, uint8_t quality, uint8_t quantity);
    std::vector<InventorySlotDTO> inventory_to_dto() const;

    void add_gold(uint16_t amount);
    bool spend_gold(uint16_t amount);
    void remove_gold(uint16_t amount);
    void set_hp(uint16_t value);
    void set_energy(uint16_t value);

    void spend_energy(uint16_t amount);
    void decrease_hp(uint16_t damage);
    bool is_exhausted(uint8_t percent) const;
    bool is_badly_hurt(uint8_t percent) const;
    bool is_unconscious() const;
    void boost_max_stats(uint8_t percent);
    void restore_full();
    void restore_half();
    bool is_sleeping_right_now() const;
    bool is_on(const Bed& bed) const;
    bool sleep(const Bed& bed);
    void wake_up();
    void start_moving(uint8_t dir);
    void stop_moving();
    bool is_moving() const;

    PlayerSave to_save() const;
};

#endif
