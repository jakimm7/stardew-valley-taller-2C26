#ifndef STARDEW_PROTOCOL_CONSTANTS_H
#define STARDEW_PROTOCOL_CONSTANTS_H
#include <stdint.h>

namespace Protocol_constants {
// Estado de las respuestas del servidor
constexpr uint8_t STATUS_ERROR = 0;
constexpr uint8_t STATUS_OK = 1;

constexpr uint32_t MAX_LONG_STRING = 16 * 1024 * 1024;

// Dominios del protocolo
constexpr uint8_t SESSION_ADMIN = 0;
constexpr uint8_t MOVEMENT = 1;
constexpr uint8_t MAP = 2;
constexpr uint8_t INTERACT = 3;
constexpr uint8_t CHAT = 4;
constexpr uint8_t SETTINGS = 5;
constexpr uint8_t SERVER_IMPULSE = 6;
constexpr uint8_t CHEAT = 7;

// Acciones del dominio de SESSION_ADMIN
constexpr uint8_t CREATE_GAME = 0;
constexpr uint8_t JOIN_GAME = 1;
constexpr uint8_t LOAD_GAME = 2;
constexpr uint8_t EXIT_CLIENT = 3;
constexpr uint8_t LIST_MAPS = 4;
constexpr uint8_t LIST_GAMES = 5;

// Acciones del dominio de MOVEMENT
constexpr uint8_t UP = 0;
constexpr uint8_t DOWN = 1;
constexpr uint8_t RIGHT = 2;
constexpr uint8_t LEFT = 3;
constexpr uint8_t STOP = 4;

// Acciones del dominio de MAP
constexpr uint8_t OPEN_WORLD_MAP = 0;
constexpr uint8_t CLOSE_WORLD_MAP = 1;

// Targets (entidades) del dominio de INTERACT
constexpr uint8_t PLAYER = 0;
constexpr uint8_t CHEST = 1;
constexpr uint8_t MERCHANT = 2;
constexpr uint8_t INVENTORY = 3;
constexpr uint8_t BED = 4;
constexpr uint8_t LOOT = 5;
constexpr uint8_t COMMUNITY_CENTER = 6;
constexpr uint8_t DECORATION = 7;  // retirar o mover un mueble ya colocado, o mover la cama
constexpr uint8_t WARP = 8;

// Sub-acciones de INTERACT/DECORATION. target_id: el mueble (entity_id); pos_x/pos_y: destino
constexpr uint8_t DECORATION_PICK_UP = 0;  // vuelve al inventario
constexpr uint8_t DECORATION_MOVE = 1;
constexpr uint8_t BED_MOVE = 2;  // mueve la cama propia (target_id no se usa)

// Targets del dominio de CHAT
constexpr uint8_t MERCHANT_CHAT = 0;
constexpr uint8_t PLAYER_CHAT = 1;

// Sub-accion de la respuesta de CHAT/MERCHANT_CHAT: trae el catalogo del comerciante
constexpr uint8_t MERCHANT_REPLY_CATALOG = 1;

// Opciones para los settings
constexpr uint8_t MULTIPLAYER = 0;
constexpr uint8_t EXIT_GAME = 1;  // vuelve al lobby sin cerrar la conexion
constexpr uint8_t PAUSE_GAME = 2;
constexpr uint8_t RESUME_GAME = 3;

// Acciones del dominio SERVER_IMPULSE
constexpr uint8_t TIME_UPDATE = 0;
constexpr uint8_t STATS_UPDATE = 1;
constexpr uint8_t CHAT_UPDATE = 2;
constexpr uint8_t ENTITY_UPDATE = 3;
constexpr uint8_t LOOT_UPDATE = 4;
constexpr uint8_t GIFT_OFFERED = 5;  // a quien recibe: alguien le ofrece un regalo
constexpr uint8_t GIFT_RESULT = 6;   // como termino un regalo (aceptado, rechazado, vencido...)
constexpr uint8_t INVENTORY_UPDATE = 7;
constexpr uint8_t CENTER_COMPLETED = 8;
constexpr uint8_t PLAYERS_LOCATION = 9;
constexpr uint8_t HINT_UPDATE = 10;

constexpr uint8_t HINT_NONE = 0;
constexpr uint8_t HINT_TALK = 1;
constexpr uint8_t HINT_OPEN_CHEST = 2;
constexpr uint8_t HINT_OPEN_GOLD_CHEST = 3;
constexpr uint8_t HINT_SLEEP = 4;
constexpr uint8_t HINT_MILK = 5;
constexpr uint8_t HINT_GIFT = 6;
constexpr uint8_t HINT_COMMUNITY_CENTER = 7;
constexpr uint8_t HINT_WARP = 8;

// Tipos de cheats
constexpr uint8_t SET_HP = 0;
constexpr uint8_t SET_ENERGY = 1;
constexpr uint8_t ADD_GOLD = 2;
constexpr uint8_t REMOVE_GOLD = 3;
constexpr uint8_t COMPLETE_BUNDLE = 4;
constexpr uint8_t COMPLETE_ALL_BUNDLES = 5;
constexpr uint8_t COMPLETE_DUNGEON_LVL = 6;
constexpr uint8_t CARE_ALL_CROPS = 7;
constexpr uint8_t CARE_ALL_ANIMALS = 8;

// Tipos de EntityDTO
constexpr uint8_t ENTITY_TYPE_PLAYER = 0;
constexpr uint8_t ENTITY_TYPE_BED = 1;
constexpr uint8_t ENTITY_TYPE_NPC = 2;
constexpr uint8_t ENTITY_TYPE_MONSTER = 3;
constexpr uint8_t ENTITY_TYPE_SOIL = 4;
constexpr uint8_t ENTITY_TYPE_CHEST = 5;
constexpr uint8_t ENTITY_TYPE_ANIMAL = 6;
constexpr uint8_t ENTITY_TYPE_ROCK = 7;

// Mueble colocado en la casa. kind: el item del mueble (ITEM_TABLE...), width/height en px
constexpr uint8_t ENTITY_TYPE_FURNITURE = 8;
constexpr uint8_t ENTITY_TYPE_FLAME = 9;
constexpr uint8_t ENTITY_TYPE_TRAP = 10;
constexpr uint8_t ENTITY_TYPE_WARP = 11;

// Estados del jugador
constexpr uint8_t ENTITY_STATE_IDLE = 0;
constexpr uint8_t ENTITY_STATE_UNCONSCIOUS = 1;
constexpr uint8_t ENTITY_STATE_SLEEPING = 2;
constexpr uint8_t ENTITY_STATE_REVIVING = 3;

// Tipos de ENTITY_TYPE_NPC
constexpr uint16_t NPC_MARNIE = 0;
constexpr uint16_t NPC_CLINT = 1;
constexpr uint16_t NPC_PIERRE = 2;
constexpr uint16_t NPC_ROBIN = 3;

// Tipos de ENTITY_TYPE_MONSTER
constexpr uint8_t MONSTER_SKELETON = 0;
constexpr uint8_t MONSTER_ORC = 1;
constexpr uint8_t MONSTER_VAMPIRE_FEMALE = 2;
constexpr uint8_t MONSTER_VAMPIRE_MALE = 3;
constexpr uint8_t MONSTER_SKULL = 4;

// Estado del cultivo (ENTITY_TYPE_SOIL)
constexpr uint8_t CROP_STATE_SPROUT = 0;
constexpr uint8_t CROP_STATE_GROWING = 1;
constexpr uint8_t CROP_STATE_MATURE = 2;
constexpr uint8_t CROP_STATE_WITHERED = 3;

// Tipos de ENTITY_TYPE_FLAME
constexpr uint8_t FLAME_BLUE = 0;
constexpr uint8_t FLAME_GREEN = 1;

constexpr uint8_t TRAP_SPIKES = 0;
constexpr uint8_t TRAP_FLAMETHROWER = 1;

constexpr uint8_t TRAP_IDLE = 0;
constexpr uint8_t TRAP_ACTIVE = 1;

// Tipos de ENTITY_TYPE_ANIMAL
constexpr uint8_t ANIMAL_COW = 0;
constexpr uint8_t ANIMAL_CHICKEN = 1;

constexpr uint8_t CATALOG_ITEM = 0;
constexpr uint8_t CATALOG_ANIMAL = 1;

constexpr uint8_t CATALOG_SELLS = 0;
constexpr uint8_t CATALOG_BUYS = 1;

// Tipos de mineral
constexpr uint8_t MINERAL_COAL = 0;
constexpr uint8_t MINERAL_LAPISLAZULI = 1;
constexpr uint8_t MINERAL_SILVER = 2;
constexpr uint8_t MINERAL_GOLD = 3;

// Estado de un animal
constexpr uint8_t ANIMAL_STATE_IDLE = 0;
constexpr uint8_t ANIMAL_STATE_READY = 1;

// Sub-acciones de INTERACT/CHEST
constexpr uint8_t CHEST_OPEN = 0;
constexpr uint8_t CHEST_STORE = 1;
constexpr uint8_t CHEST_TAKE = 2;

// Sub-acciones de INTERACT/PLAYER (regalos). Tambien van en GIFT_RESULT para definir como termino.
constexpr uint8_t GIFT_OFFER = 0;
constexpr uint8_t GIFT_ACCEPT = 1;
constexpr uint8_t GIFT_REJECT = 2;
constexpr uint8_t GIFT_EXPIRED = 3;
constexpr uint8_t GIFT_CANCELLED = 4;


// Modos de chat para jugadores
constexpr uint8_t PRIVATE_CHAT = 0;
constexpr uint8_t PUBLIC_CHAT = 1;
constexpr uint16_t NONE_ID = UINT16_MAX;

// Tipos de items
constexpr uint16_t ITEM_NONE = 0;
constexpr uint16_t ITEM_PICKAXE = 1;
constexpr uint16_t ITEM_WATERING_CAN = 2;
constexpr uint16_t ITEM_SHOVEL = 3;
constexpr uint16_t ITEM_SWORD = 4;
constexpr uint16_t ITEM_BED = 5;
constexpr uint16_t ITEM_CHEST = 6;
constexpr uint16_t ITEM_STRAWBERRY_SEED = 10;
constexpr uint16_t ITEM_SPRING_ONION_SEED = 11;
constexpr uint16_t ITEM_POTATO_SEED = 12;
constexpr uint16_t ITEM_PUMPKIN_SEED = 13;
constexpr uint16_t ITEM_STRAWBERRY = 20;
constexpr uint16_t ITEM_SPRING_ONION = 21;
constexpr uint16_t ITEM_POTATO = 22;
constexpr uint16_t ITEM_PUMPKIN = 23;
constexpr uint16_t ITEM_COAL = 30;
constexpr uint16_t ITEM_LAPISLAZULI = 31;
constexpr uint16_t ITEM_SILVER = 32;
constexpr uint16_t ITEM_GOLD_ORE = 33;
constexpr uint16_t ITEM_MILK = 40;
constexpr uint16_t ITEM_EGG = 41;
// Muebles de decoracion (se compran a Robin y se colocan en la casa)
constexpr uint16_t ITEM_TABLE = 50;
constexpr uint16_t ITEM_CHAIR = 51;
constexpr uint16_t ITEM_LAMP = 52;
constexpr uint16_t ITEM_PLANT = 53;
constexpr uint16_t ITEM_RUG = 54;
constexpr uint16_t ITEM_SOFA = 55;
constexpr uint16_t ITEM_BOOKSHELF = 56;
constexpr uint16_t ITEM_ARMCHAIR = 57;

// Calidades de items
constexpr uint8_t QUALITY_BASE = 0;
constexpr uint8_t QUALITY_GOOD = 1;
constexpr uint8_t QUALITY_EXCELLENT = 2;
constexpr uint8_t QUALITY_INCREDIBLE = 3;
constexpr uint8_t QUALITY_PERFECT = 4;

// skin Layers
constexpr uint8_t LAYER_BODY = 0;
constexpr uint8_t LAYER_PANTS = 1;
constexpr uint8_t LAYER_SHIRT = 2;
constexpr uint8_t LAYER_ACCESSORY = 3;
constexpr uint8_t LAYER_HAIR = 4;
constexpr uint8_t LAYER_HAT = 5;
constexpr uint8_t SKIN_LAYER_COUNT = 6;

// Sub-acciones de INTERACT/INVENTORY. OBJECT y FURNITURE van en el pedido y en la respuesta
// (FURNITURE lleva pos_x/pos_y); MINERAL_* solo en la respuesta del pico
constexpr uint8_t OBJECT = 0;
constexpr uint8_t FURNITURE = 1;
constexpr uint8_t MINERAL_ROCK_HIT = 2;    // le pego a una piedra
constexpr uint8_t MINERAL_DISCOVERED = 3;  // la piedra se rompio y solto el mineral
constexpr uint8_t CROP_WATERED = 4;
constexpr uint8_t COW_MILKED = 5;
constexpr uint8_t CROP_HARVESTED = 6;
constexpr uint8_t LOOT_GOLD_CHEST = 7;
constexpr uint8_t SOIL_TILLED = 8;

// Sub-acciones de INTERACT/COMMUNITY_CENTER
constexpr uint8_t CC_STATUS = 0;
constexpr uint8_t CC_DONATE_ITEM = 1;
constexpr uint8_t CC_DONATE_GOLD = 2;
constexpr uint8_t CC_CLAIM = 3;
constexpr uint8_t CC_START_COMBAT = 4;

}  // namespace Protocol_constants

#endif
