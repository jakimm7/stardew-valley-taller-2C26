#ifndef __MONEY_BUNDLE_H__
#define __MONEY_BUNDLE_H__

#include <cstdint>
#include <string>
#include <vector>

#include "../bundle.h"

class MoneyBundle: public Bundle {
private:
    uint16_t required;
    uint8_t market_discount_percent;
    uint8_t sell_multiplier;
    bool completed = false;

protected:
    std::string name() const override;
    std::string reward_text() const override;
    std::vector<BundleEntryDTO> entries() const override;

public:
    MoneyBundle(uint16_t gold, uint8_t market_discount_percent, uint8_t sell_multiplier);

    bool accept_gold(Player& player) override;
    void force_complete() override;
    bool is_complete() const override;
    void give_reward(RewardContext&) override;
    std::vector<uint32_t> progress() const override;
    void restore(const std::vector<uint32_t>& progress) override;
};

#endif
