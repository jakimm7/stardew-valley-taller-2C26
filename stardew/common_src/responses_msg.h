#ifndef RESPONSES_MSG_H
#define RESPONSES_MSG_H

#include <string>

namespace ResponsesMsg {

inline const std::string INVALID_MAP = "Mapa inválido";
inline const std::string INVALID_JOIN_CODE = "Código de partida inválido";
inline const std::string GAME_NOT_EXISTS = "La partida no existe";
inline const std::string PLAYER_NOT_IN_GAME = "El jugador no pertenece a esta partida";
inline const std::string NAME_ALREADY_USED = "Ese nombre ya esta registrado en esta partida";
inline const std::string CLIENT_NOT_READING = "El cliente no esta leyendo sus mensajes";
}  // namespace ResponsesMsg

#endif