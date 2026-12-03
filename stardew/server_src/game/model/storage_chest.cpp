#include "storage_chest.h"

#include <cstdlib>

#include "../../../common_src/map_constants.h"
#include "../../../common_src/protocol_constants.h"

using namespace MapConstants;
using namespace Protocol_constants;

StorageChest::StorageChest(uint16_t id, uint16_t pos_x, uint16_t pos_y, size_t slots):
        id(id), pos_x(pos_x), pos_y(pos_y), inventory(slots) {}

uint16_t StorageChest::get_id() const { return id; }

uint16_t StorageChest::get_x() const { return pos_x; }

uint16_t StorageChest::get_y() const { return pos_y; }

Inventory& StorageChest::get_inventory() { return inventory; }

const Inventory& StorageChest::get_inventory() const { return inventory; }

bool StorageChest::is_near(uint16_t px, uint16_t py, uint16_t range) const {
    const int feet_x = px + PLAYER_WIDTH / 2;
    const int feet_y = py + PLAYER_HEIGHT - 1;
    const int center_x = pos_x + TILE_SIZE / 2;
    const int center_y = pos_y + TILE_SIZE / 2;
    return std::abs(feet_x - center_x) <= range && std::abs(feet_y - center_y) <= range;
}

EntityDTO StorageChest::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = id;
    ent.type = ENTITY_TYPE_CHEST;
    ent.pos_x = pos_x;
    ent.pos_y = pos_y;
    return ent;
}

bool move_items(Inventory& from, size_t slot, Inventory& to, uint8_t quantity,
                const std::string& full_error, std::string& error) {
    if (slot >= from.capacity() || !from.get(slot)) {
        error = "Ese lugar esta vacio";
        return false;
    }
    const Item item = *from.get(slot);
    if (is_starter_item(item.type)) {
        error = "Las herramientas y la cama no se pueden guardar";
        return false;
    }
    const uint8_t wanted = quantity == 0 ? item.quantity : quantity;
    if (wanted > item.quantity) {
        error = "No hay tantas unidades";
        return false;
    }

    // add devuelve lo que no entro: se saca de `from` solo lo que efectivamente se movio
    const uint8_t left = to.add(item.type, item.quality, wanted);
    const uint8_t moved = wanted - left;
    if (moved == 0) {
        error = full_error;
        return false;
    }
    from.remove(slot, moved);
    return true;
}
