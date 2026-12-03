#ifndef SHOP_CONFIG_H
#define SHOP_CONFIG_H

#include <cstdint>
#include <vector>

// Un producto que un comerciante puede vender, con su precio de compra para el jugador.
struct ShopOffer {
    uint16_t item;
    uint16_t price;
};

struct MerchantShop {
    std::vector<ShopOffer> sells;  // todo lo que puede vender; cada dia ofrece una parte
    std::vector<uint16_t> buys;    // lo que le compra al jugador (precio de [prices])
    uint8_t offers_per_day;        // cuantos productos de `sells` ofrece cada dia
};

struct ShopConfig {
    MerchantShop marnie;
    MerchantShop clint;
    MerchantShop pierre;
    MerchantShop robin;
};

#endif
