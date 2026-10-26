#ifndef CLIENT_OPERATION_H
#define CLIENT_OPERATION_H

#include <cstdint>
#include "dtos.h"

struct PlayerOperation {
    uint16_t player_id;
    OperationDTO dto;
};

#endif
