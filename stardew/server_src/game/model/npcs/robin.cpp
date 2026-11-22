#include "robin.h"

Robin::Robin(uint16_t id, uint16_t x, uint16_t y, const MerchantShop& shop,
           const PricesConfig& prices, const MarketModifiers& market):
        NPC(id, "Robin", x, y, "Hola! Mira lo que tengo hoy en el taller.",
            {"/consultar_catalogo", "/comprar <producto> <cantidad>"},
            shop, prices, market) {}
