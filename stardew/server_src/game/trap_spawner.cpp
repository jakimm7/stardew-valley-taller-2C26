#include "trap_spawner.h"

#include <utility>

#include "../../common_src/map_constants.h"
#include "../../common_src/protocol_constants.h"
#include "model/traps/flamethrower_trap.h"
#include "model/traps/spike_trap.h"

using namespace MapConstants;
using namespace Protocol_constants;

namespace {
const std::string SPIKES_TYPE = "trap_spikes";
const std::vector<std::pair<std::string, uint8_t>> FLAMETHROWER_TYPES = {
        {"trap_flamethrower_up", UP},
        {"trap_flamethrower_down", DOWN},
        {"trap_flamethrower_right", RIGHT},
        {"trap_flamethrower_left", LEFT}};

int random_phase(const TrapStats& stats, std::mt19937& rng) {
    std::uniform_int_distribution<int> phase(0, stats.period_ticks - 1);
    return phase(rng);
}
}  // namespace

TrapSpawner::TrapSpawner(const TrapsConfig& config) {
    factories[SPIKES_TYPE] = [&config](uint16_t id, uint8_t zone, uint16_t x, uint16_t y,
                                       std::mt19937& rng) {
        return std::make_unique<SpikeTrap>(id, zone, x, y, config.spikes,
                                           random_phase(config.spikes, rng));
    };
    for (const auto& [type, direction]: FLAMETHROWER_TYPES) {
        factories[type] = [&config, direction](uint16_t id, uint8_t zone, uint16_t x, uint16_t y,
                                               std::mt19937& rng) {
            return std::make_unique<FlamethrowerTrap>(id, zone, x, y, config.flamethrower,
                                                      random_phase(config.flamethrower, rng),
                                                      direction, config.flamethrower_range_tiles);
        };
    }
}

void TrapSpawner::populate(const Zone& level, uint8_t zone, uint16_t& next_id, std::mt19937& rng,
                           std::vector<std::unique_ptr<Trap>>& traps) const {
    for (const EntityPlacement& placed: level.get_entities()) {
        auto factory = factories.find(placed.type);
        if (factory == factories.end())
            continue;
        traps.push_back(factory->second(next_id++, zone,
                                        static_cast<uint16_t>(placed.x * TILE_SIZE),
                                        static_cast<uint16_t>(placed.y * TILE_SIZE), rng));
    }
}
