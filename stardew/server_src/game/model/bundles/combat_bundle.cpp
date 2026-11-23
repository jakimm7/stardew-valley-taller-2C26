#include "combat_bundle.h"

#include <algorithm>

#include "../../../../common_src/protocol_constants.h"
#include "../reward_context.h"

using namespace Protocol_constants;

constexpr uint8_t VAMPIRES_PER_PAIR = 2;

namespace {
const std::string NAME = "Pelea";
const std::string STATS_REWARD_PREFIX = "+";
const std::string STATS_REWARD_SUFFIX = "% de vida y energía máximas";
const std::string NOT_STARTED_NOTE = "Sin empezar";
const std::string READY_NOTE = "Listo para reclamar";
}  // namespace

CombatBundle::CombatBundle(const CombatBundleConfig& config):
        stats_bonus_percent(config.stats_bonus_percent) {
    conditions.push_back(std::make_unique<ConsecutiveRoomsKills>(
            "Esqueletos en niveles seguidos", MONSTER_SKELETON, config.skeletons));
    conditions.push_back(std::make_unique<SameGroupKills>(
            "Vampiros de la misma pareja",
            std::vector<uint8_t>{MONSTER_VAMPIRE_FEMALE, MONSTER_VAMPIRE_MALE}, VAMPIRES_PER_PAIR));
    conditions.push_back(std::make_unique<SameGroupKills>(
            "Orcos de la misma manada", std::vector<uint8_t>{MONSTER_ORC}, config.orcs));
    conditions.push_back(std::make_unique<SurviveRoom>("Cuarto de calavera sin daño"));
}

bool CombatBundle::conditions_met() const {
    return std::all_of(conditions.begin(), conditions.end(),
                       [](const auto& condition) { return condition->is_complete(); });
}

std::optional<std::string> CombatBundle::with_ready_notice(
        std::optional<std::string> notice) const {
    if (notice && conditions_met())
        *notice += ". Set de pelea listo para reclamar en el centro comunitario";
    return notice;
}

std::optional<std::string> CombatBundle::record_kill(const KillInfo& kill) {
    if (!started)
        return std::nullopt;
    for (auto& condition: conditions) {
        if (std::optional<std::string> notice = condition->record_kill(kill))
            return with_ready_notice(notice);
    }
    return std::nullopt;
}

std::optional<std::string> CombatBundle::record_room_survived(uint16_t player_id) {
    if (!started)
        return std::nullopt;
    for (auto& condition: conditions) {
        if (std::optional<std::string> notice = condition->record_room_survived(player_id))
            return with_ready_notice(notice);
    }
    return std::nullopt;
}

bool CombatBundle::start() {
    if (started)
        return false;
    started = true;
    return started;
}

bool CombatBundle::claim() {
    if (!started || claimed || !conditions_met())
        return false;
    claimed = true;
    return true;
}

void CombatBundle::force_complete() {
    started = true;
    claimed = true;
    for (auto& condition: conditions) condition->restore(true);
}

bool CombatBundle::is_complete() const { return claimed; }

void CombatBundle::give_reward(RewardContext& context) {
    context.boost_stats_to_all(stats_bonus_percent);
}

std::string CombatBundle::name() const { return NAME; }

std::string CombatBundle::reward_text() const {
    return STATS_REWARD_PREFIX + std::to_string(stats_bonus_percent) + STATS_REWARD_SUFFIX;
}

std::string CombatBundle::note() const {
    if (!started)
        return NOT_STARTED_NOTE;
    if (!claimed && conditions_met())
        return READY_NOTE;
    return "";
}

std::vector<BundleEntryDTO> CombatBundle::entries() const {
    std::vector<BundleEntryDTO> entries;
    for (const auto& condition: conditions) entries.push_back(condition->to_entry());
    return entries;
}

std::vector<uint32_t> CombatBundle::progress() const {
    std::vector<uint32_t> saved{claimed ? BUNDLE_COMPLETED : BUNDLE_PENDING};
    for (const auto& condition: conditions)
        saved.push_back(condition->is_complete() ? BUNDLE_COMPLETED : BUNDLE_PENDING);
    saved.push_back(started ? BUNDLE_COMPLETED : BUNDLE_PENDING);
    return saved;
}

void CombatBundle::restore(const std::vector<uint32_t>& progress) {
    if (progress.empty())
        return;
    claimed = progress[0] == BUNDLE_COMPLETED;
    const size_t count = std::min(progress.size() - 1, conditions.size());
    for (size_t i = 0; i < count; i++) conditions[i]->restore(progress[i + 1] == BUNDLE_COMPLETED);
    started = claimed || (progress.size() > conditions.size() + 1 &&
                          progress[conditions.size() + 1] == BUNDLE_COMPLETED);
}
