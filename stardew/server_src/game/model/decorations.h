#ifndef DECORATIONS_H
#define DECORATIONS_H

#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include "../../config/house_config.h"
#include "furniture/decoration.h"

struct FurnitureSave;

// Los muebles de decoracion colocados en el mundo. No valida donde se ponen: eso lo decide
// GameWorld segun la zona (camas en la casa, tierra arada y cofres en la granja).
class Decorations {
private:
    std::map<uint16_t, FurnitureSize> sizes;
    std::vector<Decoration> placed;
    uint16_t next_id = 0;

public:
    explicit Decorations(const std::map<uint16_t, FurnitureSize>& sizes);

    bool is_furniture(uint16_t item_type) const;
    // Tamaño en baldosas. Solo para items que son muebles.
    FurnitureSize size_of(uint16_t item_type) const;

    // Hay algun mueble de la zona en el rectangulo (px)? `ignore` no cuenta (el que se mueve).
    bool overlaps(uint8_t zone, int x, int y, int w, int h,
                  std::optional<uint16_t> ignore = std::nullopt) const;
    bool blocks_walking(uint8_t zone, int x, int y, int w, int h) const;
    void add(uint8_t zone, uint16_t item_type, uint16_t x, uint16_t y);
    Decoration* find(uint16_t id);
    // Lo saca del mundo y devuelve que item era.
    std::optional<uint16_t> remove(uint16_t id);

    std::vector<EntityDTO> to_entity_dtos(uint8_t zone) const;
    std::vector<FurnitureSave> to_save() const;
    void load(const std::vector<FurnitureSave>& saved);
};

#endif
