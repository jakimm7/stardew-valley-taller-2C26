#ifndef __MONEY_BUNDLE_H__
#define __MONEY_BUNDLE_H__

#include <cstdint>
#include <string>
#include <vector>

#include "../bundle.h"

class MoneyBundle: public Bundle {
private:
    uint16_t required;
    bool completed = false;

public:
    explicit MoneyBundle(uint16_t gold);

    bool accept_gold(Player& player) override;
    void force_complete() override;
    bool is_complete() const override;
    void give_reward(RewardContext&) override;
    std::string progress_text() const override;
    std::vector<uint32_t> progress() const override;
    void restore(const std::vector<uint32_t>& progress) override;
};

#endif
