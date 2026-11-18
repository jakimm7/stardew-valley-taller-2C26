#include "crop.h"

#include <algorithm>

#include "../../../common_src/protocol_constants.h"
#include "../game_clock.h"

using namespace Protocol_constants;

Crop::Crop(uint16_t seed, uint16_t harvest, uint16_t days_to_mature, const CropsConfig& config):
        seed(seed),
        harvest(harvest),
        days_grown(0),
        days_to_mature(days_to_mature),
        sprout_days(static_cast<uint16_t>(days_to_mature * config.sprout_ratio)),
        dry_days_to_wither(config.dry_days_to_wither),
        days_dry(0),
        watered(false),
        withered(false),
        watered_at(0),
        water_delay_total(0),
        days_needing_water(0),
        days_waiting_harvest(0) {}

std::optional<Crop> Crop::from_seed(uint16_t seed_type, const CropsConfig& config) {
    switch (seed_type) {
        case ITEM_STRAWBERRY_SEED:
            return Crop(seed_type, ITEM_STRAWBERRY, config.strawberry_days, config);
        case ITEM_SPRING_ONION_SEED:
            return Crop(seed_type, ITEM_SPRING_ONION, config.spring_onion_days, config);
        case ITEM_POTATO_SEED:
            return Crop(seed_type, ITEM_POTATO, config.potato_days, config);
        case ITEM_PUMPKIN_SEED:
            return Crop(seed_type, ITEM_PUMPKIN, config.pumpkin_days, config);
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
    } else if (days_grown < sprout_days){
        return CROP_STATE_SPROUT;
    } else if (days_grown < days_to_mature){
        return CROP_STATE_GROWING;
    } else {
        return CROP_STATE_MATURE;
    }
}

std::optional<Crop> Crop::from_save(const TileSave& tile, const CropsConfig& config) {
    std::optional<Crop> crop = from_seed(tile.seed, config);
    if (crop) {
        crop->days_grown = std::min(tile.days_grown, crop->days_to_mature);
        crop->watered = tile.watered;
        crop->days_dry = tile.days_dry;
        crop->withered = tile.withered;
        crop->watered_at = tile.watered_at;
        crop->water_delay_total = tile.water_delay_total;
        crop->days_needing_water = tile.days_needing_water;
        crop->days_waiting_harvest = tile.days_waiting_harvest;
    }
    return crop;
}

bool Crop::water(uint16_t minute) {
    if (watered || withered || is_mature())
        return false;
    watered = true;
    watered_at = minute;
    return true;
}

bool Crop::is_watered() const { return watered; }

bool Crop::is_withered() const { return withered; }

uint16_t Crop::get_days_grown() const { return days_grown; }

uint16_t Crop::get_days_dry() const { return days_dry; }

uint16_t Crop::get_watered_at() const { return watered_at; }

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
    if (withered) {
        watered = false;
        return false;
    }
    if (is_mature()) {  // el maduro espera la cosecha sin secarse
        days_waiting_harvest++;
        watered = false;
        return false;
    }
    days_needing_water++;
    water_delay_total += watered ? watered_at : GameClock::DAY_MINUTES;
    if (watered) {
        days_grown++;
        days_dry = 0;
        watered = false;
        return false;
    }
    days_dry++;
    if (days_dry < dry_days_to_wither)
        return false;
    withered = true;
    return true;
}
