#ifndef __PIERRE_H__
#define __PIERRE_H__

#include <cstdint>

#include "../npc.h"

class Pierre: public NPC {
public:
    Pierre(uint16_t id, uint16_t x, uint16_t y, const MerchantShop& shop,
           const PricesConfig& prices, const MarketModifiers& market);
};

#endif
