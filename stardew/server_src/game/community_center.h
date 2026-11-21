#ifndef COMMUNITY_CENTER_H
#define COMMUNITY_CENTER_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "../config/community_center_config.h"
#include "../config/prices_config.h"
#include "model/reward_context.h"
#include "model/set.h"

#include "player.h"

struct DonationResult {
    uint8_t accepted;
    bool set_completed;
};

class CommunityCenter {
private:
    std::vector<std::unique_ptr<Set>> sets;

public:
    CommunityCenter(const CommunityCenterConfig& config, const PricesConfig& prices);

    DonationResult donate_item(Player& player, size_t slot, RewardContext& context);
    bool donate_gold(Player& player, RewardContext& context);
    bool is_complete() const;
    std::string progress_text() const;
};

#endif
