#include "combat_conditions.h"

#include <algorithm>
#include <utility>

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

namespace {
constexpr uint16_t CONDITION_STEPS = 1;
constexpr uint16_t NO_STEPS = 0;
}  // namespace

CombatCondition::CombatCondition(std::string name): name(std::move(name)) {}

std::string CombatCondition::progress_notice(size_t done, size_t required) const {
    std::string notice = name + ": " + std::to_string(done) + "/" + std::to_string(required);
    if (completed)
        notice += " - condicion cumplida!";
    return notice;
}

BundleEntryDTO CombatCondition::to_entry() const {
    return BundleEntryDTO{.item_id = ITEM_NONE,
                          .min_quality = QUALITY_BASE,
                          .label = name,
                          .donated = completed ? CONDITION_STEPS : NO_STEPS,
                          .required = CONDITION_STEPS};
}

ConsecutiveRoomsKills::ConsecutiveRoomsKills(std::string name, uint8_t kind, uint8_t required):
        CombatCondition(std::move(name)), kind(kind), required(required) {}

std::optional<std::string> ConsecutiveRoomsKills::record_kill(const KillInfo& kill) {
    if (completed || kill.kind != kind)
        return std::nullopt;
    auto streak = streaks.find(kill.player_id);
    if (streak == streaks.end()) {
        streak =
                streaks.emplace(kill.player_id, Streak{.last_depth = kill.depth, .count = 1}).first;
    } else if (kill.depth == streak->second.last_depth + 1) {
        streak->second.last_depth = kill.depth;
        streak->second.count++;
    } else if (kill.depth != streak->second.last_depth) {
        streak->second = Streak{.last_depth = kill.depth, .count = 1};
    }
    completed = streak->second.count >= required;
    return progress_notice(streak->second.count, required);
}

SameGroupKills::SameGroupKills(std::string name, std::vector<uint8_t> kinds, uint8_t required):
        CombatCondition(std::move(name)), kinds(std::move(kinds)), required(required) {}

std::optional<std::string> SameGroupKills::record_kill(const KillInfo& kill) {
    if (completed || std::find(kinds.begin(), kinds.end(), kill.kind) == kinds.end())
        return std::nullopt;
    std::set<uint16_t>& group = killed[kill.player_id][kill.group_id];
    group.insert(kill.enemy_id);
    completed = group.size() >= required;
    return progress_notice(group.size(), required);
}

SurviveRoom::SurviveRoom(std::string name): CombatCondition(std::move(name)) {}

std::optional<std::string> SurviveRoom::record_room_survived(uint16_t /*player_id*/) {
    if (completed)
        return std::nullopt;
    completed = true;
    return progress_notice(1, 1);
}
