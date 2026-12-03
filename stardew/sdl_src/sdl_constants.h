#ifndef SDL_CONSTANTS_H
#define SDL_CONSTANTS_H

#include <array>
#include <map>

#include "../common_src/protocol_constants.h"

#include "sdl_structs.h"

namespace SDL_Constants {
// Tamaño de pantalla
constexpr int WINDOW_WIDTH = 1200;
constexpr int WINDOW_HEIGHT = 720;

// Frames por segundo
constexpr int FRAMES_PER_SECOND = 60;

// Pasos del scroll
constexpr int SCROLL_STEP = 60;

// para que la cama no pise al jugador en el mapa de entidades
constexpr int NPC_RENDER_ID_OFFSET = 1000;
constexpr int BED_RENDER_ID_OFFSET = 2000;
constexpr int MONSTER_RENDER_ID_OFFSET = 3000;
constexpr int SOIL_RENDER_ID_OFFSET = 4000;
constexpr int CHEST_RENDER_ID_OFFSET = 5000;
constexpr int ANIMAL_RENDER_ID_OFFSET = 6000;
constexpr int ROCK_RENDER_ID_OFFSET = 7000;
constexpr int FURNITURE_RENDER_ID_OFFSET = 8000;
constexpr int FLAME_RENDER_ID_OFFSET = 9000;
constexpr int TRAP_RENDER_ID_OFFSET = 10000;
constexpr int WARP_RENDER_ID_OFFSET = 11000;

constexpr char SOIL_DRY_PATH[] = "assets/img/Farm/Crops/dry_till_parcel_16x16.png";
constexpr char SOIL_WET_PATH[] = "assets/img/Farm/Crops/wet_till_parcel_16x16.png";

// Aviso sobre el cultivo que hay que regar (la hoja mide 4x9)
constexpr char PATH_ALERT_ICON[] = "assets/img/Misc/expression_alerted.png";
constexpr int ALERT_ICON_WIDTH = 4;
constexpr int ALERT_ICON_HEIGHT = 9;
constexpr int ALERT_ICON_SCALE = 2;

// Cultivos sobre la tierra arada: un cuadrado centrado en la baldosa
constexpr int CROP_GROWING_SIZE = 10;  // creciendo: chico
constexpr int CROP_MATURE_SIZE = 22;   // maduro: casi toda la baldosa

// Hojas de sprites de los NPC: 4 columnas x 6 filas.
constexpr char CLINT_PATH[] = "assets/img/Market/NPCs/NPC_Clint.png";
constexpr char MARNIE_PATH[] = "assets/img/Market/NPCs/NPC_Marnie.png";
constexpr char PIERRE_PATH[] = "assets/img/Market/NPCs/NPC_Pierre.png";
constexpr char ROBIN_PATH[] = "assets/img/Market/NPCs/NPC_Robin.png";
constexpr int SPRITE_SOURCE_X = 0;
constexpr int SPRITE_SOURCE_WIDTH = 16;
constexpr int SPRITE_SOURCE_HEIGHT = 32;
constexpr int SPRITE_FRAME_HEIGHT = 32;
constexpr int SPRITE_DRAW_WIDTH = 31;
constexpr int SPRITE_DRAW_HEIGHT = 62;
constexpr int SPRITE_DRAW_OFFSET_Y = 0;
constexpr int WALK_FRAME_MS = 150;
constexpr int WALK_STOP_MS = 150;
constexpr std::array<int, 4> WALK_CYCLE_COLUMNS = {0, 1, 0, 2};
constexpr std::array<int, 3> WALK_HEAD_OFFSET_Y = {0, 1, 1};
constexpr int TOOL_SWING_MS = 480;

// Jugadores: hoja del granjero (cuerpo base, sin la skin elegida en el lobby).
// Cuadros de 16x32; fila 0 mirando abajo, 1 a la derecha, 2 arriba (izquierda = derecha espejada).
// Los brazos son otra capa, 6 cuadros (96 px) a la derecha del cuerpo.
constexpr char FARMER_BASE_PATH[] =
        "assets/img/Characters/StardewValley/StardewValley_Character_Farmer Base.png";
constexpr int FARMER_ROW_DOWN = 0;
constexpr int FARMER_ROW_RIGHT = 1;
constexpr int FARMER_ROW_UP = 2;
constexpr int FARMER_ARMS_OFFSET_X = 96;

// Hojas de la skin (las mismas que usa el lobby en SkinRender). Cada capa tiene su orden de filas:
//   cuerpo y pantalon: abajo, derecha, arriba (izquierda = derecha espejada), cuadros de 16x32
//   remera: abajo, derecha, izquierda, arriba, cuadros de 8x8
//   pelo: abajo, derecha, arriba (izquierda = derecha espejada), cuadros de 16x32
//   accesorio: abajo, derecha (izquierda espejada; de espaldas no se ve), cuadros de 16x16
//   sombrero: abajo, derecha, izquierda, arriba, cuadros de 20x20
constexpr char SKIN_PANTS_PATH[] =
        "assets/img/Characters/StardewValley/StardewValley_Character_Pants.png";
constexpr char SKIN_SHIRTS_PATH[] =
        "assets/img/Characters/StardewValley/StardewValley_Character_Shirts.png";
constexpr char SKIN_ACCESSORIES_PATH[] =
        "assets/img/Characters/StardewValley/StardewValley_Character_Accessories.png";
constexpr char SKIN_HAIR_PATH[] =
        "assets/img/Characters/StardewValley/StardewValley_Character_Hairstyles.png";
constexpr char SKIN_HATS_PATH[] =
        "assets/img/Characters/StardewValley/StardewValley_Character_Hats.png";
constexpr int SKIN_BODY_BLOCK_W = 288;  // cada tono de piel ocupa un bloque de 288x672
constexpr int SKIN_BODY_BLOCK_H = 672;
constexpr int SKIN_BODY_COLS = 4;
constexpr int SKIN_PANTS_BLOCK_W = 192;  // cada pantalon ocupa un bloque de 192x672
constexpr int SKIN_PANTS_BLOCK_H = 672;
constexpr int SKIN_PANTS_COLS = 10;
constexpr int SKIN_SHIRT_COLS = 16;
constexpr int SKIN_ACCESSORY_COLS = 8;
constexpr int SKIN_HAIR_COLS = 8;
constexpr int SKIN_HAT_COLS = 12;

// Loot del piso: el sprite del item, achicado
constexpr int LOOT_DRAW_SIZE = 16;

// Ruta de la fuente
constexpr char CHAT_FONT_PATH[] = "assets/fonts/PixelifySans.ttf";
constexpr char CLOCK_FONT_PATH[] = "assets/fonts/chat_font.ttf";

// Ruta del fondo
constexpr char BACKGROUND_PATH[] = "assets/img/map/map.jpg";

// Calculo recorte de movimiento de jugador
constexpr uint16_t WINDOW_WIDTH_PIXELS = 1200;
constexpr uint16_t WINDOW_HEIGHT_PIXELS = 720;
constexpr uint16_t TILE_SIZE_PIXELS = 32;
constexpr uint16_t SPRITE_WIDTH_PIXELS = SPRITE_DRAW_WIDTH;
constexpr uint16_t SPRITE_HEIGHT_PIXELS = SPRITE_DRAW_HEIGHT;
constexpr uint16_t SPRITE_OFFSET_Y_PIXELS = SPRITE_DRAW_OFFSET_Y;

// Direcciones de movimiento
constexpr int DOWN_MOVEMENT = 0;
constexpr int RIGHT_MOVEMENT = 1;
constexpr int UP_MOVEMENT = 2;
constexpr int LEFT_MOVEMENT = 3;

// Direcciones de movimiento STRING
constexpr char DOWN_MOVEMENT_STR[] = "down";
constexpr char RIGHT_MOVEMENT_STR[] = "right";
constexpr char UP_MOVEMENT_STR[] = "up";
constexpr char LEFT_MOVEMENT_STR[] = "left";

// Calculos para la camara
constexpr float CAMERA_ZOOM = 1.15f;
constexpr float CAMERA_ZOOM_BASE = 1.00f;
constexpr int LOGICAL_WIDTH = WINDOW_WIDTH / CAMERA_ZOOM;
constexpr int LOGICAL_HEIGHT = WINDOW_HEIGHT / CAMERA_ZOOM;
constexpr int DAY_START_MINUTE = 6 * 60;
constexpr int SUNSET_START_MINUTE = 18 * 60;
constexpr int NIGHT_START_MINUTE = 20 * 60;
constexpr Uint8 NIGHT_FILTER_ALPHA = 120;
constexpr SDL_Color NIGHT_FILTER_COLOR = {10, 15, 35, NIGHT_FILTER_ALPHA};

// Ruta de la barras
constexpr char EMPTY_BARS[] = "assets/img/Health/empty_bars.png";
constexpr char BARS[] = "assets/img/Health/bars.png";

// Tamaño de la barra de vida
constexpr int BAR_WIDTH = 64;
constexpr int BAR_HEIGHT = 148;
constexpr int BAR_PADDING = 20;
constexpr int FRAME_X = WINDOW_WIDTH - BAR_WIDTH - BAR_PADDING;
constexpr int FRAME_Y = WINDOW_HEIGHT - BAR_HEIGHT - BAR_PADDING;
constexpr int BAR_POS_X = WINDOW_WIDTH - BAR_WIDTH - BAR_PADDING;
constexpr int BAR_POS_Y = WINDOW_HEIGHT - BAR_HEIGHT - BAR_PADDING;

// Recorte para la barra de energia (la de la derecha, con la "E")
constexpr int SOURCE_X_ENERGY = 29;
constexpr int SOURCE_Y_ENERGY = 22;
constexpr int SOURCE_WIDTH_ENERGY = 11;
constexpr int SOURCE_HEIGHT_ENERGY = 94;
constexpr int FRAME_SOURCE_WIDTH_ENERGY = 43;
constexpr int FRAME_SOURCE_HEIGHT_ENERGY = 119;

// Recorte para la barra de vida (la de la izquierda, con la "H")
constexpr int SOURCE_X_HP = 6;
constexpr int SOURCE_Y_HP = 49;
constexpr int SOURCE_WIDTH_HP = 12;
constexpr int SOURCE_HEIGHT_HP = 67;
constexpr int FRAME_SOURCE_WIDTH_HP = 43;
constexpr int FRAME_SOURCE_HEIGHT_HP = 119;

// Recorte para la cama
constexpr char FURNITURE_PATH[] = "assets/img/Farm/Environment/Tilesets_Furniture.png";
constexpr int BED_SRC_X = 87;
constexpr int BED_SRC_Y = 8;
constexpr int BED_SRC_W = 18;
constexpr int BED_SRC_H = 34;

// Recortes de los muebles de decoracion en Tilesets_Furniture.png (x, y, ancho, alto)
constexpr int TABLE_SRC[] = {0, 569, 32, 39};
constexpr int CHAIR_SRC[] = {0, 0, 16, 32};
constexpr int LAMP_SRC[] = {50, 733, 13, 34};
constexpr int PLANT_SRC[] = {0, 688, 15, 32};
constexpr int RUG_SRC[] = {176, 720, 48, 32};
constexpr int SOFA_SRC[] = {0, 208, 48, 32};
constexpr int BOOKSHELF_SRC[] = {80, 640, 32, 48};
constexpr int ARMCHAIR_SRC[] = {0, 144, 32, 32};
constexpr int FURNITURE_SELECTED_COLOR[] = {255, 220, 80};

// Ruta del reloj
constexpr char CLOCK_HAND[] = "assets/img/Clock/hand.png";
constexpr char CLOCK[] = "assets/img/Clock/clock_base.png";

// Recorte para el reloj
constexpr int CLOCK_WIDTH = 212;
constexpr int CLOCK_HEIGHT = 175;
constexpr int CLOCK_PADDING = 20;
constexpr int POS_X_CLOCK = WINDOW_WIDTH - CLOCK_WIDTH - CLOCK_PADDING;
constexpr int POS_Y_CLOCK = CLOCK_PADDING;

// Recorte para el texto del reloj
constexpr char AM_STR[] = "am";
constexpr char PM_STR[] = "pm";
constexpr SDL_Color TEXT_COLOR_CLOCK = {67, 34, 25, 255};
constexpr int CLOCK_FONT_SIZE = 13;
constexpr int CLOCK_TEXT_OFFSET_X = 82;
constexpr int CLOCK_DAY_TEXT_OFFSET_Y = 15;
constexpr int CLOCK_TIME_TEXT_OFFSET_Y = 85;
constexpr const char* WEEKDAYS[] = {"Mon.", "Tue.", "Wed.", "Thu.", "Fri.", "Sat.", "Sun."};

// Recorte para el oro del jugador
constexpr int CLOCK_GOLD_SLOTS = 9;
constexpr int CLOCK_GOLD_FIRST_SLOT_X = 31;
constexpr int CLOCK_GOLD_SLOT_WIDTH = 18;
constexpr int CLOCK_GOLD_TEXT_OFFSET_Y = 142;

// Recorte para la aguja del reloj
constexpr int HAND_WIDTH = 40;
constexpr int HAND_HEIGHT = 40;
constexpr int POS_X_HAND_CLOCK = 998;
constexpr int POS_Y_HAND_CLOCK = 40;

// Recorte para el chat
constexpr int CHAT_FONT_SIZE = 20;
constexpr int POS_X_CHAT = 20;
constexpr int POS_Y_CHAT = WINDOW_HEIGHT - 20;
constexpr int CHAT_LINE_GAP = 4;  // separacion entre el mensaje y el borrador
constexpr int CHAT_PANEL_MAX_HEIGHT = 250;
constexpr int CHAT_PANEL_WIDTH = 360;
constexpr int CHAT_PANEL_PADDING = 10;
constexpr int CHAT_PANEL_BORDER = 3;
constexpr int CHAT_TEXT_WIDTH = CHAT_PANEL_WIDTH - 2 * CHAT_PANEL_PADDING;
constexpr size_t CHAT_HISTORY_SIZE = 7;
constexpr size_t CHAT_VISIBLE_LINES = 5;
constexpr int CHAT_VISIBLE_MS = 8000;
constexpr int CHAT_FADE_MS = 1500;
constexpr SDL_Color CHAT_PANEL_COLOUR = {20, 15, 10, 120};
constexpr SDL_Color CHAT_BORDER_COLOUR = {0, 0, 0, 90};
constexpr SDL_Color CHAT_TEXT_COLOUR = {255, 250, 235, 255};
constexpr SDL_Color CHAT_SENDER_COLOUR = {140, 205, 255, 255};
constexpr SDL_Color CHAT_OWN_SENDER_COLOUR = {150, 230, 160, 255};
constexpr SDL_Color CHAT_PRIVATE_COLOUR = {245, 160, 230, 255};
constexpr SDL_Color CHAT_SYSTEM_COLOUR = {255, 220, 120, 255};
constexpr SDL_Color CHAT_DRAFT_COLOUR = {255, 255, 255, 255};

// Ventana de interacción con comerciantes
constexpr int MERCHANT_DIALOG_X = 170;
constexpr int MERCHANT_DIALOG_Y = 150;
constexpr int MERCHANT_DIALOG_WIDTH = 890;
constexpr int MERCHANT_DIALOG_HEIGHT = 360;
constexpr int MERCHANT_DIALOG_PADDING = 24;
constexpr int MERCHANT_DIALOG_LINE_HEIGHT = 28;
constexpr int MERCHANT_CATALOG_Y = MERCHANT_DIALOG_Y + MERCHANT_DIALOG_HEIGHT + 8;
constexpr int MERCHANT_SUBCATALOG_HEIGHT = 124;
constexpr int MERCHANT_CATALOG_PADDING = 12;
constexpr int MERCHANT_CATALOG_TITLE_WIDTH = 96;
constexpr int MERCHANT_CATALOG_ROW_HEIGHT = 32;
constexpr int MERCHANT_CATALOG_ENTRY_GAP = 28;
constexpr int MERCHANT_CATALOG_ICON_SIZE = 28;
constexpr int MERCHANT_CATALOG_COIN_SIZE = 18;
constexpr int MERCHANT_CATALOG_GAP = 6;
constexpr char MERCHANT_CATALOG_SELLS_TITLE[] = "Vendo:";
constexpr char MERCHANT_CATALOG_BUYS_TITLE[] = "Compro:";
constexpr char CATALOG_BUY_COMMAND[] = "/comprar";
constexpr char CATALOG_SELL_COMMAND[] = "/vender";
constexpr char PATH_COIN[] = "assets/img/Caverns/items and trap_animation/coin/coin_1.png";
constexpr int MERCHANT_DIALOG_COMMAND_X = MERCHANT_DIALOG_X + MERCHANT_DIALOG_PADDING;
constexpr int MERCHANT_DIALOG_COMMAND_Y = MERCHANT_DIALOG_Y + 150;
constexpr int MERCHANT_DIALOG_COMMAND_WIDTH = 470;
constexpr int MERCHANT_DIALOG_COMMAND_HEIGHT = 38;
constexpr int MERCHANT_DIALOG_COMMAND_GAP = 12;
constexpr SDL_Color TITLE_COLOR = {255, 222, 150, 255};
constexpr SDL_Color TEXT_COLOR = {255, 255, 255, 255};

// Ruta del cursor
constexpr char NORMAL_CURSOR_PATH[] = "assets/img/Cursor/normal.png";
constexpr int NORMAL_CURSOR_HOT_X = 0;
constexpr int NORMAL_CURSOR_HOT_Y = 0;
constexpr char HAND_CURSOR_PATH[] = "assets/img/Cursor/hand.png";
constexpr int HAND_CURSOR_HOT_X = 5;
constexpr int HAND_CURSOR_HOT_Y = 0;

// Recorte para la barra de inventario
constexpr char INVENTORY_BAR[] = "assets/img/Inventory/inventory_bar.png";
constexpr char CHEST_INVENTORY[] = "assets/img/Inventory/chest_inventory.png";
constexpr int INVENTORY_BAR_WIDTH = 400;
constexpr int INVENTORY_BAR_HEIGHT = 50;
constexpr int INVENTORY_BAR_PADDING = 20;
constexpr int POS_X_INVENTORY_BAR = (WINDOW_WIDTH - INVENTORY_BAR_WIDTH) / 2;
constexpr int POS_Y_INVENTORY_BAR = WINDOW_HEIGHT - INVENTORY_BAR_HEIGHT - INVENTORY_BAR_PADDING;
constexpr size_t INVENTORY_SLOT_COUNT = 9;
constexpr int INVENTORY_SLOT_SIZE = 40;
constexpr int INVENTORY_ITEM_SIZE = 25;
constexpr int INVENTORY_PADDING_X = 21;
constexpr int INVENTORY_PADDING_Y = 13;
constexpr int SLOT_Y = POS_Y_INVENTORY_BAR + INVENTORY_PADDING_Y - 7;
constexpr int SLOT_SIZE = INVENTORY_SLOT_SIZE + 3;
constexpr int BORDER_WIDTH = 3;
constexpr int INVENTORY_QUANTITY_SIZE = 20;

// Recorte para la ventana de cofre
constexpr int CHEST_PANEL_WIDTH = 1010;
constexpr int CHEST_PANEL_HEIGHT = 402;
constexpr int CHEST_PANEL_X = WINDOW_WIDTH / 2 - CHEST_PANEL_WIDTH / 2;
constexpr int CHEST_PANEL_Y = WINDOW_HEIGHT / 2 - CHEST_PANEL_HEIGHT / 2 + 40;
constexpr size_t CHEST_SLOT_COUNT = 30;
constexpr size_t CHEST_COLUMNS = 10;
constexpr int CHEST_SLOT_X = CHEST_PANEL_X + 49;
constexpr int CHEST_SLOT_Y = CHEST_PANEL_Y + 75;
constexpr int CHEST_SLOT_STEP_X = 91;
constexpr int CHEST_SLOT_STEP_Y = 100;
constexpr int CHEST_SLOT_WIDTH = 86;
constexpr int CHEST_SLOT_HEIGHT = 86;
constexpr int CHEST_ITEM_SIZE = 42;

// Cantidad de vida de cada enemigo
constexpr int ORC_HP = 60;
constexpr int VAMPIRE_FEMALE_HP = 80;
constexpr int VAMPIRE_MALE_HP = 100;
constexpr int SKELETON_HP = 40;
constexpr int SKELETON_SKULL_HP = 40;

// Proporciones para la barra de vida del enemigo
constexpr float ENEMY_HEALTH_BAR_GREEN_RATIO = 0.75f;
constexpr float ENEMY_HEALTH_BAR_YELLOW_RATIO = 0.50f;
constexpr float ENEMY_HEALTH_BAR_ORANGE_RATIO = 0.25f;

// Colores para la barra de vida del enemigo
constexpr SDL_Color ENEMY_HEALTH_BAR_GREEN = {50, 190, 60, 255};
constexpr SDL_Color ENEMY_HEALTH_BAR_YELLOW = {245, 215, 45, 255};
constexpr SDL_Color ENEMY_HEALTH_BAR_ORANGE = {245, 145, 35, 255};
constexpr SDL_Color ENEMY_HEALTH_BAR_RED = {220, 45, 40, 255};

// Mobs: se dibuja el primer cuadro de su hoja al doble de tamano, como el jugador.
constexpr int ENEMY_DRAW_SCALE = 3;
constexpr int ENEMY_FRAME_MS = 120;
constexpr char FLAME_SPRITE_PATH[] = "assets/img/Caverns/Enemies/Skull/fire/fire_skull.png";
constexpr int FLAME_DRAW_SIZE = 24;
constexpr int FLAME_FLICKER_MS = 90;
constexpr int FLAME_PULSE_PX = 4;
constexpr Uint8 GREEN_FLAME_TINT_RED = 90;
constexpr Uint8 GREEN_FLAME_TINT_BLUE = 90;
constexpr char MAP_TRAP_PREFIX[] = "trap_";
constexpr char PATH_SPIKES_IDLE[] = "assets/img/Caverns/items and trap_animation/peaks/peaks_3.png";
constexpr char PATH_SPIKES_ACTIVE[] =
        "assets/img/Caverns/items and trap_animation/peaks/peaks_1.png";
constexpr char PATH_FLAMETHROWER_VERTICAL[] =
        "assets/img/Caverns/items and trap_animation/flamethrower/flamethrower_1_";
constexpr char PATH_FLAMETHROWER_HORIZONTAL[] =
        "assets/img/Caverns/items and trap_animation/flamethrower/flamethrower_2_";
constexpr char VAMPIRE_DEATH_PATH[] =
        "assets/img/Caverns/Enemies/Vampire/enemies-vampire_death.png";
constexpr int FLAMETHROWER_IDLE_FRAME = 4;
constexpr int FLAMETHROWER_FIRST_FIRE_FRAME = 1;
constexpr int FLAMETHROWER_FIRE_FRAMES = 2;
constexpr int FLAMETHROWER_FRAME_MS = 120;
constexpr int VAMPIRE_DEATH_FRAME_SIZE = 32;
constexpr int VAMPIRE_DEATH_FRAME_LAST_X = 416;
constexpr int VAMPIRE_DEATH_DRAW_SCALE = 2;
constexpr int ENEMY_HEALTH_BAR_WIDTH = 42;
constexpr int ENEMY_HEALTH_BAR_HEIGHT = 5;
constexpr int ENEMY_HEALTH_BAR_OFFSET = 7;
constexpr int PLAYER_NAME_FONT_SIZE = 13;
constexpr int PLAYER_NAME_PADDING_X = 5;
constexpr int PLAYER_NAME_PADDING_Y = 2;
constexpr int PLAYER_NAME_OFFSET_Y = 6;
constexpr SDL_Color PLAYER_NAME_COLOR = {255, 245, 210, 255};
constexpr SDL_Color PLAYER_NAME_BACKGROUND = {25, 20, 18, 210};
constexpr int ORC_DEATH_FRAME_SIZE = 32;
constexpr int ORC_DEATH_FRAME_LAST_X = 335;
constexpr int ORC_DEATH_DRAW_SCALE = 2;

// Rutas de los items
constexpr char PATH_TOOL[] = "assets/img/Tools/item_";
constexpr char PATH_BED[] = "assets/img/Farm/Environment/Interior.png";
constexpr char PATH_CHEST[] = "assets/img/Misc/chest.png";
constexpr char PATH_CROPS[] = "assets/img/Farm/Crops/Spring Crops.png";
constexpr int CROP_SPRITE_WIDTH = 16;
constexpr int CROP_SPRITE_HEIGHT = 32;
constexpr int CROP_GROWTH_COLUMNS = 7;
constexpr int CROP_HARVEST_X = CROP_GROWTH_COLUMNS * CROP_SPRITE_WIDTH;
constexpr int CROP_HARVEST_FRUIT_X = CROP_HARVEST_X + CROP_SPRITE_WIDTH;
constexpr int CROP_STAGE_SPROUT_X = 0;
constexpr int CROP_STAGE_GROWING_X = 3 * CROP_SPRITE_WIDTH;
constexpr int CROP_STAGE_MATURE_X = 5 * CROP_SPRITE_WIDTH;
constexpr int CROP_STAGE_MATURE_POTATO_X = 6 * CROP_SPRITE_WIDTH;
constexpr char PATH_COAL[] = "assets/img/Caverns/Mining/coal.png";
constexpr char PATH_LAPISLAZULI[] = "assets/img/Caverns/Mining/lapisalazuli.png";
constexpr char PATH_GOLD[] = "assets/img/Caverns/Mining/gold.png";
constexpr char PATH_SILVER[] = "assets/img/Caverns/Mining/iron.png";
constexpr char PATH_MILK[] = "assets/img/Farm/Animals/milk.png";
constexpr char PATH_EGG[] = "assets/img/Farm/Animals/egg.png";
constexpr char PATH_COW[] = "assets/img/Farm/Animals/Female Cow Brown.png";
constexpr char PATH_CHICKEN[] = "assets/img/Farm/Animals/Chicken Blonde Green.png";
constexpr int COW_FRAME_SIZE = 32;
constexpr int CHICKEN_FRAME_SIZE = 16;
constexpr int COW_ICON_SRC[] = {3, 10, 22, 22};
constexpr int CHICKEN_ICON_SRC[] = {0, 0, 16, 16};
constexpr int ANIMAL_DRAW_SCALE = 2;  // gallinas
constexpr int COW_DRAW_SCALE = 3;     // mas o menos del alto del jugador
constexpr int ANIMAL_FRAMES = 4;
constexpr int ANIMAL_FRAME_MS = 160;
constexpr int COW_SPRITE_TOP_MARGIN = 11;
constexpr int MILK_BUBBLE_ICON_SIZE = 16;
constexpr int MILK_BUBBLE_PADDING = 3;
constexpr int MILK_BUBBLE_BORDER = 2;
constexpr int MILK_BUBBLE_TAIL_SIZE = 4;
constexpr int MILK_BUBBLE_GAP = 2;
constexpr SDL_Color MILK_BUBBLE_FILL_COLOUR = {255, 255, 255, 255};
constexpr SDL_Color MILK_BUBBLE_BORDER_COLOUR = {70, 45, 30, 255};

// Ventana de pausa
constexpr int MENU_DIALOG_X = MERCHANT_DIALOG_X;
constexpr int MENU_DIALOG_Y = MERCHANT_DIALOG_Y;
constexpr int MENU_DIALOG_WIDTH = MERCHANT_DIALOG_WIDTH;
constexpr int MENU_DIALOG_HEIGHT = MERCHANT_DIALOG_HEIGHT;
constexpr int MENU_OPTION_WIDTH = 500;
constexpr int MENU_OPTION_HEIGHT = 32;
constexpr int MENU_OPTION_X = MENU_DIALOG_X + (MENU_DIALOG_WIDTH - MENU_OPTION_WIDTH) / 2;
constexpr int MENU_OPTION_Y = MENU_DIALOG_Y + 105;
constexpr int MENU_OPTION_GAP = 6;
constexpr int CODE_PADDING = 315;
constexpr char RETURN_GAME[] = "Reanudar juego";
constexpr char MAKE_MULTIPLAYER[] = "Hacer multijugador";
constexpr char BACK_TO_LOBBY[] = "Volver al lobby";
constexpr char EXIT_GAME[] = "Salir al escritorio";
constexpr char SOUND_SETTINGS[] = "Sonido";
constexpr char CONFIGURATION[] = "Configuracion";
constexpr int PAUSE_PADDING = 24;
constexpr int PAUSE_SIZE = 26;
constexpr int PAUSE_POS_Y = MENU_DIALOG_Y + PAUSE_PADDING;
constexpr char MULTIPLAYER_CODE[] = "Codigo multiplayer: ";
constexpr int SOUND_ROW_X = MENU_DIALOG_X + 100;
constexpr int SOUND_ROW_Y = MENU_DIALOG_Y + 67;
constexpr int SOUND_ROW_GAP = 43;
constexpr int SOUND_BUTTON_WIDTH = 44;
constexpr int SOUND_BUTTON_HEIGHT = 34;
constexpr int SOUND_MINUS_X = MENU_DIALOG_X + 610;
constexpr int SOUND_PLUS_X = MENU_DIALOG_X + 680;
constexpr int SOUND_BACK_Y = MENU_DIALOG_Y + 290;
constexpr int SOUND_ROWS = 5;
constexpr int VOLUME_STEP = 5;
constexpr int DEFAULT_VOLUME = 20;
constexpr int MAX_VOLUME = 100;

// Recorte para los regalos
constexpr int BUTTON_Y = MERCHANT_DIALOG_Y + 260;
constexpr int BUTTON_WIDTH = 220;
constexpr int BUTTON_HEIGHT = MERCHANT_DIALOG_COMMAND_HEIGHT;
constexpr int BUTTON_GAP = 20;
constexpr int BUTTON_X =
        MERCHANT_DIALOG_X + (MERCHANT_DIALOG_WIDTH - 2 * BUTTON_WIDTH - BUTTON_GAP) / 2;
constexpr int INFO_OFFER = MERCHANT_DIALOG_X + MERCHANT_DIALOG_PADDING;
constexpr char ACCEPT_GIFT_STR[] = "[S] Aceptar";
constexpr char REJECT_GIFT_STR[] = "[N] Rechazar";

// Recorte para minerales
constexpr char PATH_ORE_ROCKS[] = "assets/img/Caverns/Mining/ore.png";
constexpr int ORE_ROW_HEIGHT = 32;
constexpr int ORE_FIRST_ROW_Y = 2;
constexpr RockFrame FRAMES[] = {{4, 0, 26, 25}, {37, 3, 24, 22}, {72, 9, 18, 16}};

// Recorte para la pantalla de endgame
constexpr char PAPER_PATH[] = "assets/img/map/map_paper.png";
constexpr int PANEL_MARGIN_ENDGAME = 40;
constexpr int PANEL_PADDING_ENDGAME = 60;
constexpr int LINE_GAP_ENDGAME = 6;
constexpr SDL_Color TEXT_COLOR_ENDGAME = {74, 29, 13, 255};
constexpr SDL_Color DONE_COLOR = {46, 125, 50, 255};


// Recorte para la pantalla del centro comunitario
constexpr int PANEL_MARGIN_BUNDLES = 40;
constexpr int PANEL_PADDING_BUNDLES = 56;
constexpr int TITLE_FONT_SIZE = 28;
constexpr int NAME_FONT_SIZE = 20;
constexpr int TEXT_FONT_SIZE = 15;
constexpr int TITLE_GAP = 14;
constexpr int BUNDLE_GAP = 100;
constexpr int LINE_GAP_BUNDLES = 4;
constexpr int STATUS_GAP = 12;
constexpr int ICON_SIZE = 32;
constexpr int ICON_MAX_UPSCALE = 2;
constexpr int ICON_GAP = 8;
constexpr int ENTRY_COLUMNS = 4;
constexpr int BAR_GAP = 2;
constexpr int BAR_HEIGHT_BUNDLES = 5;
constexpr uint16_t SINGLE_STEP = 1;
constexpr SDL_Color SHADE_COLOR = {0, 0, 0, 160};
constexpr SDL_Color TEXT_COLOR_BUNDLES = {74, 29, 13, 255};
constexpr SDL_Color NOTE_COLOR = {180, 90, 20, 255};
constexpr SDL_Color BAR_BACKGROUND_COLOR = {120, 90, 60, 255};
constexpr SDL_Color BAR_FILL_COLOR = {90, 170, 70, 255};
const std::string TITLE = "Progreso";
const std::string COMPLETED_TEXT = "Completo";
const std::string REWARD_PREFIX = "Premio: ";
const std::string COUNT_SEPARATOR = "/";
const std::string FOOTER =
        "[F] Donar ítem seleccionado   [G] Donar oro   [I] Empezar pelea   [R] Reclamar   "
        "[C] Cerrar";

// Recorte para el mapa
constexpr int PANEL_MARGIN = 40;
constexpr int PANEL_PADDING = 60;
constexpr int TITLE_HEIGHT = 80;
constexpr int FOOTER_HEIGHT = 100;
constexpr int ZONE_GAP = 24;
constexpr int FONT_SIZE = 16;
constexpr int FACE_SCALE = 2;   // el sprite de 16x32 se dibuja a 32x64
constexpr int FACE_BOX_W = 40;  // zona de la cara (lo que queda afuera se recorta)
constexpr int FACE_BOX_H = 42;
constexpr int FACE_TOP =
        6;  // cuanto baja el sprite dentro del marco: entra el sombrero y corta en el cuello
constexpr Uint8 TILE_ALPHA = 170;

constexpr SDL_Color TEXT = {74, 29, 13, 255};
constexpr SDL_Color LABEL_BACKGROUND = {252, 233, 190, 220};  // pergamino claro, casi opaco
constexpr PointOfInterest POINTS_OF_INTEREST[] = {{CABIN, "Casa"},
                                                  {MARKET_BUILDING, "Mercado"},
                                                  {COMMUNITY_CENTER_BUILDING, "Centro comunitario"},
                                                  {MINE_ENTRANCE, "Mina"}};

// Ayudas de teclas y avisos
constexpr int HINT_MARGIN_Y = 10;
constexpr int HINT_BACKGROUND_PADDING = 6;
constexpr SDL_Color HINT_TEXT_COLOR = {255, 255, 255, 255};
constexpr SDL_Color HINT_BACKGROUND_COLOR = {0, 0, 0, 170};

constexpr char HINT_TALK_STR[] = "[Clic] Hablar";
constexpr char HINT_OPEN_CHEST_STR[] = "[Clic] Abrir cofre";
constexpr char HINT_OPEN_GOLD_CHEST_STR[] = "[E] Agarrar oro del cofre";
constexpr char HINT_SLEEP_STR[] = "[Q] Dormir";
constexpr char HINT_MILK_STR[] = "[Espacio] Ordeñar";
constexpr char HINT_GIFT_STR[] = "[Clic] Regalar el ítem seleccionado";
constexpr char HINT_WARP_STR[] = "[Clic] Usar la salida";
constexpr char HINT_COMMUNITY_CENTER_STR[] =
        "[C] Ver sets   [F] Donar ítem   [G] Donar oro   [I] Empezar pelea   [R] Reclamar";

const std::map<uint8_t, std::string> HINT_TEXTS = {
        {Protocol_constants::HINT_TALK, HINT_TALK_STR},
        {Protocol_constants::HINT_OPEN_CHEST, HINT_OPEN_CHEST_STR},
        {Protocol_constants::HINT_OPEN_GOLD_CHEST, HINT_OPEN_GOLD_CHEST_STR},
        {Protocol_constants::HINT_SLEEP, HINT_SLEEP_STR},
        {Protocol_constants::HINT_MILK, HINT_MILK_STR},
        {Protocol_constants::HINT_GIFT, HINT_GIFT_STR},
        {Protocol_constants::HINT_COMMUNITY_CENTER, HINT_COMMUNITY_CENTER_STR},
        {Protocol_constants::HINT_WARP, HINT_WARP_STR},
};
constexpr char UNCONSCIOUS_NOTICE[] = "Te desmayaste: esperá al día siguiente";

}  // namespace SDL_Constants

#endif  // SDL_CONSTANTS_H
