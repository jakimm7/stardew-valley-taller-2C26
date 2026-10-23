#ifndef DTOS_H
#define DTOS_H

#include <cstdint>
#include <string>

constexpr uint8_t FAILURE = 1;

constexpr uint8_t OP_JOIN_GAME = 1;
constexpr uint8_t OP_CREATE_GAME = 2;

struct GameInfo {
  std::string game_name;
  uint8_t current_players;
  uint8_t required_players;

  GameInfo(const std::string& name, uint8_t current, uint8_t required)
      : game_name(name), current_players(current), required_players(required) {}
};

struct CommandDTO {
  const uint8_t operation;
  const uint8_t gameID;
  const uint8_t required_players;

  // unirse
  CommandDTO(uint8_t gameID)
      : operation(OP_JOIN_GAME), gameID(gameID), required_players(0) {}

  // crear
  CommandDTO(uint8_t req, uint8_t gameID)
      : operation(OP_CREATE_GAME), gameID(gameID), required_players(req) {}
};

struct OperationDTO {
  uint8_t domain = 0;
  uint8_t action = 0;
  uint8_t sub_action = 0;
  uint16_t target_id = 0;
  uint16_t sub_target_id =
      0;  // CHEST: id del cofre. PARCEL/cultivar: id de la semilla
  uint8_t moved_quantity = 0;  // CHEST: unidades a mover
  uint8_t map_id = 0;
  uint16_t pos_x = 0;  // INVENTORY/mueble
  uint16_t pos_y = 0;  // INVENTORY/mueble
  std::string game_name = "";
  std::string player_name = "";
  std::string join_code = "";
  std::string message = "";
};

struct EntityDTO {
  uint32_t id;
  uint16_t x;
  uint16_t y;
  bool facing_left;
};

struct EntityRender {
  int id;
  int x;
  int y;
  std::string animation_state;
};

#endif
