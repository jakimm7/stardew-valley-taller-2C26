#include "marnie.h"

#include <algorithm>

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

namespace {
std::string animal_name(uint8_t kind, uint16_t amount) {
    const std::string name = kind == ANIMAL_COW ? "vaca" : "gallina";
    return amount == 1 ? name : name + "s";
}
}  // namespace

Marnie::Marnie(uint16_t id, uint16_t x, uint16_t y, const MerchantShop& shop,
               const PricesConfig& prices, const MarketModifiers& market, AnimalFarm& farm,
               std::mt19937& rng):
        NPC(id, "Marnie", x, y, "Hola, querido! Tengo animales para tu granja.",
            {"/consultar_catalogo", "/comprar <animal> <cantidad>",
             "/vender <producto> <cantidad>"},
            shop, prices, market),
        prices(prices),
        market(market),
        farm(farm),
        rng(rng) {}

std::optional<uint8_t> Marnie::animal_from_word(const std::string& word) {
    if (word == "vaca" || word == "vacas")
        return ANIMAL_COW;
    if (word == "gallina" || word == "gallinas")
        return ANIMAL_CHICKEN;
    return std::nullopt;
}

uint16_t Marnie::price_of(uint8_t kind) const {
    return kind == ANIMAL_COW ? prices.cow : prices.chicken;
}

std::optional<bool> Marnie::buy_other(Player& player, const std::string& word, int quantity,
                                      std::string& message) {
    const std::optional<uint8_t> kind = animal_from_word(word);
    if (!kind)
        return std::nullopt;
    if (quantity < 1 || quantity > UINT8_MAX) {
        message = "Cantidad invalida: usa /comprar <animal> <cantidad>";
        return false;
    }

    const uint16_t room = farm.max(*kind) - farm.count(*kind);
    if (room == 0) {
        message = "Ya tenes el maximo de " + animal_name(*kind, 2) + " (" +
                  std::to_string(farm.max(*kind)) + ")";
        return false;
    }
    const uint16_t price = static_cast<uint16_t>(market.buy_price(price_of(*kind)));
    const uint16_t affordable = price == 0 ? room : player.get_gold() / price;
    const uint16_t wanted = std::min<uint16_t>({static_cast<uint16_t>(quantity), room, affordable});
    if (wanted == 0) {
        message = "No te alcanza el oro: cada " + animal_name(*kind, 1) + " cuesta " +
                  std::to_string(price);
        return false;
    }

    const uint16_t bought = farm.buy(*kind, wanted, rng);
    if (bought == 0) {
        message = "No hay lugar libre en la granja";
        return false;
    }
    player.spend_gold(static_cast<uint16_t>(price * bought));
    message = "Compraste " + std::to_string(bought) + " " + animal_name(*kind, bought) + " por " +
              std::to_string(price * bought) + " de oro. Ya estan en tu granja";
    if (bought < quantity)
        message += " (no se pudieron comprar " + std::to_string(quantity - bought) + ")";
    return true;
}

std::optional<bool> Marnie::sell_other(Player& player, const std::string& word, int quantity,
                                       std::string& message) {
    const std::optional<uint8_t> kind = animal_from_word(word);
    if (!kind)
        return std::nullopt;
    if (quantity < 1 || quantity > UINT8_MAX) {
        message = "Cantidad invalida: usa /vender <animal> <cantidad>";
        return false;
    }

    const uint16_t sold = farm.sell(*kind, static_cast<uint16_t>(quantity));
    if (sold == 0) {
        message = "No tenes " + animal_name(*kind, 2) + " para vender";
        return false;
    }
    const uint16_t paid = static_cast<uint16_t>(
            std::min<uint32_t>(market.sell_price(price_of(*kind)) * sold, UINT16_MAX));
    player.add_gold(paid);
    message = "Vendiste " + std::to_string(sold) + " " + animal_name(*kind, sold) + " por " +
              std::to_string(paid) + " de oro";
    return true;
}

std::string Marnie::other_catalog() const {
    return "Compro y vendo: vaca a " + std::to_string(market.buy_price(prices.cow)) + " (tenes " +
           std::to_string(farm.count(ANIMAL_COW)) + "/" + std::to_string(farm.max(ANIMAL_COW)) +
           "), gallina a " + std::to_string(market.buy_price(prices.chicken)) + " (tenes " +
           std::to_string(farm.count(ANIMAL_CHICKEN)) + "/" +
           std::to_string(farm.max(ANIMAL_CHICKEN)) + ")";
}

std::vector<CatalogEntryDTO> Marnie::other_catalog_entries() const {
    std::vector<CatalogEntryDTO> entries;
    for (uint8_t kind: {ANIMAL_COW, ANIMAL_CHICKEN}) {
        entries.push_back(
                CatalogEntryDTO{.product = CATALOG_ANIMAL,
                                .id = kind,
                                .trade = CATALOG_SELLS,
                                .price = static_cast<uint16_t>(market.buy_price(price_of(kind))),
                                .name = animal_name(kind, 1)});
        entries.push_back(
                CatalogEntryDTO{.product = CATALOG_ANIMAL,
                                .id = kind,
                                .trade = CATALOG_BUYS,
                                .price = static_cast<uint16_t>(market.sell_price(price_of(kind))),
                                .name = animal_name(kind, 1)});
    }
    return entries;
}
