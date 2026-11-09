#ifndef __MARNIE_H__
#define __MARNIE_H__

#include <cstdint>

#include "../npc.h"

class Marnie: public NPC {
public:
    Marnie(uint16_t id, uint16_t x, uint16_t y, const MerchantShop& shop,
           const PricesConfig& prices);
};

#endif
