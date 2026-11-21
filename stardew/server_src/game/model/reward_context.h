#ifndef __REWARD_CONTEXT_H__
#define __REWARD_CONTEXT_H__

#include <cstdint>
#include <map>

#include "../player.h"

class RewardContext {
private:
    std::map<uint16_t, Player>& players;

public:
    explicit RewardContext(std::map<uint16_t, Player>& players);

    void give_gold_to_all(uint16_t amount);
};

#endif
