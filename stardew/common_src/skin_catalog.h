//
// Created by lorenzopuchetta on 9/11/26.
//

#ifndef STARDEW_VALLEY_SKIN_CATALOG_H
#define STARDEW_VALLEY_SKIN_CATALOG_H


#include <array>
#include <cstddef>
#include <cstdint>

// Catalogo de la skin del jugador: que opciones hay de cada capa (cuerpo, pantalon, remera,
// accesorio, pelo y sombrero), como se ubican en las hojas y con que colores se tiñen.
namespace SkinCatalog {

struct BodyOption {
    int x;
    int y;
    bool female;
};
struct PantsOption {
    int index;
    bool tintable;
};


constexpr std::array<BodyOption, 2> BODIES = {{{0, 0, false}, {0, 672, true}}};

constexpr std::array<PantsOption, 8> PANTS = {{{0, true},
                                               {1, true},
                                               {2, true},
                                               {3, true},
                                               {4, true},
                                               {5, false},
                                               {6, false},
                                               {7, false}}};

constexpr std::array<uint16_t, 32> SHIRTS = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10,
                                             11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
                                             22, 23, 24, 25, 26, 27, 28, 29, 30, 31};

constexpr std::array<uint16_t, 24> HAIRS = {0,  1,  2,  3,  4,  6,  8,  9,  10, 11, 12, 13,
                                            14, 15, 16, 17, 18, 21, 25, 30, 33, 49, 53, 66};

constexpr std::array<uint16_t, 18> HATS = {0,  1,  2,  3,  4,  15, 17, 19, 27,
                                           34, 47, 53, 54, 55, 61, 63, 73, 79};

constexpr std::array<uint16_t, 14> ACCESSORIES = {0, 1, 2, 4, 5, 19, 20, 6, 8, 10, 13, 15, 17, 24};

// Opcion `id` de una lista del catalogo; si se pasa de rango, la primera.
template <typename T, size_t N>
constexpr const T& pick(const std::array<T, N>& options, uint16_t id) {
    return options[id < N ? id : 0];
}

constexpr bool accessory_uses_hair_color(uint16_t index) {
    return index <= 5 || index == 11 || (index >= 19 && index <= 21);
}

constexpr int SHIRT_X = 4, SHIRT_Y = 14;
constexpr int ACCESSORY_Y = 2;
constexpr int HAT_X = -2, HAT_Y = -4;
constexpr int ARMS_DX = 96;
constexpr int FEMALE_DY = 1;

// Geometria de las hojas (en pixeles de la hoja)
constexpr int PANTS_COLS = 10, PANTS_BLOCK_W = 192, PANTS_BLOCK_H = 688;
constexpr int SHIRT_COLS = 16, SHIRT_BLOCK_H = 32;  // cada remera: 8x8 por direccion
constexpr int ACCESSORY_COLS = 8, ACCESSORY_BLOCK_H = 32;
constexpr int HAIR_COLS = 16, HAIR_BLOCK_H = 96;
constexpr int HAT_COLS = 12, HAT_BLOCK_H = 80;

// Las mangas vienen pintadas en los brazos de "Farmer Base" con estos 3 rojos comodin; se
// reemplazan por los colores de la remera (filas 2 a 4 de su primera columna).
constexpr uint8_t SLEEVE_COLORS[3][3] = {{142, 31, 12}, {112, 23, 24}, {74, 12, 6}};
constexpr int SLEEVE_FIRST_ROW = 2;

constexpr uint8_t HAIR_COLOR[3] = {120, 70, 30};
constexpr uint8_t PANTS_COLOR[3] = {60, 90, 160};
}  // namespace SkinCatalog

#endif  // STARDEW_VALLEY_SKIN_CATALOG_H
