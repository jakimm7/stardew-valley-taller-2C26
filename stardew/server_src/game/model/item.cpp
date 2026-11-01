#include "item.h"

#include "../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

bool is_starter_item(uint16_t type) {
    switch (type) {
        case ITEM_PICKAXE:
        case ITEM_WATERING_CAN:
        case ITEM_SHOVEL:
        case ITEM_SWORD:
        case ITEM_BED:
            return true;
        default:
            return false;
    }
}
