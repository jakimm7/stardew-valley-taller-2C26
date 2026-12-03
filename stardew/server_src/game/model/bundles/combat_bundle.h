#ifndef __COMBAT_BUNDLE_H__
#define __COMBAT_BUNDLE_H__

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../../../config/community_center_config.h"
#include "../bundle.h"

#include "combat_conditions.h"

class CombatBundle: public Bundle {
private:
    std::vector<std::unique_ptr<CombatCondition>> conditions;
    uint8_t stats_bonus_percent;
    bool started = false;
    bool claimed = false;

    bool conditions_met() const;
    std::optional<std::string> with_ready_notice(std::optional<std::string> notice) const;

protected:
    std::string name() const override;
    std::string reward_text() const override;
    std::string note() const override;
    std::vector<BundleEntryDTO> entries() const override;

public:
    explicit CombatBundle(const CombatBundleConfig& config);

    std::optional<std::string> record_kill(const KillInfo& kill) override;
    std::optional<std::string> record_room_survived(uint16_t player_id) override;
    bool start() override;
    bool claim() override;
    void force_complete() override;
    bool is_complete() const override;
    void give_reward(RewardContext& context) override;
    std::vector<uint32_t> progress() const override;
    void restore(const std::vector<uint32_t>& progress) override;
};

#endif
