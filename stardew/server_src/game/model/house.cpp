#include "house.h"

#include <utility>

House::House(uint8_t zone, const HouseConfig& config, std::vector<BedPosition> map_beds):
        zone(zone),
        bed_positions(std::move(map_beds)),
        bed_width(config.bed_width),
        bed_height(config.bed_height) {
    bed_positions.insert(bed_positions.end(), config.beds.begin(), config.beds.end());
}

bool House::overlaps_bed(int x, int y, int w, int h, std::optional<uint16_t> ignore_owner) const {
    for (const auto& [owner, bed]: beds) {
        if (owner == ignore_owner)
            continue;
        if (x < bed.get_x() + bed_width && bed.get_x() < x + w && y < bed.get_y() + bed_height &&
            bed.get_y() < y + h)
            return true;
    }
    return false;
}

void House::assign_bed(uint16_t player_id, std::optional<BedPosition> preferred) {
    if (preferred && !overlaps_bed(preferred->x, preferred->y, bed_width, bed_height)) {
        beds.emplace(player_id, Bed(player_id, preferred->x, preferred->y, bed_width, bed_height));
        return;
    }
    for (const BedPosition& pos: bed_positions) {
        if (!overlaps_bed(pos.x, pos.y, bed_width, bed_height)) {
            beds.emplace(player_id, Bed(player_id, pos.x, pos.y, bed_width, bed_height));
            return;
        }
    }
}

void House::free_bed(uint16_t player_id) { beds.erase(player_id); }

const Bed& House::get_bed(uint16_t player_id) const { return beds.at(player_id); }

const std::map<uint16_t, Bed>& House::get_beds() const { return beds; }

uint8_t House::get_zone() const { return zone; }

void House::move_bed(uint16_t player_id, uint16_t x, uint16_t y) {
    beds.erase(player_id);
    beds.emplace(player_id, Bed(player_id, x, y, bed_width, bed_height));
}
