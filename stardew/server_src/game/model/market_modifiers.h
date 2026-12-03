#ifndef MARKET_MODIFIERS_H
#define MARKET_MODIFIERS_H

#include <cstdint>

#include "../../config/community_center_config.h"
#include "../game_saver.h"

class MarketModifiers {
private:
    const MoneyBundleConfig& config;
    bool pending = false;  // se completó el set, se activa al otro dóia
    bool active = false;   // se activa hoy

public:
    explicit MarketModifiers(const MoneyBundleConfig& cfg);

    void schedule();
    void start_new_day();

    uint32_t buy_price(uint16_t base) const;
    uint32_t sell_price(uint16_t base) const;

    MarketSave to_save() const;
    void load(const MarketSave& saved);
};

#endif
