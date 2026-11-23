#include "chat_router.h"

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

// Respuesta al remitente cuando su mensaje fue rechazado. El texto del error va en message.
ChatDelivery ChatRouter::make_error_delivery(uint16_t receive_id, uint8_t sub_action,
                                             const std::string& error_msg) const {
    uint8_t safe_mode = (sub_action == PRIVATE_CHAT) ? PRIVATE_CHAT : PUBLIC_CHAT;
    return ChatDelivery{.receive_id = receive_id,
                        .response = ServerResponseDTO{.domain = CHAT,
                                                      .action = PLAYER_CHAT,
                                                      .status = STATUS_ERROR,
                                                      .sub_action = safe_mode,
                                                      .message = error_msg}};
}

// Respuesta al remitente cuando su mensaje se entrego: el mismo mensaje, para que lo imprima.
ChatDelivery ChatRouter::make_confirmation(uint16_t sender_id, uint8_t sub_action,
                                           const std::string& receiver_name,
                                           const std::string& message) const {
    return ChatDelivery{.receive_id = sender_id,
                        .response = ServerResponseDTO{.domain = CHAT,
                                                      .action = PLAYER_CHAT,
                                                      .status = STATUS_OK,
                                                      .sub_action = sub_action,
                                                      .actor_id = sender_id,
                                                      .receiver_name = receiver_name,
                                                      .message = message}};
}

// Mensaje que le llega a un receptor (publico o privado).
ChatDelivery ChatRouter::make_chat_update(uint16_t receive_id, uint8_t sub_action,
                                          uint16_t sender_id, const std::string& sender_name,
                                          const std::string& message) const {
    return ChatDelivery{.receive_id = receive_id,
                        .response = ServerResponseDTO{.domain = SERVER_IMPULSE,
                                                      .action = CHAT_UPDATE,
                                                      .sub_action = sub_action,
                                                      .actor_id = sender_id,
                                                      .sender_name = sender_name,
                                                      .message = message}};
}

std::vector<ChatDelivery> ChatRouter::route_message(
        uint16_t sender_id, const std::string& sender_name, const OperationDTO& op,
        const std::unordered_map<std::string, uint16_t>& connected_players) const {
    if (op.message.empty()) {
        return {make_error_delivery(sender_id, op.sub_action, "El mensaje no puede estar vacio")};
    }
    if (op.message.size() > MAX_CHAT_LEN) {
        return {make_error_delivery(sender_id, op.sub_action,
                                    "El mensaje supera los 200 caracteres")};
    }

    if (op.sub_action == PUBLIC_CHAT) {
        std::vector<ChatDelivery> deliveries;
        deliveries.reserve(connected_players.size());
        deliveries.push_back(make_confirmation(sender_id, PUBLIC_CHAT, "", op.message));
        for (const auto& [name, id]: connected_players) {
            if (id != sender_id)
                deliveries.push_back(
                        make_chat_update(id, PUBLIC_CHAT, sender_id, sender_name, op.message));
        }
        return deliveries;
    }

    if (op.sub_action == PRIVATE_CHAT) {
        const std::string& target_name = op.player_name;

        if (target_name.empty()) {
            return {make_error_delivery(sender_id, PRIVATE_CHAT,
                                        "Tenes que indicar a quien va el mensaje: @jugador")};
        }
        if (target_name == sender_name) {
            return {make_error_delivery(sender_id, PRIVATE_CHAT,
                                        "No podes mandarte un mensaje privado a vos mismo")};
        }

        auto it = connected_players.find(target_name);
        if (it == connected_players.end()) {
            return {make_error_delivery(sender_id, PRIVATE_CHAT,
                                        "El jugador @" + target_name + " no esta conectado")};
        }

        uint16_t target_id = it->second;
        return {make_confirmation(sender_id, PRIVATE_CHAT, target_name, op.message),
                make_chat_update(target_id, PRIVATE_CHAT, sender_id, sender_name, op.message)};
    }
    return {};
}
