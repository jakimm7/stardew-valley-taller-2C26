#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../sdl_src/sdl_constants.h"

class GameState {
private:
    std::unordered_map<int, EntityRender> entities;
    GameTime time;
    std::string chat_message;
    bool waiting_for_day = false;
    size_t selected_inventory_slot = 0;
    std::unordered_map<int, std::vector<InventorySlotDTO>> players_inventories;
    std::mutex m;

    std::string direction_to_state(uint8_t direction);

public:
    // Actualiza el estado de una entity específica
    void update_entity(int id, int x, int y, uint8_t direction);

    // Actualiza solo las entidades recibidas, sin tocar el resto del mundo
    void update_entities(const std::vector<EntityDTO>& changed);

    // Actualiza la energía de una entity específica
    void update_entity_energy(int id, uint8_t energy);

    // Actualiza la salud de una entity específica
    void update_entity_health(int id, uint8_t health);

    // Actualiza el oro de una entity específica
    void update_entity_gold(int id, uint16_t gold);

    // Actualiza el tiempo del juego
    void update_time(uint16_t day, uint8_t hour, uint8_t minute);

    // Establece si el juego está esperando a que todos los jugadores esten listos para pasar al
    // siguiente dia
    void set_waiting_for_day(bool waiting);

    // Pregunta si el juego está esperando a que todos los jugadores esten listos para pasar al
    // siguiente dia
    bool is_waiting_for_day();

    // Devuelve una copia del tiempo del juego
    GameTime get_time();

    // Manda una entidad a desmayarse
    void pass_out_entity(int id);

    // Actualiza las stats de una entidad
    void update_entity_stats(int id, uint16_t hp, uint16_t energy, uint16_t gold, bool unconscious);

    // Agrega un mensaje de chat
    void add_chat_message(const std::string& message);

    // Devuelve el mensaje de chat actual
    std::string get_chat_message();

    // Devuelve un mapa con las copias actuales de las entidades
    std::unordered_map<int, EntityRender> get_copy();

    // Devuelve el inventario de un jugador específico
    std::vector<InventorySlotDTO> get_player_inventory(int player_id);

    // Actualiza el inventario con los datos que llegan del servidor
    void update_inventory(int player_id, const std::vector<InventorySlotDTO>& new_inventory);

    void set_selected_inventory_slot(size_t slot);
    size_t get_selected_inventory_slot();

    // Actualiza el estado del mundo con la lista de entidades (las borra a todas)
    void update_world(const std::vector<EntityDTO>& world);
};

#endif
