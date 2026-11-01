#ifndef ITEM_H
#define ITEM_H

#include <cstdint>

struct Item {
    uint16_t type;
    uint8_t quality;
    uint8_t quantity;
};

bool is_starter_item(uint16_t type);

#endif
