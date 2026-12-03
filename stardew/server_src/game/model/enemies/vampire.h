#ifndef __VAMPIRE_H__
#define __VAMPIRE_H__

#include <cstdint>

#include "../enemy.h"

class Vampire: public Enemy {
private:
    Vampire* partner;

protected:
    float frenzy_multiplier;
    bool frenzy;

    void on_death() override;

public:
    Vampire(uint16_t id, uint8_t kind, uint8_t zone, uint16_t x, uint16_t y,
            const EnemyStats& stats, float frenzy_multiplier);
    ~Vampire() override;

    Vampire(const Vampire&) = delete;
    Vampire& operator=(const Vampire&) = delete;

    bool can_revive() const override;
    void pair_with(Vampire& other);
    bool in_frenzy() const;
};

#endif
