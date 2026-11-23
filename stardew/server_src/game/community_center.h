#ifndef COMMUNITY_CENTER_H
#define COMMUNITY_CENTER_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../config/community_center_config.h"
#include "../config/prices_config.h"
#include "model/bundle.h"
#include "model/kill_info.h"
#include "model/reward_context.h"

#include "player.h"

struct DonationResult {
    uint8_t accepted;
    bool bundle_completed;
};

class CommunityCenter {
private:
    std::vector<std::unique_ptr<Bundle>> bundles;

public:
    CommunityCenter(const CommunityCenterConfig& config, const PricesConfig& prices);

    DonationResult donate_item(Player& player, size_t slot, RewardContext& context);
    bool donate_gold(Player& player, RewardContext& context);
    bool start_combat();
    bool claim(RewardContext& context);
    std::optional<std::string> record_kill(const KillInfo& kill);
    std::optional<std::string> record_room_survived(uint16_t player_id);
    bool force_complete(size_t index, RewardContext& context);
    bool force_complete_all(RewardContext& context);
    bool is_complete() const;
    std::vector<BundleDTO> to_dto() const;
    std::vector<std::vector<uint32_t>> progress() const;
    void restore(const std::vector<std::vector<uint32_t>>& progress);
};

#endif
