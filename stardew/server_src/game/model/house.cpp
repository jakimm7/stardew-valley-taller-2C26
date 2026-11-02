#include "house.h"

#include <algorithm>

House::House(uint8_t zone, const std::vector<BedPosition>& bed_positions, uint16_t bed_width,
             uint16_t bed_height):
        zone(zone), bed_positions(bed_positions), bed_width(bed_width), bed_height(bed_height) {}

bool House::is_position_taken(const BedPosition& pos) const {
    return std::any_of(beds.begin(), beds.end(), [&pos](const auto& entry) {
        return entry.second.get_x() == pos.x && entry.second.get_y() == pos.y;
    });
}

void House::assign_bed(uint16_t player_id) {
    for (const BedPosition& pos: bed_positions) {
        if (!is_position_taken(pos)) {
            beds.emplace(player_id, Bed(player_id, pos.x, pos.y, bed_width, bed_height));
            return;
        }
    }
}

void House::free_bed(uint16_t player_id) { beds.erase(player_id); }

const Bed& House::get_bed(uint16_t player_id) const { return beds.at(player_id); }

const std::map<uint16_t, Bed>& House::get_beds() const { return beds; }

uint8_t House::get_zone() const { return zone; }
