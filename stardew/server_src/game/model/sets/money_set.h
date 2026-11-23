#ifndef __MONEY_SET_H__
#define __MONEY_SET_H__

#include <cstdint>
#include <string>
#include <vector>

#include "../set.h"

class MoneySet: public Set {
private:
    uint16_t required;
    bool completed = false;

public:
    explicit MoneySet(uint16_t gold);

    bool accept_gold(Player& player) override;
    void force_complete() override;
    bool is_complete() const override;
    void give_reward(RewardContext&) override;
    std::string progress_text() const override;
    std::vector<uint32_t> progress() const override;
    void restore(const std::vector<uint32_t>& progress) override;
};

#endif
