#ifndef LOOT_H
#define LOOT_H

#include <cstdint>

#include "../../../common_src/dtos.h"

#include "item.h"

// Un item tirado en el piso de una zona, esperando que alguien lo agarre.
struct LootDrop {
    uint16_t id;
    uint8_t zone;
    uint16_t pos_x;
    uint16_t pos_y;
    Item item;

    LootDTO to_dto() const {
        return LootDTO{.loot_id = id,
                       .item_id = item.type,
                       .quality = item.quality,
                       .quantity = item.quantity,
                       .pos_x = pos_x,
                       .pos_y = pos_y};
    }
};

struct PendingDrop {
    uint8_t zone;
    uint16_t pos_x;
    uint16_t pos_y;
    Item item;
};

#endif
