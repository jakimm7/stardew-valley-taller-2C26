#ifndef __SET_H__
#define __SET_H__

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "item.h"

struct KillInfo;
class Player;
class RewardContext;

constexpr uint8_t NOTHING_ACCEPTED = 0;
constexpr uint32_t SET_PENDING = 0;
constexpr uint32_t SET_COMPLETED = 1;

class Set {
public:
    virtual ~Set() = default;

    virtual uint8_t accept_item(const Item&) { return NOTHING_ACCEPTED; }
    virtual bool accept_gold(Player&) { return false; }
    virtual std::optional<std::string> record_kill(const KillInfo&) { return std::nullopt; }
    virtual std::optional<std::string> record_room_survived(uint16_t /*player_id*/) {
        return std::nullopt;
    }
    virtual bool start() { return false; }
    virtual bool claim() { return false; }
    virtual void force_complete() = 0;

    virtual bool is_complete() const = 0;
    virtual void give_reward(RewardContext&) = 0;
    virtual std::string progress_text() const = 0;
    virtual std::vector<uint32_t> progress() const = 0;
    virtual void restore(const std::vector<uint32_t>& progress) = 0;
};

#endif
