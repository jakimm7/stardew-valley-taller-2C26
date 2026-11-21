#ifndef __REWARD_CONTEXT_H__
#define __REWARD_CONTEXT_H__

#include <cstdint>
#include <map>

#include "../player.h"
#include "loot.h"

class RewardContext {
private:
    std::map<uint16_t, Player>& players;
    std::vector<PendingDrop> drops; // si un jugador tenía el inventario lleno al momento de la recompensa
public:
    explicit RewardContext(std::map<uint16_t, Player>& players);

    void give_gold_to_all(uint16_t amount);
    void give_items_to_all(uint16_t type, uint8_t quality, uint8_t quantity);
    const std::vector<PendingDrop>& get_drops() const;
};

#endif
