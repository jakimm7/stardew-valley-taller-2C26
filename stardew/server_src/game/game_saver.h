#ifndef GAME_SAVER_H
#define GAME_SAVER_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../common_src/dtos.h"

struct PlayerSave {
    std::string name;
    std::vector<SkinLayerDTO> skin;
    uint16_t hp;
    uint16_t energy;
    uint16_t gold;
    std::vector<InventorySlotDTO> inventory;
};

struct WorldSave {
    uint16_t day;
    std::vector<PlayerSave> players;
};

class GameSaver {
private:
    std::optional<WorldSave> last_save;

public:
    void save(const WorldSave& state);
    std::optional<WorldSave> load() const;
};

#endif
