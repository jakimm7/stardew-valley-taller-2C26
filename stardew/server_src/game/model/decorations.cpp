#include "decorations.h"

#include <algorithm>

#include "../../../common_src/map_constants.h"
#include "../../../common_src/protocol_constants.h"
#include "../game_saver.h"

using namespace MapConstants;

Decorations::Decorations(const std::map<uint16_t, FurnitureSize>& sizes): sizes(sizes) {}

bool Decorations::is_furniture(uint16_t item_type) const { return sizes.contains(item_type); }

FurnitureSize Decorations::size_of(uint16_t item_type) const { return sizes.at(item_type); }

bool Decorations::overlaps(uint8_t zone, int x, int y, int w, int h,
                           std::optional<uint16_t> ignore) const {
    return std::any_of(placed.begin(), placed.end(), [&](const Decoration& d) {
        return d.get_zone() == zone && d.get_id() != ignore && d.overlaps(x, y, w, h);
    });
}

bool Decorations::blocks_walking(uint8_t zone, int x, int y, int w, int h) const {
    return std::any_of(placed.begin(), placed.end(), [&](const Decoration& d) {
        return d.get_zone() == zone && d.get_item_type() != Protocol_constants::ITEM_RUG &&
               d.overlaps(x, y, w, h);
    });
}

void Decorations::add(uint8_t zone, uint16_t item_type, uint16_t x, uint16_t y) {
    const FurnitureSize size = size_of(item_type);
    placed.emplace_back(next_id++, zone, item_type, x, y,
                        static_cast<uint16_t>(size.width * TILE_SIZE),
                        static_cast<uint16_t>(size.height * TILE_SIZE));
}

Decoration* Decorations::find(uint16_t id) {
    auto it = std::find_if(placed.begin(), placed.end(),
                           [id](const Decoration& d) { return d.get_id() == id; });
    return it == placed.end() ? nullptr : &*it;
}

std::optional<uint16_t> Decorations::remove(uint16_t id) {
    auto it = std::find_if(placed.begin(), placed.end(),
                           [id](const Decoration& d) { return d.get_id() == id; });
    if (it == placed.end())
        return std::nullopt;
    const uint16_t item_type = it->get_item_type();
    placed.erase(it);
    return item_type;
}

std::vector<EntityDTO> Decorations::to_entity_dtos(uint8_t zone) const {
    std::vector<EntityDTO> entities;
    for (const Decoration& d: placed)
        if (d.get_zone() == zone)
            entities.push_back(d.to_entity_dto());
    return entities;
}

std::vector<FurnitureSave> Decorations::to_save() const {
    std::vector<FurnitureSave> saved;
    for (const Decoration& d: placed)
        saved.push_back(FurnitureSave{.zone = d.get_zone(),
                                      .item_type = d.get_item_type(),
                                      .x = d.get_x(),
                                      .y = d.get_y()});
    return saved;
}

void Decorations::load(const std::vector<FurnitureSave>& saved) {
    placed.clear();
    next_id = 0;
    for (const FurnitureSave& f: saved)
        if (is_furniture(f.item_type))  // si el mueble ya no esta en el config, se descarta
            add(f.zone, f.item_type, f.x, f.y);
}
