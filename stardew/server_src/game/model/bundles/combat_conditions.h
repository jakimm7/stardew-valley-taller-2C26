#ifndef __COMBAT_CONDITIONS_H__
#define __COMBAT_CONDITIONS_H__

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "../../../../common_src/dtos.h"
#include "../kill_info.h"

class CombatCondition {
protected:
    std::string name;
    bool completed = false;

    std::string progress_notice(size_t done, size_t required) const;

public:
    explicit CombatCondition(std::string name);
    virtual ~CombatCondition() = default;

    virtual std::optional<std::string> record_kill(const KillInfo&) { return std::nullopt; }
    virtual std::optional<std::string> record_room_survived(uint16_t /*player_id*/) {
        return std::nullopt;
    }

    bool is_complete() const { return completed; }
    BundleEntryDTO to_entry() const;
    void restore(bool done) { completed = done; }
};

class ConsecutiveRoomsKills: public CombatCondition {
private:
    struct Streak {
        uint8_t last_depth;
        uint8_t count;
    };

    uint8_t kind;
    uint8_t required;
    std::map<uint16_t, Streak> streaks;

public:
    ConsecutiveRoomsKills(std::string name, uint8_t kind, uint8_t required);

    std::optional<std::string> record_kill(const KillInfo& kill) override;
};

class SameGroupKills: public CombatCondition {
private:
    std::vector<uint8_t> kinds;
    uint8_t required;
    std::map<uint16_t, std::map<uint16_t, std::set<uint16_t>>> killed;

public:
    SameGroupKills(std::string name, std::vector<uint8_t> kinds, uint8_t required);

    std::optional<std::string> record_kill(const KillInfo& kill) override;
};

class SurviveRoom: public CombatCondition {
public:
    explicit SurviveRoom(std::string name);

    std::optional<std::string> record_room_survived(uint16_t player_id) override;
};

#endif
