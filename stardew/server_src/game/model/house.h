#ifndef HOUSE_H
#define HOUSE_H

#include <cstdint>
#include <map>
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

    bool is_position_taken(const BedPosition& pos) const;

public:
    House(uint8_t zone, const std::vector<BedPosition>& bed_positions, uint16_t bed_width,
          uint16_t bed_height);

    void assign_bed(uint16_t player_id);
    void free_bed(uint16_t player_id);
    const Bed& get_bed(uint16_t player_id) const;
    const std::map<uint16_t, Bed>& get_beds() const;
    uint8_t get_zone() const;
};

#endif
