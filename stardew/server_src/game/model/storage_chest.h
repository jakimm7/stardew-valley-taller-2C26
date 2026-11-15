#ifndef STORAGE_CHEST_H
#define STORAGE_CHEST_H

#include <cstdint>
#include <string>

#include "../../../common_src/dtos.h"

#include "inventory.h"

// Cofre colocado en la granja para guardar items. Tiene su propio inventario: los items del
// mismo tipo y calidad se apilan hasta MAX_STACK, como en el del jugador.
class StorageChest {
private:
    uint16_t id;
    uint16_t pos_x;
    uint16_t pos_y;
    Inventory inventory;

public:
    StorageChest(uint16_t id, uint16_t pos_x, uint16_t pos_y, size_t slots);

    uint16_t get_id() const;
    uint16_t get_x() const;
    uint16_t get_y() const;
    Inventory& get_inventory();
    const Inventory& get_inventory() const;

    // Si el jugador en (px, py) (su esquina superior izquierda, como viaja en el protocolo) esta
    // a `range` px o menos del cofre, en cada eje. Se mide desde sus pies hasta el centro del
    // cofre: es el mismo punto que usa facing_tile para elegir donde se coloca.
    bool is_near(uint16_t px, uint16_t py, uint16_t range) const;
    EntityDTO to_entity_dto() const;
};

// Mueve `quantity` unidades (0 = todo el slot) del slot `slot` de `from` a `to`, apilando donde
// se pueda. Si no se puede mover nada devuelve false y deja el motivo en `error`.
// Si en `to` entra solo una parte, mueve esa parte y el resto queda en `from`.
bool move_items(Inventory& from, size_t slot, Inventory& to, uint8_t quantity,
                const std::string& full_error, std::string& error);

#endif
