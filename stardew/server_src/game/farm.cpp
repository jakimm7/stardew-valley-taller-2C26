#include "farm.h"

#include <algorithm>
#include <string>

#include "../../common_src/map_constants.h"
#include "../../common_src/protocol_constants.h"
#include "model/item.h"
using namespace Protocol_constants;
using namespace MapConstants;
namespace {
constexpr std::array<uint16_t, 3> TILLABLE_GROUND = {1, 2, 3};
}

Farm::Farm(const GameConfig& config, uint8_t zone, const Zone& land):
        config(config), zone(zone), land(land) {}

std::optional<std::pair<uint16_t, uint16_t>> Farm::tile_in_front(
        const Player& player, ServerResponseDTO& response) const {
    response.status = STATUS_ERROR;
    if (player.get_zone() != zone) {
        response.message = "Solo se puede tratar la tierra en la granja";
        return std::nullopt;
    }

    const auto [tile_x, tile_y] = player.facing_tile();
    if (!land.in_bounds(tile_x, tile_y)) {
        response.message = "No se puede tratar la tierra ahí";
        return std::nullopt;
    }
    return std::pair{static_cast<uint16_t>(tile_x), static_cast<uint16_t>(tile_y)};
}

bool Farm::can_till(int tile_x, int tile_y) const {
    if (!land.is_walkable(tile_x, tile_y) || land.object_at(tile_x, tile_y) != 0)
        return false;
    const uint16_t ground = land.ground_at(tile_x, tile_y);
    if (std::find(TILLABLE_GROUND.begin(), TILLABLE_GROUND.end(), ground) == TILLABLE_GROUND.end())
        return false;
    const auto& entities = land.get_entities();
    return std::none_of(entities.begin(), entities.end(), [&](const EntityPlacement& e) {
        return tile_x >= e.x && tile_x < e.x + e.w && tile_y >= e.y && tile_y < e.y + e.h;
    });
}

void Farm::till_soil(Player& player, ServerResponseDTO& response) {
    const auto tile = tile_in_front(player, response);
    if (!tile)
        return;

    if (chest_at_tile(tile->first, tile->second)) {
        response.message = "Ahi hay un cofre";
        return;
    }
    if (!can_till(tile->first, tile->second)) {
        response.message = "Ahi no se puede arar";
        return;
    }
    if (!farm_land.till(tile->first, tile->second)) {
        response.message = "Esa tierra ya esta tratada";
        return;
    }

    player.spend_energy(config.player.shovel_energy_cost);
    changed = true;
    response.status = STATUS_OK;
}

// Riega el cultivo de adelante en su ventana de riego actual.
void Farm::water_crop(Player& player, uint16_t minute, ServerResponseDTO& response) {
    const auto tile = tile_in_front(player, response);
    if (!tile)
        return;

    const Crop* crop = farm_land.crop_at(tile->first, tile->second);
    if (!crop) {
        response.message = "No hay nada para regar ahi";
        return;
    }
    if (crop->is_withered()) {
        response.message = "El cultivo esta reseco";
        return;
    }
    if (crop->is_mature()) {
        response.message = "El cultivo ya esta listo para cosechar";
        return;
    }
    if (!farm_land.water(tile->first, tile->second, minute)) {
        response.message = "El cultivo ya esta regado por ahora";
        return;
    }
    player.spend_energy(config.player.watering_energy_cost);
    changed = true;  // la parcela pasa a verse regada
    response.status = STATUS_OK;
    response.sub_action = CROP_WATERED;
}

bool Farm::water_all() {
    if (farm_land.water_all() == 0)
        return false;
    changed = true;
    return true;
}

bool Farm::try_harvest(Player& player, uint16_t minute, std::mt19937& rng,
                       ServerResponseDTO& response) {
    if (player.get_zone() != zone)
        return false;
    const auto [tile_x, tile_y] = player.facing_tile();
    if (tile_x < 0 || tile_y < 0)
        return false;
    const auto tx = static_cast<uint16_t>(tile_x);
    const auto ty = static_cast<uint16_t>(tile_y);

    if (farm_land.clear_withered(tx, ty)) {  // el cultivo seco no da nada: solo se saca
        changed = true;
        response.status = STATUS_OK;
        return true;
    }

    const std::optional<Item> harvest =
            farm_land.mature_harvest(tx, ty, minute, config.crop_quality, rng);
    if (!harvest)
        return false;

    // Solo se saca de la tierra si entro en el inventario
    if (player.get_inventory().add(harvest->type, harvest->quality, harvest->quantity) > 0) {
        response.status = STATUS_ERROR;
        response.message = "No tenes lugar en el inventario";
        return true;
    }
    farm_land.clear_crop(tx, ty);
    changed = true;  // la parcela vuelve a verse vacia
    response.status = STATUS_OK;
    return true;
}

void Farm::plant_seed(Player& player, uint16_t slot, uint16_t seed_type,
                      ServerResponseDTO& response) {
    const auto tile = tile_in_front(player, response);
    if (!tile)
        return;

    if (!farm_land.is_tilled(tile->first, tile->second)) {
        response.message = "Primero hay que arar la tierra";
        return;
    }

    const std::optional<Crop> crop = Crop::from_seed(seed_type, config.crops);
    if (!crop) {
        response.message = "Item no usable";
        return;
    }

    if (!farm_land.plant(tile->first, tile->second, *crop)) {
        response.message = "Ya hay algo plantado";
        return;
    }

    player.get_inventory().remove(slot, 1);
    changed = true;
    response.status = STATUS_OK;
}

StorageChest* Farm::chest_at_tile(uint16_t tile_x, uint16_t tile_y) {
    for (StorageChest& chest: chests) {
        if (chest.get_x() == tile_x * TILE_SIZE && chest.get_y() == tile_y * TILE_SIZE)
            return &chest;
    }
    return nullptr;
}

void Farm::place_chest(Player& player, uint16_t slot, ServerResponseDTO& response) {
    response.status = STATUS_ERROR;
    if (player.get_zone() != zone) {
        response.message = "Los cofres solo se pueden colocar en la granja";
        return;
    }
    const auto tile = tile_in_front(player, response);
    if (!tile)
        return;
    if (farm_land.is_tilled(tile->first, tile->second)) {
        response.message = "No se puede colocar un cofre sobre tierra arada";
        return;
    }
    if (chest_at_tile(tile->first, tile->second)) {
        response.message = "Ahi ya hay un cofre";
        return;
    }

    chests.emplace_back(next_chest_id++, static_cast<uint16_t>(tile->first * TILE_SIZE),
                        static_cast<uint16_t>(tile->second * TILE_SIZE),
                        config.storage_chests.slots);
    player.get_inventory().remove(slot, 1);
    changed = true;
    response.status = STATUS_OK;
}

bool Farm::is_area_free(int tile_x, int tile_y, int width, int height) const {
    for (int y = tile_y; y < tile_y + height; y++)
        for (int x = tile_x; x < tile_x + width; x++)
            if (farm_land.is_tilled(static_cast<uint16_t>(x), static_cast<uint16_t>(y)))
                return false;
    return std::none_of(chests.begin(), chests.end(), [&](const StorageChest& chest) {
        const int cx = chest.get_x() / TILE_SIZE;
        const int cy = chest.get_y() / TILE_SIZE;
        return cx >= tile_x && cx < tile_x + width && cy >= tile_y && cy < tile_y + height;
    });
}

ServerResponseDTO Farm::chest_action(Player& player, const OperationDTO& dto) {
    Inventory& player_inventory = player.get_inventory();

    ServerResponseDTO response{};
    response.domain = INTERACT;
    response.action = CHEST;
    response.status = STATUS_ERROR;
    response.sub_action = dto.sub_action;
    response.target_id = dto.sub_target_id;

    auto chest = std::find_if(chests.begin(), chests.end(), [&dto](const StorageChest& c) {
        return c.get_id() == dto.sub_target_id;
    });
    if (chest == chests.end() || player.get_zone() != zone ||
        !chest->is_near(player.get_x(), player.get_y(), config.storage_chests.interact_range)) {
        response.message = "No hay ningun cofre cerca";
        response.items = player_inventory.to_dto();
        return response;
    }

    Inventory& chest_inventory = chest->get_inventory();
    std::string error;
    bool ok = false;
    switch (dto.sub_action) {
        case CHEST_OPEN:
            ok = true;
            break;
        case CHEST_STORE:  // target_id = slot del inventario del jugador
            ok = move_items(player_inventory, dto.target_id, chest_inventory, dto.moved_quantity,
                            "El cofre esta lleno", error);
            break;
        case CHEST_TAKE:  // target_id = slot del cofre
            ok = move_items(chest_inventory, dto.target_id, player_inventory, dto.moved_quantity,
                            "No tenes lugar en el inventario", error);
            break;
        default:
            error = "Accion de cofre invalida";
            break;
    }

    response.status = ok ? STATUS_OK : STATUS_ERROR;
    response.message = error;
    response.chest_items = chest_inventory.to_dto();
    response.items = player_inventory.to_dto();
    return response;
}

uint16_t Farm::advance_day() {
    minute = 0;  // el dia nuevo arranca en la primera ventana de riego
    return farm_land.advance_day();
}

bool Farm::update_time(uint16_t new_minute) {
    const bool window_started = farm_land.window_changed(minute, new_minute);
    minute = new_minute;
    return window_started;
}

uint16_t Farm::thirsty_crops() const { return farm_land.thirsty_crops(minute); }

std::vector<EntityDTO> Farm::to_entity_dtos() const {
    std::vector<EntityDTO> entities = farm_land.to_entity_dtos(minute);
    for (const StorageChest& chest: chests) entities.push_back(chest.to_entity_dto());
    return entities;
}

void Farm::save_to(WorldSave& save) const {
    save.tilled_tiles = farm_land.to_save();
    for (const StorageChest& chest: chests) {
        save.chests.push_back(ChestSave{
                .x = chest.get_x(), .y = chest.get_y(), .items = chest.get_inventory().to_dto()});
    }
}

void Farm::load(const WorldSave& save) {
    farm_land.load(save.tilled_tiles, config.crops);
    chests.clear();
    next_chest_id = 0;
    for (const ChestSave& saved: save.chests) {
        StorageChest& chest =
                chests.emplace_back(next_chest_id++, saved.x, saved.y, config.storage_chests.slots);
        Inventory& inventory = chest.get_inventory();
        for (size_t i = 0; i < saved.items.size() && i < inventory.capacity(); i++) {
            const InventorySlotDTO& slot = saved.items[i];
            if (slot.item_id != ITEM_NONE && slot.quantity > 0)
                inventory.set(i, Item{.type = slot.item_id,
                                      .quality = slot.quality,
                                      .quantity = slot.quantity});
        }
    }
}

bool Farm::has_changed() const { return changed; }

void Farm::reset_changed() { changed = false; }

bool Farm::has_chest_near(const Player& player) const {
    return player.get_zone() == zone &&
           std::any_of(chests.begin(), chests.end(), [&player, this](const StorageChest& chest) {
               return chest.is_near(player.get_x(), player.get_y(),
                                    config.storage_chests.interact_range);
           });
}
