#include "client_handler.h"

#include <iostream>

#include "../common_src/protocol_constants.h"

ClientHandler::ClientHandler(Protocol&& p, GameMonitor& m)
    : protocol(std::move(p)),
      game_monitor(m),
      queue(std::make_shared<Queue<std::vector<EntityDTO>>>()),
      sender(protocol, queue),
      is_alive(true) {
  this->id = game_monitor.add_player(this->queue);
}

void ClientHandler::run() {
  sender.start();

  try {
    protocol.send_uint16(id);
    game_monitor.broadcast_world();

    while (is_alive) {
      uint8_t domain = protocol.receive_uint8();
      uint8_t direction = protocol.receive_uint8();

      if (domain == Protocol_constants::MOVEMENT &&
          direction <= Protocol_constants::LEFT) {
        game_monitor.apply_movement(id, direction);
        game_monitor.broadcast_world();
      }
    }
  } catch (const std::exception& error) {
    std::cerr << "Jugador " << id << " desconectado.\n";
  }

  is_alive = false;

  game_monitor.remove_player(id);
  game_monitor.broadcast_world();
}

bool ClientHandler::is_dead() const { return !is_alive; }

void ClientHandler::stop() {
  is_alive = false;
  try {
    protocol.shutdown();
  } catch (const std::exception&) {
    // El cliente puede haberse desconectado antes de que se detenga el server.
  }
  sender.stop();
}

ClientHandler::~ClientHandler() { sender.join(); }
