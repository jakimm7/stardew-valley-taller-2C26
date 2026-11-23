#include "market_modifiers.h"

MarketModifiers::MarketModifiers(const MoneyBundleConfig& cfg): config(cfg) {}


void MarketModifiers::schedule() { pending = true; }

void MarketModifiers::start_new_day() {
    active = pending;
    pending = false;
}

uint32_t MarketModifiers::buy_price(uint16_t base) const {
    if (!active) {
        return base;
    }
    return base * (100 - config.market_discount_percent) / 100;
}

uint32_t MarketModifiers::sell_price(uint16_t base) const {
    if (!active) {
        return base;
    }
    return base * config.sell_multiplier;
}

MarketSave MarketModifiers::to_save() const {
    return MarketSave{.pending = pending, .active = active};
}

void MarketModifiers::load(const MarketSave& saved) {
    pending = saved.pending;
    active = saved.active;
}
