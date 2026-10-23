#include "serealizer.h"

#include <utility>

#define INICIAR_PARTIDA 0
#define UNIRSE_PARTIDA 1
#define CARGAR_PARTIDA 2

Serealizer::Serealizer(Socket&& socket) : protocol(std::move(socket)) {}

GestionSesion::GestionSesion(Socket&& socket) : Serealizer(std::move(socket)) {
  actionDispatcher[INICIAR_PARTIDA] = [this]() {
    std::string game_name = protocol.receive_string();
    std::string player_name = protocol.receive_string();
    return OperationDTO{.action = static_cast<uint8_t>(INICIAR_PARTIDA),
                        .game_name = game_name,
                        .player_name = player_name};
  };
  actionDispatcher[UNIRSE_PARTIDA] = [this]() {
    uint16_t game_id = protocol.receive_uint16();
    return OperationDTO{.action = static_cast<uint8_t>(UNIRSE_PARTIDA),
                        .target_id = game_id};
  };
  actionDispatcher[CARGAR_PARTIDA] = [this]() {
    uint16_t game_id = protocol.receive_uint16();
    return OperationDTO{.action = static_cast<uint8_t>(CARGAR_PARTIDA),
                        .target_id = game_id};
  };
}

OperationDTO GestionSesion::serealize() {
  uint8_t accion_id = protocol.receive_uint8();
}
