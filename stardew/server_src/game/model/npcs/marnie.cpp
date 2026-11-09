#include "marnie.h"

Marnie::Marnie(uint16_t id, uint16_t x, uint16_t y, const MerchantShop& shop,
           const PricesConfig& prices):
        NPC(id, "Marnie", x, y, "Hola, querido! Hoy tengo productos frescos de la granja.",
            {"/consultar_catalogo", "/comprar <producto> <cantidad>",
             "/vender <producto> <cantidad>"},
            shop, prices) {}
