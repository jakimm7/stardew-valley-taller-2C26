#ifndef TRAP_SPAWNER_H
#define TRAP_SPAWNER_H

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "../../common_src/zone.h"
#include "../config/traps_config.h"
#include "model/trap.h"

class TrapSpawner {
private:
    using Factory = std::function<std::unique_ptr<Trap>(uint16_t id, uint8_t zone, uint16_t x,
                                                        uint16_t y, std::mt19937& rng)>;
    std::map<std::string, Factory> factories;

public:
    explicit TrapSpawner(const TrapsConfig& config);

    void populate(const Zone& level, uint8_t zone, uint16_t& next_id, std::mt19937& rng,
                  std::vector<std::unique_ptr<Trap>>& traps) const;
};

#endif
