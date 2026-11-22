#include "config_loader.h"

#include <optional>
#include <stdexcept>
#include <string>

#include "../../common_src/map_constants.h"
#include "../game/model/item.h"

// helper usado para evitar hardcodear valores si el .toml está mal, ya que toml++
// devuelve un std::optional, generaría un comportamiento indefinido si la clave falta o
// tiene un tipo incorrecto
template <typename T>
T require(const toml::node_view<const toml::node>& section, const char* key) {
    std::optional<T> value = section[key].value<T>();
    if (!value)
        throw std::runtime_error(std::string("config: falta o es invalida la clave ") + key);
    return *value;
}

ConfigLoader::ConfigLoader(const std::string& path): data(toml::parse_file(path)) {}

GameConfig ConfigLoader::load() const {
    GameConfig cfg{.server = load_server(),
                   .player = load_player(),
                   .day = load_day(),
                   .house = load_house(),
                   .npcs = load_npcs(),
                   .prices = load_prices(),
                   .shop = load_shop(),
                   .enemies = load_enemies(),
                   .crops = load_crops(),
                   .crop_quality = load_crop_quality(),
                   .chests = load_chests(),
                   .storage_chests = load_storage_chests(),
                   .animals = load_animals(),
                   .gifts = load_gifts(),
                   .minerals = load_minerals(),
                   .community_center = load_community_center(),
                   .traps = load_traps()};

    if (cfg.community_center.combat.orcs > cfg.enemies.orc_pack_max)
        throw std::runtime_error(
                "config: community_center.combat.orcs no puede superar a enemies.orc.pack_max");
    if (cfg.house.beds.size() < cfg.server.max_players)
        throw std::runtime_error("config: house.beds debe tener al menos max_players camas");
    return cfg;
}

ServerConfig ConfigLoader::load_server() const {
    auto section = data["server"];
    ServerConfig cfg{};
    cfg.ticks_per_second = require<int>(section, "ticks_per_second");
    cfg.max_players = require<uint8_t>(section, "max_players");

    if (cfg.ticks_per_second <= 0)
        throw std::runtime_error("config: server.ticks_per_second debe ser mayor a 0");
    if (cfg.max_players == 0)
        throw std::runtime_error("config: server.max_players debe ser mayor a 0");
    return cfg;
}

PlayerConfig ConfigLoader::load_player() const {
    auto section = data["player"];
    PlayerConfig cfg{};
    cfg.initial_hp = require<uint16_t>(section, "initial_hp");
    cfg.initial_energy = require<uint16_t>(section, "initial_energy");
    cfg.min_initial_gold = require<uint16_t>(section, "min_initial_gold");
    cfg.max_initial_gold = require<uint16_t>(section, "max_initial_gold");
    cfg.spawn_x = require<uint16_t>(section, "spawn_x");
    cfg.spawn_y = require<uint16_t>(section, "spawn_y");
    cfg.zone_spawn_x = require<uint16_t>(section, "zone_spawn_x");
    cfg.zone_spawn_y = require<uint16_t>(section, "zone_spawn_y");
    cfg.player_step = require<uint16_t>(section, "player_step");
    cfg.sword_damage = require<uint16_t>(section, "sword_damage");
    cfg.sword_range = require<uint16_t>(section, "sword_range");
    cfg.sword_energy_cost = require<uint16_t>(section, "sword_energy_cost");
    cfg.shovel_energy_cost = require<uint16_t>(section, "shovel_energy_cost");
    cfg.watering_energy_cost = require<uint16_t>(section, "watering_energy_cost");
    cfg.talking_npc_energy_cost = require<uint16_t>(section, "talking_npc_energy_cost");
    cfg.loot_pickup_range = require<uint16_t>(section, "loot_pickup_range");

    if (cfg.initial_hp == 0 || cfg.initial_energy == 0)
        throw std::runtime_error(
                "config: player.initial_hp e initial_energy deben ser mayores a 0");
    if (cfg.min_initial_gold > cfg.max_initial_gold)
        throw std::runtime_error(
                "config: player.min_initial_gold no puede superar a max_initial_gold");
    return cfg;
}

DayConfig ConfigLoader::load_day() const {
    auto section = data["day"];
    std::string speed = require<std::string>(section, "speed");

    DayConfig cfg{};
    if (speed == "slow")
        cfg.real_minutes_per_day = require<uint16_t>(section, "slow_minutes");
    else if (speed == "medium")
        cfg.real_minutes_per_day = require<uint16_t>(section, "medium_minutes");
    else if (speed == "fast")
        cfg.real_minutes_per_day = require<uint16_t>(section, "fast_minutes");
    else
        throw std::runtime_error("config: day.speed debe ser slow, medium o fast");

    if (cfg.real_minutes_per_day == 0)
        throw std::runtime_error("config: la duracion del dia debe ser mayor a 0");
    return cfg;
}

HouseConfig ConfigLoader::load_house() const {
    auto section = data["house"];
    HouseConfig cfg{};
    cfg.bed_width = require<uint16_t>(section, "bed_width");
    cfg.bed_height = require<uint16_t>(section, "bed_height");

    if (const toml::array* beds = section["beds"].as_array()) {
        for (size_t i = 0; i < beds->size(); ++i) {
            auto bed = section["beds"][i];
            cfg.beds.push_back(
                    {.x = require<uint16_t>(bed, "x"), .y = require<uint16_t>(bed, "y")});
        }
    }

    if (cfg.bed_width == 0 || cfg.bed_height == 0)
        throw std::runtime_error("config: house.bed_width y bed_height deben ser mayores a 0");

    if (const toml::table* furniture = section["furniture"].as_table()) {
        for (const auto& [name, size]: *furniture) {
            const std::optional<uint16_t> item = item_from_name(std::string(name.str()));
            if (!item)
                throw std::runtime_error("config: mueble desconocido en house.furniture: " +
                                         std::string(name.str()));
            auto entry = section["furniture"][name.str()];
            const FurnitureSize parsed{.width = require<uint16_t>(entry, "w"),
                                       .height = require<uint16_t>(entry, "h")};
            if (parsed.width == 0 || parsed.height == 0)
                throw std::runtime_error("config: house.furniture." + std::string(name.str()) +
                                         " debe medir al menos 1x1");
            cfg.furniture[*item] = parsed;
        }
    }
    return cfg;
}

NpcsConfig ConfigLoader::load_npcs() const {
    auto section = data["npcs"];
    auto position = [&section](const char* name) {
        return NpcPosition{.x = require<uint16_t>(section[name], "x"),
                           .y = require<uint16_t>(section[name], "y")};
    };
    return NpcsConfig{.interact_range = require<uint16_t>(section, "interact_range"),
                      .marnie = position("marnie"),
                      .clint = position("clint"),
                      .pierre = position("pierre"),
                      .robin = position("robin")};
}

PricesConfig ConfigLoader::load_prices() const {
    auto section = data["prices"];
    PricesConfig cfg{};
    cfg.coal = require<uint16_t>(section, "coal");
    cfg.lapislazuli = require<uint16_t>(section, "lapislazuli");
    cfg.silver = require<uint16_t>(section, "silver");
    cfg.gold = require<uint16_t>(section, "gold");
    cfg.strawberry = require<uint16_t>(section, "strawberry");
    cfg.spring_onion = require<uint16_t>(section, "spring_onion");
    cfg.potato = require<uint16_t>(section, "potato");
    cfg.pumpkin = require<uint16_t>(section, "pumpkin");
    cfg.milk = require<uint16_t>(section, "milk");
    cfg.egg = require<uint16_t>(section, "egg");
    cfg.cow = require<uint16_t>(section, "cow");
    cfg.chicken = require<uint16_t>(section, "chicken");

    const toml::array* multipliers = section["quality_multipliers"].as_array();
    if (!multipliers || multipliers->size() != cfg.quality_multipliers.size())
        throw std::runtime_error("config: prices.quality_multipliers debe tener 5 valores");
    for (size_t i = 0; i < cfg.quality_multipliers.size(); i++) {
        const std::optional<double> value = (*multipliers)[i].value<double>();
        if (!value || *value <= 0.0)
            throw std::runtime_error("config: prices.quality_multipliers debe ser positivo");
        cfg.quality_multipliers[i] = static_cast<float>(*value);
    }
    return cfg;
}

namespace {
uint16_t require_item(const std::optional<std::string>& name, const std::string& merchant) {
    std::optional<uint16_t> item = name ? item_from_name(*name) : std::nullopt;
    if (!item)
        throw std::runtime_error("config: item desconocido en shop." + merchant + ": " +
                                 name.value_or("(vacio)"));
    return *item;
}

MerchantShop load_merchant_shop(const toml::node_view<const toml::node>& section,
                                const std::string& merchant) {
    MerchantShop shop{};
    shop.offers_per_day = require<uint8_t>(section, "offers_per_day");
    if (const toml::array* sells = section["sells"].as_array()) {
        for (const toml::node& offer: *sells) {
            const toml::table* fields = offer.as_table();
            if (!fields)
                throw std::runtime_error("config: shop." + merchant + ".sells mal formado");
            std::optional<uint16_t> price = (*fields)["price"].value<uint16_t>();
            if (!price)
                throw std::runtime_error("config: falta el precio en shop." + merchant);
            shop.sells.push_back(ShopOffer{
                    .item = require_item((*fields)["item"].value<std::string>(), merchant),
                    .price = *price});
        }
    }
    if (const toml::array* buys = section["buys"].as_array()) {
        for (const toml::node& item: *buys)
            shop.buys.push_back(require_item(item.value<std::string>(), merchant));
    }
    return shop;
}
}  // namespace

ShopConfig ConfigLoader::load_shop() const {
    auto section = data["shop"];
    return ShopConfig{.marnie = load_merchant_shop(section["marnie"], "marnie"),
                      .clint = load_merchant_shop(section["clint"], "clint"),
                      .pierre = load_merchant_shop(section["pierre"], "pierre"),
                      .robin = load_merchant_shop(section["robin"], "robin")};
}

EnemyStats load_enemy(const toml::node_view<const toml::node>& section) {
    EnemyStats stats{};
    stats.hp = require<uint16_t>(section, "hp");
    stats.damage = require<uint16_t>(section, "damage");
    if (stats.hp == 0)
        throw std::runtime_error("config: la vida de un enemigo debe ser mayor a 0");
    if (stats.hp > UINT8_MAX)
        throw std::runtime_error("config: la vida de un enemigo no puede ser mayor a 255");
    return stats;
}

double load_chance(const toml::node_view<const toml::node>& section, const char* key) {
    const double chance = require<double>(section, key);
    if (chance < 0.0 || chance > 1.0)
        throw std::runtime_error(std::string("config: ") + key + " debe estar entre 0 y 1");
    return chance;
}

float load_positive(const toml::node_view<const toml::node>& section, const char* key) {
    const double value = require<double>(section, key);
    if (value <= 0.0)
        throw std::runtime_error(std::string("config: ") + key + " debe ser mayor a 0");
    return static_cast<float>(value);
}

EnemyMovementConfig load_enemy_movement(const toml::node_view<const toml::node>& section) {
    EnemyMovementConfig cfg{};
    cfg.wander_speed = load_positive(section, "wander_speed");
    cfg.wander_radius = load_positive(section, "wander_radius");
    cfg.wander_min_wait_ticks = require<int>(section, "wander_min_wait_ticks");
    cfg.wander_max_wait_ticks = require<int>(section, "wander_max_wait_ticks");
    if (cfg.wander_min_wait_ticks < 0 || cfg.wander_min_wait_ticks > cfg.wander_max_wait_ticks)
        throw std::runtime_error(
                "config: wander_min_wait_ticks debe ser >= 0 y <= wander_max_wait_ticks");
    cfg.chase_radius = load_positive(section, "chase_radius");
    cfg.chase_speed = load_positive(section, "chase_speed");
    cfg.chase_stop_ratio = static_cast<float>(load_chance(section, "chase_stop_ratio"));
    return cfg;
}

SpawnCount load_spawn_count(const toml::node_view<const toml::node>& section) {
    return SpawnCount{.base = require<uint16_t>(section, "base"),
                      .per_level = require<uint16_t>(section, "per_level")};
}

EnemiesConfig ConfigLoader::load_enemies() const {
    auto section = data["enemies"];
    EnemiesConfig cfg{};
    cfg.attack_range = require<uint16_t>(section, "attack_range");
    cfg.attack_cooldown_ticks = require<uint16_t>(section, "attack_cooldown_ticks");
    cfg.movement = load_enemy_movement(section);
    cfg.gold_drop_chance = load_chance(section, "gold_drop_chance");
    cfg.min_gold_drop = require<uint16_t>(section, "min_gold_drop");
    cfg.max_gold_drop = require<uint16_t>(section, "max_gold_drop");
    if (cfg.min_gold_drop > cfg.max_gold_drop)
        throw std::runtime_error("config: min_gold_drop no puede ser mayor a max_gold_drop");
    cfg.skeleton = load_enemy(section["skeleton"]);
    cfg.orc = load_enemy(section["orc"]);
    cfg.orc_silver_drop_chance = load_chance(section["orc"], "silver_drop_chance");
    cfg.orc_pack_min = require<uint16_t>(section["orc"], "pack_min");
    cfg.orc_pack_max = require<uint16_t>(section["orc"], "pack_max");
    cfg.orc_pack_radius = require<uint16_t>(section["orc"], "pack_radius");
    if (cfg.orc_pack_min == 0 || cfg.orc_pack_min > cfg.orc_pack_max)
        throw std::runtime_error("config: enemies.orc: debe ser 0 < pack_min <= pack_max");
    cfg.vampire_female = load_enemy(section["vampire_female"]);
    cfg.vampire_male = load_enemy(section["vampire_male"]);
    cfg.vampire_female_speed_factor = load_positive(section["vampire_female"], "speed_factor");
    cfg.vampire_frenzy_multiplier = load_positive(section, "vampire_frenzy_multiplier");
    cfg.vampire_revive_ticks = require<int>(section, "vampire_revive_ticks");
    if (cfg.vampire_revive_ticks < 0)
        throw std::runtime_error("config: vampire_revive_ticks debe ser >= 0");
    cfg.vampire_revive_range = require<uint16_t>(section, "vampire_revive_range");
    cfg.knockback_px = load_positive(section, "knockback_px");
    cfg.knockback_stun_ticks = require<int>(section, "knockback_stun_ticks");
    if (cfg.knockback_stun_ticks < 0)
        throw std::runtime_error("config: knockback_stun_ticks debe ser >= 0");
    auto skull = section["skull"];
    cfg.skull.spawn_chance = load_chance(skull, "spawn_chance");
    cfg.skull.shoot_range = require<uint16_t>(skull, "shoot_range");
    cfg.skull.cooldown_ticks = require<int>(skull, "cooldown_ticks");
    cfg.skull.flame_damage = require<uint16_t>(skull, "flame_damage");
    cfg.skull.flame_speed = load_positive(skull, "flame_speed");
    cfg.skull.flame_max_distance = load_positive(skull, "flame_max_distance");
    cfg.skull.flame_hit_range = require<uint16_t>(skull, "flame_hit_range");
    cfg.skull.green_flame_chance = load_chance(skull, "green_flame_chance");
    if (cfg.skull.cooldown_ticks <= 0)
        throw std::runtime_error("config: enemies.skull.cooldown_ticks debe ser mayor a 0");
    cfg.spawn.skeleton = load_spawn_count(section["spawn"]["skeleton"]);
    cfg.spawn.orc_packs = load_spawn_count(section["spawn"]["orc_packs"]);
    cfg.spawn.vampires = load_spawn_count(section["spawn"]["vampires"]);
    return cfg;
}

uint16_t load_crop_days(const toml::node_view<const toml::node>& section, const char* key) {
    const uint16_t days = require<uint16_t>(section, key);
    if (days == 0)
        throw std::runtime_error(std::string("config: ") + key + " debe ser mayor a 0");
    return days;
}

CropWatering load_crop_watering(const toml::node_view<const toml::node>& section,
                                const std::string& crop) {
    const std::string per_day_key = crop + "_waterings";
    const std::string skippable_key = crop + "_skippable_waterings";
    const auto per_day = require<int64_t>(section, per_day_key.c_str());
    const auto skippable = section[skippable_key].value_or<int64_t>(0);  // opcional: 0 por defecto
    if (per_day < 1 || per_day > 10)
        throw std::runtime_error("config: " + per_day_key + " debe estar entre 1 y 10");
    if (skippable < 0 || skippable >= per_day)
        throw std::runtime_error("config: " + skippable_key + " debe estar entre 0 y " +
                                 per_day_key + " - 1");
    return CropWatering{.per_day = static_cast<uint8_t>(per_day),
                        .skippable = static_cast<uint8_t>(skippable)};
}

CropsConfig ConfigLoader::load_crops() const {
    auto section = data["crops"];
    CropsConfig cfg{};
    cfg.strawberry_days = load_crop_days(section, "strawberry_days");
    cfg.spring_onion_days = load_crop_days(section, "spring_onion_days");
    cfg.potato_days = load_crop_days(section, "potato_days");
    cfg.pumpkin_days = load_crop_days(section, "pumpkin_days");
    cfg.strawberry_watering = load_crop_watering(section, "strawberry");
    cfg.spring_onion_watering = load_crop_watering(section, "spring_onion");
    cfg.potato_watering = load_crop_watering(section, "potato");
    cfg.pumpkin_watering = load_crop_watering(section, "pumpkin");
    cfg.sprout_ratio = load_chance(section, "sprout_ratio");
    cfg.dry_days_to_wither = load_crop_days(section, "dry_days_to_wither");
    return cfg;
}

CropQualityConfig ConfigLoader::load_crop_quality() const {
    auto section = data["crop_quality"];
    CropQualityConfig cfg{};
    cfg.water_weight = load_chance(section, "water_weight");
    cfg.harvest_grace_days = load_crop_days(section, "harvest_grace_days");
    cfg.luck_min = load_positive(section, "luck_min");
    cfg.luck_max = load_positive(section, "luck_max");
    if (cfg.luck_min > cfg.luck_max)
        throw std::runtime_error("config: crop_quality.luck_min no puede ser mayor a luck_max");
    cfg.good = load_chance(section, "good");
    cfg.excellent = load_chance(section, "excellent");
    cfg.incredible = load_chance(section, "incredible");
    cfg.perfect = load_chance(section, "perfect");
    if (!(cfg.good <= cfg.excellent && cfg.excellent <= cfg.incredible &&
          cfg.incredible <= cfg.perfect))
        throw std::runtime_error("config: crop_quality: los umbrales deben ir en orden creciente");
    return cfg;
}

ChestsConfig ConfigLoader::load_chests() const {
    auto section = data["chests"];
    ChestsConfig cfg{};
    cfg.per_day = require<uint16_t>(section, "per_day");
    cfg.min_gold = require<uint16_t>(section, "min_gold");
    cfg.max_gold = require<uint16_t>(section, "max_gold");
    if (cfg.min_gold > cfg.max_gold)
        throw std::runtime_error("config: chests.min_gold no puede ser mayor a chests.max_gold");
    cfg.min_x = require<uint16_t>(section, "min_x");
    cfg.max_x = require<uint16_t>(section, "max_x");
    cfg.min_y = require<uint16_t>(section, "min_y");
    cfg.max_y = require<uint16_t>(section, "max_y");
    if (cfg.min_x > cfg.max_x || cfg.max_x > MapConstants::MAX_POS_X || cfg.min_y > cfg.max_y ||
        cfg.max_y > MapConstants::MAX_POS_Y)
        throw std::runtime_error("config: el area de chests esta fuera del mapa o invertida");
    return cfg;
}

StorageChestsConfig ConfigLoader::load_storage_chests() const {
    auto section = data["storage_chests"];
    StorageChestsConfig cfg{};
    cfg.slots = require<uint16_t>(section, "slots");
    if (cfg.slots == 0)
        throw std::runtime_error("config: storage_chests.slots debe ser mayor a 0");
    cfg.interact_range = require<uint16_t>(section, "interact_range");
    return cfg;
}

AnimalsConfig ConfigLoader::load_animals() const {
    auto section = data["animals"];
    AnimalsConfig cfg{};
    cfg.cow_max = require<uint16_t>(section, "cow_max");
    cfg.chicken_max = require<uint16_t>(section, "chicken_max");
    cfg.cow_days_per_product = load_crop_days(section, "cow_days_per_product");
    cfg.chicken_days_per_product = load_crop_days(section, "chicken_days_per_product");
    cfg.milking_energy_cost = require<uint16_t>(section, "milking_energy_cost");
    cfg.milk_range = require<uint16_t>(section, "milk_range");
    cfg.wander_speed = load_positive(section, "wander_speed");
    cfg.wander_radius = load_positive(section, "wander_radius");
    cfg.wander_min_wait_ticks = require<int>(section, "wander_min_wait_ticks");
    cfg.wander_max_wait_ticks = require<int>(section, "wander_max_wait_ticks");
    if (cfg.wander_min_wait_ticks < 0 || cfg.wander_min_wait_ticks > cfg.wander_max_wait_ticks)
        throw std::runtime_error(
                "config: animals.wander_min_wait_ticks debe ser >= 0 y <= wander_max_wait_ticks");
    return cfg;
}

GiftsConfig ConfigLoader::load_gifts() const {
    auto section = data["gifts"];
    GiftsConfig cfg{};
    cfg.range = require<uint16_t>(section, "range");
    cfg.offer_seconds = require<uint16_t>(section, "offer_seconds");
    if (cfg.range == 0 || cfg.offer_seconds == 0)
        throw std::runtime_error("config: gifts.range y gifts.offer_seconds deben ser mayores a 0");
    return cfg;
}

MineralStats load_mineral_stats(const toml::node_view<const toml::node>& section, const char* key) {
    MineralStats stats{};
    stats.weight = require<uint16_t>(section[key], "weight");
    stats.hits = require<uint16_t>(section[key], "hits");
    if (stats.hits == 0)
        throw std::runtime_error(std::string("config: minerals.") + key +
                                 ".hits debe ser mayor a 0");
    return stats;
}

MineralsConfig ConfigLoader::load_minerals() const {
    auto section = data["minerals"];
    MineralsConfig cfg{};
    cfg.rocks_per_level = require<uint16_t>(section, "rocks_per_level");
    cfg.energy_per_hit = require<uint16_t>(section, "energy_per_hit");
    cfg.coal = load_mineral_stats(section, "coal");
    cfg.lapislazuli = load_mineral_stats(section, "lapislazuli");
    cfg.silver = load_mineral_stats(section, "silver");
    cfg.gold = load_mineral_stats(section, "gold");
    cfg.lapislazuli_break_chance = load_chance(section["lapislazuli"], "break_chance");
    cfg.silver_orc_pack_chance = load_chance(section["silver"], "orc_pack_chance");
    cfg.gold_min_level = require<uint16_t>(section["gold"], "min_level");
    if (cfg.coal.weight + cfg.lapislazuli.weight + cfg.silver.weight == 0)
        throw std::runtime_error(
                "config: minerals: carbon, lapislazuli y plata no pueden pesar 0 a la vez");
    return cfg;
}

uint8_t require_quantity(const toml::node_view<const toml::node>& section, const char* set,
                         const char* key) {
    uint8_t quantity = require<uint8_t>(section, key);
    if (quantity == 0)
        throw std::runtime_error(std::string("config: community_center.") + set + "." + key +
                                 " debe ser mayor a 0");
    return quantity;
}

CommunityCenterConfig ConfigLoader::load_community_center() const {
    auto section = data["community_center"];
    CommunityCenterConfig cfg{};

    auto metals = section["metals"];
    cfg.metals.coal = require_quantity(metals, "metals", "coal");
    cfg.metals.lapislazuli = require_quantity(metals, "metals", "lapislazuli");
    cfg.metals.silver = require_quantity(metals, "metals", "silver");
    cfg.metals.gold = require_quantity(metals, "metals", "gold");
    cfg.metals.reward_gold = require<uint16_t>(metals, "reward_gold");

    auto crops = section["crops"];
    cfg.crops.strawberry = require_quantity(crops, "crops", "strawberry");
    cfg.crops.spring_onion = require_quantity(crops, "crops", "spring_onion");
    cfg.crops.potato = require_quantity(crops, "crops", "potato");
    cfg.crops.pumpkin = require_quantity(crops, "crops", "pumpkin");
    cfg.crops.reward_seeds = require<uint8_t>(crops, "reward_seeds");

    auto animal_products = section["animal_products"];
    cfg.animal_products.milk = require_quantity(animal_products, "animal_products", "milk");
    cfg.animal_products.eggs = require_quantity(animal_products, "animal_products", "eggs");
    cfg.animal_products.reward_cows = require<uint8_t>(animal_products, "reward_cows");
    cfg.animal_products.reward_chickens = require<uint8_t>(animal_products, "reward_chickens");

    auto combat = section["combat"];
    cfg.combat.skeletons = require_quantity(combat, "combat", "skeletons");
    cfg.combat.orcs = require_quantity(combat, "combat", "orcs");
    cfg.combat.stats_bonus_percent = require<uint8_t>(combat, "stats_bonus_percent");
    cfg.combat.skull_room_ticks = require<int>(combat, "skull_room_ticks");
    if (cfg.combat.skull_room_ticks <= 0)
        throw std::runtime_error("config: community_center.combat.skull_room_ticks debe ser positivo");

    auto money = section["money"];
    cfg.money.gold = require<uint16_t>(money, "gold");
    cfg.money.market_discount_percent = require<uint8_t>(money, "market_discount_percent");
    cfg.money.sell_multiplier = require<uint8_t>(money, "sell_multiplier");
    if (cfg.money.gold == 0)
        throw std::runtime_error("config: community_center.money.gold debe ser mayor a 0");
    if (cfg.money.sell_multiplier == 0)
        throw std::runtime_error("config: community_center.money.sell_multiplier debe ser mayor a 0");
    if (cfg.money.market_discount_percent > 100)
        throw std::runtime_error(
                "config: community_center.money.market_discount_percent debe ser <= 100");
    return cfg;
}

TrapStats load_trap_stats(const toml::node_view<const toml::node>& section, const char* key) {
    auto trap = section[key];
    TrapStats stats{.count = load_spawn_count(trap),
                    .damage = require<uint16_t>(trap, "damage"),
                    .period_ticks = require<int>(trap, "period_ticks"),
                    .active_ticks = require<int>(trap, "active_ticks")};
    if (stats.active_ticks <= 0 || stats.active_ticks > stats.period_ticks)
        throw std::runtime_error(std::string("config: traps.") + key +
                                 ": active_ticks debe ser mayor a 0 y <= period_ticks");
    return stats;
}

TrapsConfig ConfigLoader::load_traps() const {
    auto section = data["traps"];
    TrapsConfig cfg{.spikes = load_trap_stats(section, "spikes"),
                    .flamethrower = load_trap_stats(section, "flamethrower"),
                    .flamethrower_range_tiles =
                            require<uint16_t>(section["flamethrower"], "range_tiles")};
    if (cfg.flamethrower_range_tiles == 0)
        throw std::runtime_error("config: traps.flamethrower.range_tiles debe ser mayor a 0");
    return cfg;
}
