#ifndef INVENTORY_H
#define INVENTORY_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "../../../common_src/dtos.h"

#include "item.h"

class Inventory {
private:
    std::vector<std::optional<Item>> slots;

public:
    explicit Inventory(size_t capacity);

    uint8_t add(uint16_t type, uint8_t quality, uint8_t quantity);
    // true si `quantity` unidades de ese item entran enteras (sin agregarlas).
    bool can_add(uint16_t type, uint8_t quality, uint8_t quantity) const;
    bool remove(size_t slot, uint8_t quantity);
    void set(size_t slot, const Item& item);
    const std::optional<Item>& get(size_t slot) const;
    size_t capacity() const;

    std::vector<InventorySlotDTO> to_dto() const;
};

#endif
