#include "clients_manager.h"

#include <iostream>
#include <stdexcept>

void ClientsManager::add_client_queue(uint16_t player_id, Queue<ServerResponseDTO>& outgoing) {
    std::lock_guard<std::mutex> lock(mutex);
    outgoing_queues[player_id] = &outgoing;
}

void ClientsManager::remove_client_queue(uint16_t player_id) {
    std::lock_guard<std::mutex> lock(mutex);
    outgoing_queues.erase(player_id);
}

void ClientsManager::try_send(uint16_t player_id, Queue<ServerResponseDTO>& outgoing,
                              const ServerResponseDTO& dto) {
    try {
        if (outgoing.try_push(dto))
            return;
        std::cerr << "Jugador " << player_id << " no lee sus mensajes: se lo desconecta\n";
        outgoing.close();
    } catch (const std::runtime_error&) {
        // La cola ya estaba cerrada
    }
}

void ClientsManager::broadcast(const ServerResponseDTO& dto) {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto& [player_id, queue_ptr]: outgoing_queues) {
        try_send(player_id, *queue_ptr, dto);
    }
}

void ClientsManager::broadcast_except(uint16_t excluded, const ServerResponseDTO& dto) {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto& [player_id, queue_ptr]: outgoing_queues) {
        if (player_id != excluded)
            try_send(player_id, *queue_ptr, dto);
    }
}

void ClientsManager::send_to(uint16_t player_id, const ServerResponseDTO& dto) {
    std::lock_guard<std::mutex> lock(mutex);
    auto iterator = outgoing_queues.find(player_id);
    if (iterator != outgoing_queues.end()) {
        auto looked_player_queue = iterator->second;
        try_send(player_id, *looked_player_queue, dto);
    }
}
