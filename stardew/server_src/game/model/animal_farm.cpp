#include "animal_farm.h"

#include <algorithm>

#include "../../../common_src/map_constants.h"
#include "../../../common_src/protocol_constants.h"
#include "animals/chicken.h"
#include "animals/cow.h"

using namespace MapConstants;
using namespace Protocol_constants;

namespace {
constexpr int MAX_TILE_TRIES = 200;
}

AnimalFarm::AnimalFarm(const AnimalsConfig& config, const Zone& farm_zone):
        config(config), farm_zone(farm_zone) {}

uint16_t AnimalFarm::count(uint8_t kind) const {
    return static_cast<uint16_t>(
            std::count_if(animals.begin(), animals.end(),
                          [kind](const auto& a) { return a->get_kind() == kind; }));
}

uint16_t AnimalFarm::max(uint8_t kind) const {
    return kind == ANIMAL_COW ? config.cow_max : config.chicken_max;
}

std::optional<std::pair<uint16_t, uint16_t>> AnimalFarm::random_free_position(
        std::mt19937& rng) const {
    if (farm_zone.get_cols() <= 0 || farm_zone.get_rows() <= 0)
        return std::nullopt;
    std::uniform_int_distribution<int> col(0, farm_zone.get_cols() - 1);
    std::uniform_int_distribution<int> row(0, farm_zone.get_rows() - 1);
    for (int i = 0; i < MAX_TILE_TRIES; i++) {
        const int tile_x = col(rng);
        const int tile_y = row(rng);
        if (farm_zone.is_walkable(tile_x, tile_y))
            return std::make_pair(
                    static_cast<uint16_t>(std::min<int>(tile_x * TILE_SIZE, MAX_POS_X)),
                    static_cast<uint16_t>(std::min<int>(tile_y * TILE_SIZE, MAX_POS_Y)));
    }
    return std::nullopt;
}

void AnimalFarm::add(uint8_t kind, uint16_t x, uint16_t y) {
    if (kind == ANIMAL_COW)
        animals.push_back(std::make_unique<Cow>(next_id++, x, y));
    else
        animals.push_back(std::make_unique<Chicken>(next_id++, x, y));
}

uint16_t AnimalFarm::buy(uint8_t kind, uint16_t quantity, std::mt19937& rng) {
    uint16_t added = 0;
    while (added < quantity && count(kind) < max(kind)) {
        const auto position = random_free_position(rng);
        if (!position)
            break;
        add(kind, position->first, position->second);
        added++;
    }
    if (added > 0)
        changed = true;
    return added;
}

uint16_t AnimalFarm::sell(uint8_t kind, uint16_t quantity) {
    uint16_t removed = 0;
    // Se van los ultimos que se compraron
    for (auto it = animals.end(); it != animals.begin() && removed < quantity;) {
        --it;
        if ((*it)->get_kind() == kind) {
            it = animals.erase(it);
            removed++;
        }
    }
    if (removed > 0)
        changed = true;
    return removed;
}

void AnimalFarm::update(int ticks, std::mt19937& rng) {
    auto can_stand = [this](int tile_x, int tile_y) {
        return farm_zone.is_walkable(tile_x, tile_y);
    };
    for (auto& animal: animals) animal->wander(ticks, rng, config, can_stand);
}

AnimalsDayResult AnimalFarm::advance_day() {
    AnimalsDayResult result;
    for (auto& animal: animals) {
        if (!animal->advance_day(config))
            continue;
        if (animal->needs_care()) {
            result.cows_ready++;
        } else {  // la gallina pone el huevo sola: el mundo lo tira al piso
            result.eggs.emplace_back(animal->get_x(), animal->get_y());
            animal->collect();
        }
    }
    return result;
}

bool AnimalFarm::care_all() {
    bool cared = false;
    for (auto& animal: animals) {
        if (animal->needs_care() && !animal->is_product_ready()) {
            animal->make_ready();
            cared = true;
        }
    }
    changed |= cared;
    return cared;
}

namespace {
bool is_ready_cow_near(const Animal& animal, int px, int py, int range) {
    return animal.needs_care() && animal.is_product_ready() && animal.is_near(px, py, range);
}
}  // namespace

Animal* AnimalFarm::ready_cow_near(int px, int py, int range) {
    for (auto& animal: animals) {
        if (is_ready_cow_near(*animal, px, py, range))
            return animal.get();
    }
    return nullptr;
}

bool AnimalFarm::has_ready_cow_near(int px, int py, int range) const {
    return std::any_of(animals.begin(), animals.end(), [px, py, range](const auto& animal) {
        return is_ready_cow_near(*animal, px, py, range);
    });
}

std::vector<EntityDTO> AnimalFarm::to_entity_dtos() const {
    std::vector<EntityDTO> dtos;
    for (const auto& animal: animals) dtos.push_back(animal->to_entity_dto());
    return dtos;
}

std::vector<EntityDTO> AnimalFarm::take_moved() {
    std::vector<EntityDTO> dtos;
    for (auto& animal: animals) {
        if (animal->has_moved()) {
            dtos.push_back(animal->to_entity_dto());
            animal->clear_moved();
        }
    }
    return dtos;
}

bool AnimalFarm::take_changed() {
    const bool was_changed = changed;
    changed = false;
    return was_changed;
}

std::vector<AnimalSave> AnimalFarm::to_save() const {
    std::vector<AnimalSave> saved;
    for (const auto& animal: animals) {
        saved.push_back(AnimalSave{.kind = animal->get_kind(),
                                   .x = animal->get_x(),
                                   .y = animal->get_y(),
                                   .days_since_product = animal->get_days_since_product(),
                                   .product_ready = animal->is_product_ready()});
    }
    return saved;
}

void AnimalFarm::load(const std::vector<AnimalSave>& saved) {
    animals.clear();
    next_id = 0;
    for (const AnimalSave& animal: saved) {
        if (animal.kind != ANIMAL_COW && animal.kind != ANIMAL_CHICKEN)
            continue;
        add(animal.kind, animal.x, animal.y);
        animals.back()->restore(animal.days_since_product, animal.product_ready);
    }
}
