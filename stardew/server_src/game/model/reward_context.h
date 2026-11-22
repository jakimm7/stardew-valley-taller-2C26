#ifndef __REWARD_CONTEXT_H__
#define __REWARD_CONTEXT_H__

#include <cstdint>
#include <map>
#include <random>

#include "../player.h"

#include "animal_farm.h"
#include "loot.h"
#include "market_modifiers.h"

class RewardContext {
private:
    std::map<uint16_t, Player>& players;
    AnimalFarm& animals;
    MarketModifiers& market;
    std::mt19937& rng;
    std::vector<PendingDrop>
            drops;  // si un jugador tenía el inventario lleno al momento de la recompensa
public:
    RewardContext(std::map<uint16_t, Player>& players, AnimalFarm& animals, MarketModifiers& market,
                  std::mt19937& rng);

    void give_gold_to_all(uint16_t amount);
    void give_items_to_all(uint16_t type, uint8_t quality, uint8_t quantity);
    void give_animals_to_all(uint8_t kind, uint16_t quantity, uint16_t price);
    void schedule_market_bonus();
    void boost_stats_to_all(uint8_t percent);
    const std::vector<PendingDrop>& get_drops() const;
};

#endif
