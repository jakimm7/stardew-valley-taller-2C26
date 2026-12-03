#ifndef __COW_H__
#define __COW_H__

#include "../animal.h"

// Da leche cada cow_days_per_product dias; hay que ordenarla (Espacio mirandola).
class Cow: public Animal {
public:
    Cow(uint16_t id, uint16_t x, uint16_t y);

    uint16_t product_item() const override;
    uint16_t days_per_product(const AnimalsConfig& cfg) const override;
    bool needs_care() const override;
};

#endif
