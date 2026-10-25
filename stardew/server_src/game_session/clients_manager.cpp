#include "clients_manager.h"

void ClientsManager::add_client_queue(uint16_t player_id, Queue<ServerResponseDTO>& queue) {
    std::lock_guard<std::mutex> lock(mutex);
    client_queues[player_id] = &queue;
}

void ClientsManager::remove_client_queue(uint16_t player_id) {
    std::lock_guard<std::mutex> lock(mutex);
    client_queues.erase(player_id);
}

void ClientsManager::try_send(Queue<ServerResponseDTO>& queue, const ServerResponseDTO& dto) {
    try {
        queue.try_push(dto);
    } catch (const ClosedQueue&) { }
}

void ClientsManager::broadcast(const ServerResponseDTO& dto) {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto& [player_id, queue_ptr] : client_queues) {
        try_send(*queue_ptr, dto);
    }
}

void ClientsManager::send_to(uint16_t player_id, const ServerResponseDTO& dto) {
    std::lock_guard<std::mutex> lock(mutex);
    auto iterator = client_queues.find(player_id);
    if (iterator != client_queues.end()) {
        auto looked_player_queue = iterator->second;
        try_send(*looked_player_queue, dto);
    }
}
