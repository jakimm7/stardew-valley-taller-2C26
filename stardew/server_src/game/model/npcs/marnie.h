#ifndef __MARNIE_H__
#define __MARNIE_H__

#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "../animal_farm.h"
#include "../npc.h"

// Ademas de leche y huevos, compra y vende animales: "/comprar vacas 2", "/vender gallina 1".
// Los animales comprados aparecen en la granja (no van al inventario).
class Marnie: public NPC {
private:
    const PricesConfig& prices;
    const MarketModifiers& market;
    AnimalFarm& farm;
    std::mt19937& rng;

    static std::optional<uint8_t> animal_from_word(const std::string& word);
    uint16_t price_of(uint8_t kind) const;

protected:
    std::optional<bool> buy_other(Player& player, const std::string& word, int quantity,
                                  std::string& message) override;
    std::optional<bool> sell_other(Player& player, const std::string& word, int quantity,
                                   std::string& message) override;
    std::string other_catalog() const override;
    std::vector<CatalogEntryDTO> other_catalog_entries() const override;

public:
    Marnie(uint16_t id, uint16_t x, uint16_t y, const MerchantShop& shop,
           const PricesConfig& prices, const MarketModifiers& market, AnimalFarm& farm,
           std::mt19937& rng);
};

#endif
