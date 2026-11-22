#include "vampire.h"

Vampire::Vampire(uint16_t id, uint8_t kind, uint8_t zone, uint16_t x, uint16_t y,
                 const EnemyStats& stats, float frenzy_multiplier):
        Enemy(id, kind, zone, x, y, stats),
        partner(nullptr),
        frenzy_multiplier(frenzy_multiplier),
        frenzy(false) {}

Vampire::~Vampire() {
    if (partner)
        partner->partner = nullptr;
}

void Vampire::pair_with(Vampire& other) {
    partner = &other;
    other.partner = this;
    other.join_group(get_group_id());
}

void Vampire::on_death() {
    if (!partner)
        return;
    partner->frenzy = true;
    partner->partner = nullptr;
    partner = nullptr;
}

bool Vampire::in_frenzy() const { return frenzy; }

bool Vampire::can_revive() const { return true; }
