#ifndef STARDEW_PROTOCOL_CONSTANTS_H
#define STARDEW_PROTOCOL_CONSTANTS_H
#include <stdint.h>

namespace Protocol_constants {
// Estado de las respuestas del servidor
constexpr uint8_t STATUS_ERROR = 0;
constexpr uint8_t STATUS_OK = 1;

constexpr uint32_t MAX_LONG_STRING = 16 * 1024 * 1024;

// Dominios
constexpr uint8_t SESSION_ADMIN = 0;
constexpr uint8_t MOVEMENT = 1;
constexpr uint8_t MAP = 2;
constexpr uint8_t INTERACT = 3;
constexpr uint8_t CHAT = 4;
constexpr uint8_t SETTINGS = 5;
constexpr uint8_t SERVER_IMPULSE = 6;  // Respuestas que da el server sin que haya una operacion x
                                       // parte del cliente (ejemplo que se baje la vida)
constexpr uint8_t DECREASE_HP = 7;
constexpr uint8_t DECREASE_ENERGY = 8;
constexpr uint8_t INCREASE_GOLD = 9;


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
constexpr uint8_t GO_FARM = 0;
constexpr uint8_t GO_MARKET = 1;
constexpr uint8_t GO_HOME = 2;
constexpr uint8_t GO_MINE = 3;

// Tipos y estados de EntityDTO
constexpr uint8_t ENTITY_TYPE_PLAYER = 0;
constexpr uint8_t ENTITY_TYPE_BED = 1;
constexpr uint8_t ENTITY_TYPE_NPC = 2;
constexpr uint8_t ENTITY_TYPE_MONSTER = 3;
constexpr uint8_t ENTITY_TYPE_SOIL = 4;
constexpr uint8_t ENTITY_TYPE_CHEST = 5;  // cofre para guardar items, colocado en la granja
constexpr uint8_t ENTITY_TYPE_ANIMAL = 6;
constexpr uint8_t ENTITY_TYPE_ROCK = 7;  // kind: MINERAL_*, hp/max_hp: golpes que faltan/totales  // vaca o gallina de la granja (que animal va en `kind`)

// Clases de monstruo: viajan en EntityDTO.kind, solo con ENTITY_TYPE_MONSTER
constexpr uint8_t MONSTER_SKELETON = 0;
constexpr uint8_t MONSTER_ORC = 1;
constexpr uint8_t MONSTER_VAMPIRE_FEMALE = 2;
constexpr uint8_t MONSTER_VAMPIRE_MALE = 3;
constexpr uint8_t MONSTER_SKULL = 4;

constexpr uint16_t NPC_MARNIE = 0;
constexpr uint16_t NPC_CLINT = 1;
constexpr uint16_t NPC_PIERRE = 2;
constexpr uint16_t NPC_ROBIN = 3;
constexpr uint8_t ENTITY_STATE_IDLE = 0;
constexpr uint8_t ENTITY_STATE_UNCONSCIOUS = 1;
constexpr uint8_t ENTITY_STATE_SLEEPING = 2;

// Estado del cultivo en una entidad ENTITY_TYPE_SOIL (la semilla plantada va en `kind`)
constexpr uint8_t CROP_STATE_SPROUT = 0;
constexpr uint8_t CROP_STATE_GROWING = 1;
constexpr uint8_t CROP_STATE_MATURE = 2;
constexpr uint8_t CROP_STATE_WITHERED = 3;  // se reseco por no regarlo: no crece mas

constexpr uint8_t MINERAL_COAL = 0;
constexpr uint8_t MINERAL_LAPISLAZULI = 1;
constexpr uint8_t MINERAL_SILVER = 2;
constexpr uint8_t MINERAL_GOLD = 3;

// Animales de la granja: viajan en EntityDTO.kind, solo con ENTITY_TYPE_ANIMAL
constexpr uint8_t ANIMAL_COW = 0;
constexpr uint8_t ANIMAL_CHICKEN = 1;
// Estado de un animal en EntityDTO.state
constexpr uint8_t ANIMAL_STATE_IDLE = 0;
constexpr uint8_t ANIMAL_STATE_READY = 1;  // vaca lista para ordenar

// Acciones del dominio SERVER_IMPULSE
constexpr uint8_t TIME_UPDATE = 0;
constexpr uint8_t STATS_UPDATE = 1;
constexpr uint8_t CHAT_UPDATE = 2;
constexpr uint8_t ENTITY_UPDATE = 3;
constexpr uint8_t DAY_UPDATE = 4;
constexpr uint8_t LOOT_UPDATE = 5;
constexpr uint8_t GIFT_OFFERED = 6;  // a quien recibe: alguien le ofrece un regalo
constexpr uint8_t GIFT_RESULT = 7;   // como termino un regalo (aceptado, rechazado, vencido...)
constexpr uint8_t INVENTORY_UPDATE = 8;

// Targets (entidades) del dominio de INTERACT
constexpr uint8_t PLAYER = 0;
constexpr uint8_t CHEST = 1;
constexpr uint8_t MERCHANT = 2;
constexpr uint8_t MONSTER = 3;
constexpr uint8_t CROP = 4;  // CULTIVO
constexpr uint8_t PARCEL = 5;
constexpr uint8_t INVENTORY = 6;
constexpr uint8_t COW = 7;
constexpr uint8_t MINE = 8;
constexpr uint8_t BED = 9;
constexpr uint8_t LOOT = 10;
constexpr uint8_t COMMUNITY_CENTER = 11;

// Sub-acciones de INTERACT/CHEST
constexpr uint8_t CHEST_OPEN = 0;   // ver el contenido del cofre
constexpr uint8_t CHEST_STORE = 1;  // guardar: del slot del inventario al cofre
constexpr uint8_t CHEST_TAKE = 2;   // sacar: del slot del cofre al inventario

constexpr uint8_t CC_STATUS = 0;
constexpr uint8_t CC_DONATE_ITEM = 1;
constexpr uint8_t CC_DONATE_GOLD = 2;
constexpr uint8_t CC_CLAIM = 3;

// Sub-acciones de INTERACT/PLAYER (regalos). Tambien van en GIFT_RESULT para decir como termino.
constexpr uint8_t GIFT_OFFER = 0;      // ofrecer el item del slot a otro jugador
constexpr uint8_t GIFT_ACCEPT = 1;     // aceptar el regalo que ofrecio target_id
constexpr uint8_t GIFT_REJECT = 2;     // rechazar el regalo que ofrecio target_id
constexpr uint8_t GIFT_EXPIRED = 3;    // solo en GIFT_RESULT: nadie respondio a tiempo
constexpr uint8_t GIFT_CANCELLED = 4;  // solo en GIFT_RESULT: el otro se fue o ya no tiene el item

// Targets del dominio de CHAT
constexpr uint8_t MERCHANT_CHAT = 0;
constexpr uint8_t PLAYER_CHAT = 1;
constexpr uint8_t OPEN_CHAT = 2;

// Modos de chat para jugadores
constexpr uint8_t PRIVATE_CHAT = 0;
constexpr uint8_t PUBLIC_CHAT = 1;
constexpr uint8_t CHEAT = 2;
constexpr uint16_t NONE_ID = UINT16_MAX;

// Opciones para los settings
constexpr uint8_t SOUND_CONTROL = 0;
constexpr uint8_t MUSIC_CONTROL = 1;
constexpr uint8_t MULTIPLAYER = 2;
constexpr uint8_t EXIT_GAME = 3;
constexpr uint8_t PAUSE_GAME = 4;
constexpr uint8_t RESUME_GAME = 5;

// Tipos de objetos en inventario
constexpr uint8_t OBJECT = 0;
constexpr uint8_t FURNITURE = 1;
constexpr uint8_t MINERAL_ROCK_HIT = 2;
constexpr uint8_t MINERAL_DISCOVERED = 3;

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

// Calidades de items
constexpr uint8_t QUALITY_BASE = 0;
constexpr uint8_t QUALITY_GOOD = 1;
constexpr uint8_t QUALITY_EXCELLENT = 2;
constexpr uint8_t QUALITY_INCREDIBLE = 3;
constexpr uint8_t QUALITY_PERFECT = 4;

// Modos de interactuar con parcela
constexpr uint8_t TILL = 0;  // Labrar
constexpr uint8_t CULTIVATE = 1;

// Provisoria (PARA LOS CHEATS)
constexpr uint8_t DECREASE_HP_ACT = 0;
constexpr int HP_QUANTUM = 25;  // Cantidad de vida que se quita al jugador
                                // cuando se presiona la tecla J
constexpr uint8_t DECREASE_ENERGY_ACT = 1;
constexpr int ENERGY_QUANTUM = 10;  // Cantidad de energía que se quita al jugador
                                    // cuando se presiona la tecla K
constexpr uint8_t INCREASE_GOLD_ACT = 2;
constexpr int GOLD_QUANTUM = 50;  // Cantidad de oro que se agrega al jugador
                                  // cuando se presiona la tecla L

// skin Layers
constexpr uint8_t LAYER_BODY = 0;
constexpr uint8_t LAYER_PANTS = 1;
constexpr uint8_t LAYER_SHIRT = 2;
constexpr uint8_t LAYER_ACCESSORY = 3;
constexpr uint8_t LAYER_HAIR = 4;
constexpr uint8_t LAYER_HAT = 5;
constexpr uint8_t SKIN_LAYER_COUNT = 6;

}  // namespace Protocol_constants

#endif  // STARDEW_PROTOCOL_CONSTANTS_H
