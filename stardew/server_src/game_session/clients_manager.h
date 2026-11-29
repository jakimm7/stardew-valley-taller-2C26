#ifndef CLIENTS_MANAGER_H
#define CLIENTS_MANAGER_H

#include <cstdint>
#include <map>
#include <mutex>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"

class ClientsManager {
private:
    std::mutex mutex;
    std::map<uint16_t, Queue<ServerResponseDTO>*> outgoing_queues;

    static void try_send(uint16_t player_id, Queue<ServerResponseDTO>& outgoing,
                         const ServerResponseDTO& dto);

public:
    ClientsManager() = default;
    void add_client_queue(uint16_t player_id, Queue<ServerResponseDTO>& outgoing);
    void remove_client_queue(uint16_t player_id);
    void broadcast(const ServerResponseDTO& dto);
    void broadcast_except(uint16_t excluded, const ServerResponseDTO& dto);
    void send_to(uint16_t player_id, const ServerResponseDTO& dto);
};

#endif