#ifndef GAME_SAVER_H
#define GAME_SAVER_H

#include <cstdint>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include "../../common_src/dtos.h"

struct PlayerSave {
    std::string name;
    std::vector<SkinLayerDTO> skin;
    uint16_t hp;
    uint16_t energy;
    uint16_t gold;
    std::vector<InventorySlotDTO> inventory;
};

struct LootSave {
    uint8_t zone;
    uint16_t x, y;
    uint16_t item_type;
    uint8_t quality;
    uint8_t quantity;
};

struct TileSave {
    uint16_t x;
    uint16_t y;
    uint16_t seed = 0;        // semilla plantada; ITEM_NONE (0) si la tierra esta vacia
    uint16_t days_grown = 0;  // dias que ya crecio
    bool watered = false;     // si se rego al menos una vez hoy
    uint16_t days_dry = 0;    // dias seguidos sin regar (va al final del archivo)
    bool withered = false;    // si se reseco (va al final del archivo)
    // Para la calidad al cosechar (tambien al final del archivo)
    uint16_t watered_at = 0;  // solo para leer saves viejos (antes del riego por ventanas)
    uint32_t water_delay_total = 0;     // suma de los retrasos del riego (min)
    uint16_t days_needing_water = 0;    // dias que pidio agua
    uint16_t days_waiting_harvest = 0;  // dias que espero maduro sin cosecharse
    // Riegos de hoy por ventana (tambien al final del archivo)
    uint8_t waterings_today = 0;    // en cuantas ventanas de hoy se rego
    int8_t last_watered_window = -1;  // ultima ventana de hoy en la que se rego (-1: ninguna)
};

// Cofre colocado en la granja con lo que tiene adentro (un elemento por slot, vacios incluidos).
struct ChestSave {
    uint16_t x;
    uint16_t y;
    std::vector<InventorySlotDTO> items;
};

// Animal de la granja: que es, donde esta y como va su producto.
struct AnimalSave {
    uint8_t kind;
    uint16_t x;
    uint16_t y;
    uint16_t days_since_product;
    bool product_ready;
};

// Mueble de decoracion colocado en la casa o la granja (posicion en px).
struct FurnitureSave {
    uint8_t zone;
    uint16_t item_type;
    uint16_t x;
    uint16_t y;
};

// Donde dejo su cama cada jugador, si la movio (posicion en px).
struct BedSave {
    std::string player_name;
    uint16_t x;
    uint16_t y;
};

struct WorldSave {
    uint16_t day;
    std::vector<PlayerSave> players;
    std::vector<TileSave> tilled_tiles;
    std::vector<LootSave> loot;
    std::vector<ChestSave> chests;
    std::vector<AnimalSave> animals;
    std::vector<FurnitureSave> furniture;
    std::vector<BedSave> beds;
};

struct SaveHeader {
    std::string join_code;
    std::string name;
    std::string map_file;
    bool multiplayer;
};

constexpr char SAVES_DIR[] = "saves";
constexpr char SAVE_EXTENSION[] = ".sav";

class GameSaver {
private:
    SaveHeader header;
    const std::string path;

    template <typename T>
    static void write_value(std::ofstream& out, T value) {
        out.write(reinterpret_cast<const char*>(&value), sizeof(T));
    }

    template <typename T>
    static T read_value(std::ifstream& in) {
        T value{};
        in.read(reinterpret_cast<char*>(&value), sizeof(T));
        return value;
    }

    static void write_string(std::ofstream& out, const std::string& str);
    static std::string read_string(std::ifstream& in);
    static SaveHeader read_header_from(std::ifstream& in);

public:
    explicit GameSaver(const SaveHeader& header);

    static std::string path_for(const std::string& join_code);
    static std::optional<SaveHeader> read_header(const std::string& path);

    void set_multiplayer(bool multiplayer);

    void save(const WorldSave& state);
    std::optional<WorldSave> load() const;
};

#endif
