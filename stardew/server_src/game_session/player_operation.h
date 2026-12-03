#ifndef PLAYER_OPERATION_H
#define PLAYER_OPERATION_H

#include <cstdint>

#include "../../common_src/dtos.h"
struct PlayerOperation {
    uint16_t player_id;
    OperationDTO dto;
};

#endif
