#include "npc.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <utility>

#include "../../../common_src/protocol_constants.h"

#include "item.h"

using namespace Protocol_constants;

NPC::NPC(uint16_t id, const std::string& name, uint16_t x, uint16_t y, const std::string& greeting,
         std::vector<std::string> commands, const MerchantShop& shop, const PricesConfig& prices,
         const MarketModifiers& market):
        id(id),
        name(name),
        pos_x(x),
        pos_y(y),
        greeting(greeting),
        commands(std::move(commands)),
        shop(shop),
        prices(prices),
        market(market) {}

void NPC::restock(std::mt19937& rng) {
    today_offers = shop.sells;
    std::shuffle(today_offers.begin(), today_offers.end(), rng);
    if (today_offers.size() > shop.offers_per_day)
        today_offers.resize(shop.offers_per_day);
}

bool NPC::is_near(uint16_t px, uint16_t py, uint16_t range) const {
    return std::abs(px - pos_x) <= range && std::abs(py - pos_y) <= range;
}

EntityDTO NPC::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = this->id;
    ent.type = ENTITY_TYPE_NPC;
    ent.pos_x = this->pos_x;
    ent.pos_y = this->pos_y;
    ent.direction = DOWN;
    ent.state = ENTITY_STATE_IDLE;
    return ent;
}

ServerResponseDTO NPC::build_greeting_dto() const {
    std::string message = greeting + " Comandos:";
    for (const std::string& command: commands) {
        message += " " + command;
    }

    ServerResponseDTO dto{};
    dto.domain = INTERACT;
    dto.action = MERCHANT;
    dto.target_id = id;
    dto.sender_name = name;
    dto.message = message;
    return dto;
}

ServerResponseDTO NPC::handle_command(Player& player, const std::string& command) {
    std::istringstream words(command);
    std::string action;
    std::string item_word;
    int quantity = 0;  // si no viene o no es un numero, queda en 0 y es invalida
    words >> action >> item_word >> quantity;

    std::string message;
    bool ok = false;
    if (action == "consultar_catalogo") {
        message = catalog_text();
        const std::string extra = other_catalog();
        if (!extra.empty())
            message += " | " + extra;
        ok = true;
    } else if (action == "comprar") {
        const std::optional<bool> other = buy_other(player, item_word, quantity, message);
        ok = other ? *other : buy(player, item_word, quantity, message);
    } else if (action == "vender") {
        const std::optional<bool> other = sell_other(player, item_word, quantity, message);
        ok = other ? *other : sell(player, item_word, quantity, message);
    } else {
        message = "Comando no reconocido: /" + command;
    }

    ServerResponseDTO dto{};
    dto.domain = CHAT;
    dto.action = MERCHANT_CHAT;
    dto.status = ok ? STATUS_OK : STATUS_ERROR;
    dto.sub_action = action == "consultar_catalogo" ? MERCHANT_REPLY_CATALOG : 0;
    dto.target_id = id;
    dto.gold = player.get_gold();
    dto.items = player.get_inventory().to_dto();
    dto.message = message;
    if (action == "consultar_catalogo")
        dto.catalog = catalog_entries();
    return dto;
}

std::vector<CatalogEntryDTO> NPC::catalog_entries() const {
    std::vector<CatalogEntryDTO> entries;
    for (const ShopOffer& offer: today_offers)
        entries.push_back(
                CatalogEntryDTO{.product = CATALOG_ITEM,
                                .id = offer.item,
                                .trade = CATALOG_SELLS,
                                .price = static_cast<uint16_t>(market.buy_price(offer.price)),
                                .name = item_name(offer.item)});
    for (uint16_t item: shop.buys) {
        std::optional<uint16_t> price =
                unit_sell_price(Item{.type = item, .quality = QUALITY_BASE, .quantity = 1}, prices);
        entries.push_back(CatalogEntryDTO{
                .product = CATALOG_ITEM,
                .id = item,
                .trade = CATALOG_BUYS,
                .price = static_cast<uint16_t>(market.sell_price(price.value_or(0))),
                .name = item_name(item)});
    }
    const std::vector<CatalogEntryDTO> others = other_catalog_entries();
    entries.insert(entries.end(), others.begin(), others.end());
    return entries;
}

std::string NPC::catalog_text() const {
    std::string text;
    if (!today_offers.empty()) {
        text = "Hoy vendo:";
        for (const ShopOffer& offer: today_offers)
            text += " " + item_name(offer.item) + " a " +
                    std::to_string(market.buy_price(offer.price)) + ",";
        text.pop_back();  // la ultima coma
    }
    if (!shop.buys.empty()) {
        text += text.empty() ? "Compro:" : " | Compro:";
        for (uint16_t item: shop.buys) {
            std::optional<uint16_t> price = unit_sell_price(
                    Item{.type = item, .quality = QUALITY_BASE, .quantity = 1}, prices);
            text += " " + item_name(item) + " a " +
                    std::to_string(market.sell_price(price.value_or(0))) + ",";
        }
        text.pop_back();
    }
    return text.empty() ? "Hoy no tengo nada para vos." : text;
}

bool NPC::buy(Player& player, const std::string& item_word, int quantity, std::string& message) {
    std::optional<uint16_t> type = item_from_name(item_word);
    auto offer = std::find_if(today_offers.begin(), today_offers.end(),
                              [&type](const ShopOffer& o) { return type && o.item == *type; });
    if (offer == today_offers.end()) {
        message = name + " hoy no vende " + item_word;
        return false;
    }
    if (quantity < 1 || quantity > UINT8_MAX) {
        message = "Cantidad invalida: usa /comprar <item> <cantidad>";
        return false;
    }
    const uint32_t unit_price = market.buy_price(offer->price);
    const uint32_t cost = unit_price * quantity;
    if (cost > player.get_gold()) {
        message = "No te alcanza el oro: cuesta " + std::to_string(cost);
        return false;
    }

    // add devuelve lo que no entro: solo se cobra lo que efectivamente entro al inventario
    const uint8_t left =
            player.get_inventory().add(*type, QUALITY_BASE, static_cast<uint8_t>(quantity));
    const int bought = quantity - left;
    if (bought == 0) {
        message = "No tenes lugar en el inventario";
        return false;
    }
    const uint16_t paid = static_cast<uint16_t>(unit_price * bought);
    player.spend_gold(paid);
    message = "Compraste " + std::to_string(bought) + " " + item_word + " por " +
              std::to_string(paid) + " de oro";
    if (left > 0)
        message += " (no entraron " + std::to_string(left) + ")";
    return true;
}

bool NPC::sell(Player& player, const std::string& item_word, int quantity, std::string& message) {
    std::optional<uint16_t> type = item_from_name(item_word);
    if (!type || std::find(shop.buys.begin(), shop.buys.end(), *type) == shop.buys.end()) {
        message = name + " no compra " + item_word;
        return false;
    }
    if (quantity < 1 || quantity > UINT8_MAX) {
        message = "Cantidad invalida: usa /vender <item> <cantidad>";
        return false;
    }

    Inventory& inventory = player.get_inventory();
    int available = 0;
    for (size_t slot = 0; slot < inventory.capacity(); slot++) {
        const std::optional<Item>& item = inventory.get(slot);
        if (item && item->type == *type)
            available += item->quantity;
    }
    if (available < quantity) {
        message = "Solo tenes " + std::to_string(available) + " " + item_word;
        return false;
    }

    // Se vende de cada slot con ese item; el precio depende de la calidad de cada uno
    uint32_t earned = 0;
    int remaining = quantity;
    for (size_t slot = 0; slot < inventory.capacity() && remaining > 0; slot++) {
        const std::optional<Item>& item = inventory.get(slot);
        if (!item || item->type != *type)
            continue;
        const Item sold = *item;  // copia: remove puede vaciar el slot
        const uint8_t take = static_cast<uint8_t>(std::min<int>(remaining, sold.quantity));
        if (inventory.remove(slot, take)) {
            earned += market.sell_price(unit_sell_price(sold, prices).value_or(0)) * take;
            remaining -= take;
        }
    }
    player.add_gold(static_cast<uint16_t>(std::min<uint32_t>(earned, UINT16_MAX)));
    message = "Vendiste " + std::to_string(quantity - remaining) + " " + item_word + " por " +
              std::to_string(earned) + " de oro";
    return true;
}

std::optional<bool> NPC::buy_other(Player&, const std::string&, int, std::string&) {
    return std::nullopt;
}

std::optional<bool> NPC::sell_other(Player&, const std::string&, int, std::string&) {
    return std::nullopt;
}

std::string NPC::other_catalog() const { return ""; }

std::vector<CatalogEntryDTO> NPC::other_catalog_entries() const { return {}; }
