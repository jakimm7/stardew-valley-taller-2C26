#ifndef DTOS_H
#define DTOS_H

#include <chrono>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

struct SkinLayerDTO {
    uint8_t layer_id = 0;   // capa de custo, es decir, qué customizas
    uint16_t custo_id = 0;  // que ropa le pones
};

struct OperationDTO {
    uint8_t domain = 0;
    uint8_t action = 0;
    uint8_t sub_action = 0;
    uint16_t target_id = 0;
    uint16_t sub_target_id = 0;
    uint8_t moved_quantity = 0;
    uint16_t cheat_amount = 0;
    uint16_t pos_x = 0;  // INVENTORY/mueble
    uint16_t pos_y = 0;  // INVENTORY/mueble
    std::string game_name = "";
    std::string join_code = "";
    std::string player_name = "";
    std::string message = "";
    uint8_t map_id = 0;
    std::vector<SkinLayerDTO> skin = {};  // muchas capas (layer) de skin hacen a la skin
};

struct MapInfoDTO {
    uint8_t map_id = 0;
    std::string name;
};

struct GameInfoDTO {
    uint16_t game_id = 0;
    std::string game_name;
    uint8_t players_count = 0;
    std::string char_name;
    std::vector<SkinLayerDTO> skin = {};  // muchas capas (layer) de skin hacen a la skin
    bool is_multiplayer = false;
};

struct EntityDTO {
    uint16_t entity_id = 0;
    uint8_t type = 0;
    uint16_t pos_x = 0;
    uint16_t pos_y = 0;
    uint16_t width = 0;    // SOLO PARA ENTITY_TYPE = BED
    uint16_t height = 0;   // SOLO PARA ENTITY_TYPE = BED
    uint8_t kind = 0;      // SOLO PARA ENTITY_TYPE = MONSTER: que monstruo es (MONSTER_*)
    bool watered = false;  // SOLO PARA ENTITY_TYPE = SOIL: el cultivo ya se rego hoy
    uint8_t direction = 0;
    uint16_t hp = 0;
    uint16_t energy = 0;
    uint16_t max_hp = 0;
    uint16_t max_energy = 0;
    uint8_t state = 0;
    uint16_t gold = 0;
    std::vector<SkinLayerDTO> skin = {};  // solo para entidades de tipo jugador
};

struct InventorySlotDTO {
    uint16_t item_id = 0;
    uint8_t quality = 0;
    uint8_t quantity = 0;
};

// Un item tirado en el piso de una zona.
struct LootDTO {
    uint16_t loot_id = 0;  // identifica este drop: es el target_id de INTERACT/LOOT
    uint16_t item_id = 0;
    uint8_t quality = 0;
    uint8_t quantity = 0;
    uint16_t pos_x = 0;
    uint16_t pos_y = 0;
};

struct PlayerLocationDTO {
    uint16_t player_id = 0;
    uint8_t zone = 0;
    uint16_t pos_x = 0;
    uint16_t pos_y = 0;
    std::string name;
    std::vector<SkinLayerDTO> skin;
};

struct CatalogEntryDTO {
    uint8_t product = 0;  // CATALOG_ITEM o CATALOG_ANIMAL
    uint16_t id = 0;      // item_id o ANIMAL_*
    uint8_t trade = 0;    // CATALOG_SELLS o CATALOG_BUYS
    uint16_t price = 0;
};

struct BundleEntryDTO {
    uint16_t item_id = 0;
    uint8_t min_quality = 0;
    std::string label;
    uint16_t donated = 0;
    uint16_t required = 0;
};

struct BundleDTO {
    std::string name;
    std::string reward;
    std::string note;
    bool completed = false;
    std::vector<BundleEntryDTO> entries;
};

struct ServerResponseDTO {
    uint8_t domain = 0;
    uint8_t action = 0;
    uint8_t status = 0;
    uint8_t sub_action = 0;
    uint16_t target_id = 0;
    uint16_t actor_id = 0;
    uint8_t map_id = 0;
    uint16_t pos_x = 0;
    uint16_t pos_y = 0;
    uint16_t hp = 0;
    uint16_t energy = 0;
    uint16_t gold = 0;
    uint16_t day = 0;
    uint8_t hour = 0;
    uint8_t minute = 0;
    bool unconscious = false;
    std::string join_code = "";  // Este solo se usa en SETTINGS -> MULTUPLAYER
    std::string sender_name = "";
    std::string receiver_name =
            "";  // CHAT/PLAYER_CHAT: destinatario del privado (vacío si es público)
    std::string message = "";
    std::vector<EntityDTO> entities = {};
    std::vector<MapInfoDTO> maps = {};
    std::vector<GameInfoDTO> games = {};
    std::vector<InventorySlotDTO> items = {};
    std::vector<InventorySlotDTO> chest_items = {};  // INTERACT/CHEST: contenido del cofre
    std::vector<LootDTO> loot = {};       // SERVER_IMPULSE/LOOT_UPDATE: todo el loot de la zona
    std::vector<SkinLayerDTO> skin = {};  // muchas capas (layer) de skin hacen a la skin
    std::vector<PlayerLocationDTO> locations = {};
    std::vector<BundleDTO> bundles = {};
    std::vector<CatalogEntryDTO> catalog = {};  // CHAT/MERCHANT_CHAT: respuesta a /consultar_catalogo
    std::vector<std::string> participants = {};
    bool multiplayer = false;
    std::string map_data = "";  // SESSION_ADMIN: TOML del mapa de la partida
};

#endif
