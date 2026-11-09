#ifndef __NPC_H__
#define __NPC_H__

#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "../../../common_src/dtos.h"
#include "../../config/prices_config.h"
#include "../../config/shop_config.h"
#include "../player.h"

class NPC {
private:
    uint16_t id;
    std::string name;
    uint16_t pos_x;
    uint16_t pos_y;
    std::string greeting;
    std::vector<std::string> commands;
    const MerchantShop& shop;
    const PricesConfig& prices;
    std::vector<ShopOffer> today_offers;  // lo que vende hoy: se sortea cada dia

    std::string catalog_text() const;
    bool buy(Player& player, const std::string& item_word, int quantity, std::string& message);
    bool sell(Player& player, const std::string& item_word, int quantity, std::string& message);

public:
    NPC(uint16_t id, const std::string& name, uint16_t x, uint16_t y, const std::string& greeting,
        std::vector<std::string> commands, const MerchantShop& shop, const PricesConfig& prices);
    virtual ~NPC() = default;

    uint16_t get_id() const { return id; }
    bool is_near(uint16_t px, uint16_t py, uint16_t range) const;

    // Elige al azar los productos que ofrece hoy (rotacion diaria del inventario).
    void restock(std::mt19937& rng);

    EntityDTO to_entity_dto() const;
    ServerResponseDTO build_greeting_dto() const;
    // Comandos: "consultar_catalogo", "comprar <item> <cantidad>", "vender <item> <cantidad>".
    ServerResponseDTO handle_command(Player& player, const std::string& command);
};

#endif
