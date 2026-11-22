#include "clint.h"

Clint::Clint(uint16_t id, uint16_t x, uint16_t y, const MerchantShop& shop,
           const PricesConfig& prices, const MarketModifiers& market):
        NPC(id, "Clint", x, y, "Hola. Si conseguiste minerales en la caverna, te los compro.",
            {"/consultar_catalogo", "/vender <mineral> <cantidad>"},
            shop, prices, market) {}
