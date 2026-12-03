#include "crop.h"

#include <algorithm>

#include "../../../common_src/protocol_constants.h"
#include "../game_clock.h"

using namespace Protocol_constants;

Crop::Crop(uint16_t seed, uint16_t harvest, uint16_t days_to_mature, const CropWatering& watering,
           const CropsConfig& config):
        seed(seed),
        harvest(harvest),
        days_grown(0),
        days_to_mature(days_to_mature),
        sprout_days(static_cast<uint16_t>(days_to_mature * config.sprout_ratio)),
        dry_days_to_wither(config.dry_days_to_wither),
        days_dry(0),
        withered(false),
        waterings_per_day(watering.per_day),
        skippable_waterings(watering.skippable),
        waterings_today(0),
        last_watered_window(-1),
        water_delay_total(0),
        days_needing_water(0),
        days_waiting_harvest(0) {}

std::optional<Crop> Crop::from_seed(uint16_t seed_type, const CropsConfig& config) {
    switch (seed_type) {
        case ITEM_STRAWBERRY_SEED:
            return Crop(seed_type, ITEM_STRAWBERRY, config.strawberry_days,
                        config.strawberry_watering, config);
        case ITEM_SPRING_ONION_SEED:
            return Crop(seed_type, ITEM_SPRING_ONION, config.spring_onion_days,
                        config.spring_onion_watering, config);
        case ITEM_POTATO_SEED:
            return Crop(seed_type, ITEM_POTATO, config.potato_days, config.potato_watering, config);
        case ITEM_PUMPKIN_SEED:
            return Crop(seed_type, ITEM_PUMPKIN, config.pumpkin_days, config.pumpkin_watering,
                        config);
        default:
            return std::nullopt;
    }
}

uint16_t Crop::seed_type() const { return seed; }

uint16_t Crop::harvest_item() const { return harvest; }

bool Crop::is_mature() const { return days_grown >= days_to_mature; }

uint8_t Crop::growth_state() const {
    if (withered) {
        return CROP_STATE_WITHERED;
    } else if (days_grown < sprout_days) {
        return CROP_STATE_SPROUT;
    } else if (days_grown < days_to_mature) {
        return CROP_STATE_GROWING;
    } else {
        return CROP_STATE_MATURE;
    }
}

std::optional<Crop> Crop::from_save(const TileSave& tile, const CropsConfig& config) {
    std::optional<Crop> crop = from_seed(tile.seed, config);
    if (crop) {
        crop->days_grown = std::min(tile.days_grown, crop->days_to_mature);
        crop->days_dry = tile.days_dry;
        crop->withered = tile.withered;
        crop->waterings_today = std::min(tile.waterings_today, crop->waterings_per_day);
        crop->last_watered_window = tile.last_watered_window < crop->waterings_per_day ?
                                            tile.last_watered_window :
                                            static_cast<int8_t>(crop->waterings_per_day - 1);
        crop->water_delay_total = tile.water_delay_total;
        crop->days_needing_water = tile.days_needing_water;
        crop->days_waiting_harvest = tile.days_waiting_harvest;
    }
    return crop;
}

uint16_t Crop::window_minutes() const { return GameClock::DAY_MINUTES / waterings_per_day; }

uint8_t Crop::window_at(uint16_t minute) const {
    const int window = minute / window_minutes();
    return static_cast<uint8_t>(std::min(window, waterings_per_day - 1));
}

bool Crop::needs_water(uint16_t minute) const {
    return !withered && !is_mature() && waterings_today < waterings_per_day &&
           last_watered_window != window_at(minute);
}

bool Crop::water_whole_day() {
    if (withered || is_mature() || waterings_today >= waterings_per_day)
        return false;
    waterings_today = waterings_per_day;
    last_watered_window = static_cast<int8_t>(waterings_per_day - 1);
    return true;
}

bool Crop::water(uint16_t minute) {
    if (!needs_water(minute))
        return false;
    const uint8_t window = window_at(minute);
    waterings_today++;
    last_watered_window = static_cast<int8_t>(window);
    water_delay_total += minute - window * window_minutes();  // cuanto tardaron en esta ventana
    return true;
}

uint8_t Crop::get_waterings_per_day() const { return waterings_per_day; }

uint8_t Crop::get_waterings_today() const { return waterings_today; }

int8_t Crop::get_last_watered_window() const { return last_watered_window; }

bool Crop::is_withered() const { return withered; }

uint16_t Crop::get_days_grown() const { return days_grown; }

uint16_t Crop::get_days_dry() const { return days_dry; }

uint32_t Crop::get_water_delay_total() const { return water_delay_total; }

uint16_t Crop::get_days_needing_water() const { return days_needing_water; }

uint16_t Crop::get_days_waiting_harvest() const { return days_waiting_harvest; }

uint8_t Crop::harvest_quality(uint16_t minute, const CropQualityConfig& cfg,
                              std::mt19937& rng) const {
    const double day = GameClock::DAY_MINUTES;
    // Riego: 1 si siempre lo regaron apenas empezo el dia, 0 si nunca lo regaron
    const double water_score =
            days_needing_water == 0 ?
                    1.0 :
                    1.0 - std::min(1.0, water_delay_total / (days_needing_water * day));
    // Cosecha: 1 si se cosecha apenas madura, 0 si se espero harvest_grace_days o mas
    const double harvest_delay = days_waiting_harvest * day + minute;
    const double harvest_score =
            std::max(0.0, 1.0 - harvest_delay / (cfg.harvest_grace_days * day));

    std::uniform_real_distribution<double> luck(cfg.luck_min, cfg.luck_max);
    const double score = std::min(
            1.0, (cfg.water_weight * water_score + (1.0 - cfg.water_weight) * harvest_score) *
                         luck(rng));

    if (score >= cfg.perfect)
        return QUALITY_PERFECT;
    if (score >= cfg.incredible)
        return QUALITY_INCREDIBLE;
    if (score >= cfg.excellent)
        return QUALITY_EXCELLENT;
    if (score >= cfg.good)
        return QUALITY_GOOD;
    return QUALITY_BASE;
}

bool Crop::grow_one_day() {
    const uint8_t missed = waterings_per_day - waterings_today;
    waterings_today = 0;
    last_watered_window = -1;
    if (withered)
        return false;
    if (is_mature()) {  // el maduro espera la cosecha sin secarse
        days_waiting_harvest++;
        return false;
    }
    days_needing_water++;
    water_delay_total += missed * window_minutes();  // cada ventana sin regar cuenta entera
    if (missed <= skippable_waterings) {
        days_grown++;
        days_dry = 0;
        return false;
    }
    days_dry++;
    if (days_dry < dry_days_to_wither)
        return false;
    withered = true;
    return true;
}
