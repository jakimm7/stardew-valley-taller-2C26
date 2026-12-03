#ifndef __CHICKEN_H__
#define __CHICKEN_H__

#include "../animal.h"

// Pone un huevo cada chicken_days_per_product dias, sin que el jugador haga nada:
// el huevo aparece en el piso de la granja, al lado de la gallina.
class Chicken: public Animal {
public:
    Chicken(uint16_t id, uint16_t x, uint16_t y);

    uint16_t product_item() const override;
    uint16_t days_per_product(const AnimalsConfig& cfg) const override;
    bool needs_care() const override;
};

#endif
