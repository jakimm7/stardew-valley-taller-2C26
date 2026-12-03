#include "inventory.h"

#include <algorithm>

#include "../../../common_src/protocol_constants.h"

#include "game_constants.h"

using namespace Protocol_constants;
using namespace GameConstants;

Inventory::Inventory(size_t capacity): slots(capacity) {}

uint8_t Inventory::add(uint16_t type, uint8_t quality, uint8_t quantity) {
    for (auto& slot: slots) {
        if (quantity == 0)
            return 0;
        if (slot && slot->type == type && slot->quality == quality && slot->quantity < MAX_STACK) {
            uint8_t space = MAX_STACK - slot->quantity;
            uint8_t moved = std::min(space, quantity);
            slot->quantity += moved;
            quantity -= moved;
        }
    }

    for (auto& slot: slots) {
        if (quantity == 0)
            return 0;
        if (!slot) {
            uint8_t moved = std::min<uint8_t>(MAX_STACK, quantity);
            slot = Item{.type = type, .quality = quality, .quantity = moved};
            quantity -= moved;
        }
    }
    return quantity;
}

bool Inventory::can_add(uint16_t type, uint8_t quality, uint8_t quantity) const {
    int space = 0;
    for (const auto& slot: slots) {
        if (!slot)
            space += MAX_STACK;
        else if (slot->type == type && slot->quality == quality)
            space += MAX_STACK - slot->quantity;
    }
    return space >= quantity;
}

bool Inventory::remove(size_t slot, uint8_t quantity) {
    if (slot >= slots.size() || !slots[slot])
        return false;
    Item& item = *slots[slot];
    if (is_starter_item(item.type) || quantity == 0 || quantity > item.quantity)
        return false;

    item.quantity -= quantity;
    if (item.quantity == 0)
        slots[slot].reset();
    return true;
}

const std::optional<Item>& Inventory::get(size_t slot) const { return slots.at(slot); }

void Inventory::set(size_t slot, const Item& item) { slots.at(slot) = item; }

size_t Inventory::capacity() const { return slots.size(); }

std::vector<InventorySlotDTO> Inventory::to_dto() const {
    std::vector<InventorySlotDTO> dto;
    for (const auto& slot: slots) {
        if (slot)
            dto.push_back(
                    {.item_id = slot->type, .quality = slot->quality, .quantity = slot->quantity});
        else
            dto.push_back({.item_id = ITEM_NONE, .quality = QUALITY_BASE, .quantity = 0});
    }
    return dto;
}
