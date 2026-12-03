#ifndef HOUSE_H
#define HOUSE_H

#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include "../../config/house_config.h"
#include "furniture/bed.h"

class House {
private:
    uint8_t zone;
    std::vector<BedPosition> bed_positions;
    uint16_t bed_width;
    uint16_t bed_height;
    std::map<uint16_t, Bed> beds;

public:
    // `map_beds`: las camas puestas con el editor, en px. Se usan antes que las del config.
    House(uint8_t zone, const HouseConfig& config, std::vector<BedPosition> map_beds = {});

    // Le da una cama al jugador: en `preferred` (donde la dejo la ultima vez) si esta libre, o
    // si no en la primera posicion del config que no choque con otra cama.
    void assign_bed(uint16_t player_id, std::optional<BedPosition> preferred = std::nullopt);
    void free_bed(uint16_t player_id);
    const Bed& get_bed(uint16_t player_id) const;
    const std::map<uint16_t, Bed>& get_beds() const;
    uint8_t get_zone() const;
    uint16_t get_bed_width() const { return bed_width; }
    uint16_t get_bed_height() const { return bed_height; }

    // Alguna cama (salvo la de `ignore_owner`) toca el rectangulo en px?
    bool overlaps_bed(int x, int y, int w, int h,
                      std::optional<uint16_t> ignore_owner = std::nullopt) const;
    void move_bed(uint16_t player_id, uint16_t x, uint16_t y);
};

#endif
