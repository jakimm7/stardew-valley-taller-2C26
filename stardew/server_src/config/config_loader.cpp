#include "config_loader.h"

#include <stdexcept>
#include "constant_config_values.h"

ConfigLoader::ConfigLoader(const std::string& path): data(toml::parse_file(path)) {}

GameConfig ConfigLoader::load() const {
    return GameConfig{.server = load_server(),
                      .player = load_player(),
                      .day = load_day(),
                      .prices = load_prices(),
                      .enemies = load_enemies()};
}

ServerConfig ConfigLoader::load_server() const {
    auto section = data[SECTION_SERVER];
    ServerConfig cfg{};
    cfg.ticks_per_second = section[KEY_TICKS_PER_SECOND].value_or(DEFAULT_TPS);
    cfg.max_players = section[KEY_MAX_PLAYERS].value_or(DEFAULT_MAX_PLAYERS);

    if (const toml::array* map_names = section[KEY_MAPS].as_array()) {
        for (const auto& map_name : *map_names) {
            if (auto name = map_name.value<std::string>())
                cfg.maps.push_back(*name);
        }
    }

    if (cfg.ticks_per_second <= 0)
        throw std::runtime_error("config: server.ticks_per_second debe ser mayor a 0");
    if (cfg.max_players == 0)
        throw std::runtime_error("config: server.max_players debe ser mayor a 0");
    if (cfg.maps.empty())
        throw std::runtime_error("config: server.maps debe tener al menos un mapa");
    return cfg;
}

PlayerConfig ConfigLoader::load_player() const {
    auto section = data[SECTION_PLAYER];
    PlayerConfig cfg{};
    cfg.initial_hp = section[KEY_INITIAL_HP].value_or(DEFAULT_INITIAL_HP);
    cfg.initial_energy = section[KEY_INITIAL_ENERGY].value_or(DEFAULT_INITIAL_ENERGY);
    cfg.min_initial_gold = section[KEY_MIN_INITIAL_GOLD].value_or(DEFAULT_MIN_GOLD);
    cfg.max_initial_gold = section[KEY_MAX_INITIAL_GOLD].value_or(DEFAULT_MAX_GOLD);
    cfg.spawn_x = section[KEY_SPAWN_X].value_or(DEFAULT_SPAWN_X);
    cfg.spawn_y = section[KEY_SPAWN_Y].value_or(DEFAULT_SPAWN_Y);
    cfg.zone_spawn_x = section[KEY_ZONE_SPAWN_X].value_or(DEFAULT_ZONE_SPAWN_X);
    cfg.zone_spawn_y = section[KEY_ZONE_SPAWN_Y].value_or(DEFAULT_ZONE_SPAWN_Y);
    cfg.player_step = section[KEY_PLAYER_STEP].value_or(DEFAULT_PLAYER_STEP);
    cfg.sword_damage = section[KEY_SWORD_DAMAGE].value_or(DEFAULT_SWORD_DAMAGE);

    if (cfg.initial_hp == 0 || cfg.initial_energy == 0)
        throw std::runtime_error("config: player.initial_hp e initial_energy deben ser mayores a 0");
    if (cfg.min_initial_gold > cfg.max_initial_gold)
        throw std::runtime_error("config: player.min_initial_gold no puede superar a max_initial_gold");
    return cfg;
}

DayConfig ConfigLoader::load_day() const {
    auto section = data[SECTION_DAY];
    std::string speed = section[KEY_DAY_SPEED].value_or(std::string(DEFAULT_DAY_SPEED));

    DayConfig cfg{};
    if (speed == DAY_SPEED_SLOW)
        cfg.real_minutes_per_day = section[KEY_SLOW_MINUTES].value_or(DEFAULT_SLOW_MINUTES);
    else if (speed == DAY_SPEED_MEDIUM)
        cfg.real_minutes_per_day = section[KEY_MEDIUM_MINUTES].value_or(DEFAULT_MEDIUM_MINUTES);
    else if (speed == DAY_SPEED_FAST)
        cfg.real_minutes_per_day = section[KEY_FAST_MINUTES].value_or(DEFAULT_FAST_MINUTES);
    else
        throw std::runtime_error("config: day.speed debe ser lento, medio o rapido");

    if (cfg.real_minutes_per_day == 0)
        throw std::runtime_error("config: la duracion del dia debe ser mayor a 0");
    return cfg;
}

PricesConfig ConfigLoader::load_prices() const {
    auto section = data[SECTION_PRICES];
    PricesConfig cfg{};
    cfg.coal = section[KEY_PRICE_COAL].value_or(DEFAULT_PRICE_COAL);
    cfg.lapislazuli = section[KEY_PRICE_LAPISLAZULI].value_or(DEFAULT_PRICE_LAPISLAZULI);
    cfg.silver = section[KEY_PRICE_SILVER].value_or(DEFAULT_PRICE_SILVER);
    cfg.gold = section[KEY_PRICE_GOLD].value_or(DEFAULT_PRICE_GOLD);
    cfg.strawberry = section[KEY_PRICE_STRAWBERRY].value_or(DEFAULT_PRICE_STRAWBERRY);
    cfg.spring_onion = section[KEY_PRICE_SPRING_ONION].value_or(DEFAULT_PRICE_SPRING_ONION);
    cfg.potato = section[KEY_PRICE_POTATO].value_or(DEFAULT_PRICE_POTATO);
    cfg.pumpkin = section[KEY_PRICE_PUMPKIN].value_or(DEFAULT_PRICE_PUMPKIN);
    cfg.milk = section[KEY_PRICE_MILK].value_or(DEFAULT_PRICE_MILK);
    cfg.egg = section[KEY_PRICE_EGG].value_or(DEFAULT_PRICE_EGG);
    cfg.cow = section[KEY_PRICE_COW].value_or(DEFAULT_PRICE_COW);
    cfg.chicken = section[KEY_PRICE_CHICKEN].value_or(DEFAULT_PRICE_CHICKEN);
    return cfg;
}

EnemyStats load_enemy(const toml::node_view<const toml::node>& section, const EnemyStats& default_enemy) {
    EnemyStats stats{};
    stats.hp = section[KEY_ENEMY_HP].value_or(default_enemy.hp);
    stats.damage = section[KEY_ENEMY_DAMAGE].value_or(default_enemy.damage);
    if (stats.hp == 0)
        throw std::runtime_error("config: la vida de un enemigo debe ser mayor a 0");
    return stats;
}

EnemiesConfig ConfigLoader::load_enemies() const {
    auto section = data[SECTION_ENEMIES];
    EnemiesConfig cfg{};
    cfg.skeleton = load_enemy(section[KEY_SKELETON], DEFAULT_SKELETON);
    cfg.orc = load_enemy(section[KEY_ORC], DEFAULT_ORC);
    cfg.vampire_female = load_enemy(section[KEY_VAMPIRE_FEMALE], DEFAULT_VAMPIRE_FEMALE);
    cfg.vampire_male = load_enemy(section[KEY_VAMPIRE_MALE], DEFAULT_VAMPIRE_MALE);
    cfg.skull_flame_damage = section[KEY_SKULL][KEY_SKULL_FLAME_DAMAGE].value_or(DEFAULT_SKULL_FLAME_DAMAGE);
    return cfg;
}
