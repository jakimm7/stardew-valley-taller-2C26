#ifndef __ROBIN_H__
#define __ROBIN_H__

#include <cstdint>

#include "../npc.h"

class Robin: public NPC {
public:
    Robin(uint16_t id, uint16_t x, uint16_t y, const MerchantShop& shop,
           const PricesConfig& prices, const MarketModifiers& market);
};

#endif
