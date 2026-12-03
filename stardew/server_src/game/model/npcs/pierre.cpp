#include "pierre.h"

Pierre::Pierre(uint16_t id, uint16_t x, uint16_t y, const MerchantShop& shop,
               const PricesConfig& prices, const MarketModifiers& market):
        NPC(id, "Pierre", x, y, "Bienvenido a Pierre's General Store!",
            {"/consultar_catalogo", "/comprar <semilla> <cantidad>",
             "/vender <producto> <cantidad>"},
            shop, prices, market) {}
