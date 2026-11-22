#ifndef __CLINT_H__
#define __CLINT_H__

#include <cstdint>

#include "../npc.h"

class Clint: public NPC {
public:
    Clint(uint16_t id, uint16_t x, uint16_t y, const MerchantShop& shop,
           const PricesConfig& prices, const MarketModifiers& market);
};

#endif
