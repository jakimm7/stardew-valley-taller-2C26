#ifndef __BUNDLE_H__
#define __BUNDLE_H__

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../../common_src/dtos.h"

#include "item.h"

struct KillInfo;
class Player;
class RewardContext;

constexpr uint8_t NOTHING_ACCEPTED = 0;
constexpr uint32_t BUNDLE_PENDING = 0;
constexpr uint32_t BUNDLE_COMPLETED = 1;

class Bundle {
protected:
    virtual std::string name() const = 0;
    virtual std::string reward_text() const = 0;
    virtual std::string note() const;
    virtual std::vector<BundleEntryDTO> entries() const = 0;

public:
    virtual ~Bundle() = default;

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
    virtual std::vector<uint32_t> progress() const = 0;
    virtual void restore(const std::vector<uint32_t>& progress) = 0;

    BundleDTO to_dto() const;
};

#endif
