#ifndef __COMBAT_SET_H__
#define __COMBAT_SET_H__

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../../../config/community_center_config.h"
#include "../set.h"

#include "combat_conditions.h"

class CombatSet: public Set {
private:
    std::vector<std::unique_ptr<CombatCondition>> conditions;
    uint8_t stats_bonus_percent;
    bool started = false;
    bool claimed = false;

    bool conditions_met() const;
    std::optional<std::string> with_ready_notice(std::optional<std::string> notice) const;

public:
    explicit CombatSet(const CombatSetConfig& config);

    std::optional<std::string> record_kill(const KillInfo& kill) override;
    std::optional<std::string> record_room_survived(uint16_t player_id) override;
    bool start() override;
    bool claim() override;
    void force_complete() override;
    bool is_complete() const override;
    void give_reward(RewardContext& context) override;
    std::string progress_text() const override;
    std::vector<uint32_t> progress() const override;
    void restore(const std::vector<uint32_t>& progress) override;
};

#endif
