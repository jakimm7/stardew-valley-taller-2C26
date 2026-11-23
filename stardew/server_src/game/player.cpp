#include "player.h"

#include <algorithm>

#include "../../common_src/map_constants.h"
#include "../../common_src/protocol_constants.h"
#include "model/game_constants.h"

using namespace Protocol_constants;
using namespace GameConstants;
using namespace MapConstants;

Player::Player(uint16_t id, const std::string& name, uint8_t initial_zone, uint16_t x, uint16_t y,
               uint16_t hp, uint16_t energy, uint16_t gold, std::vector<SkinLayerDTO> skin):
        id(id),
        name(name),
        current_zone(initial_zone),
        pos_x(x),
        pos_y(y),
        direction(DOWN),
        hp(hp),
        energy(energy),
        gold(gold),
        skin(skin),
        max_hp(hp),
        max_energy(energy),
        is_sleeping(false),
        inventory(PLAYER_INVENTORY_SLOTS),
        moving(false) {
    give_starter_kit();
}


Player::Player(uint16_t id, const PlayerSave& save, uint8_t initial_zone, uint16_t x, uint16_t y,
               uint16_t max_hp, uint16_t max_energy):
        id(id),
        name(save.name),
        current_zone(initial_zone),
        pos_x(x),
        pos_y(y),
        direction(DOWN),
        hp(save.hp),
        energy(save.energy),
        gold(save.gold),
        skin(save.skin),
        max_hp(save.max_hp != 0 ? save.max_hp : max_hp),
        max_energy(save.max_energy != 0 ? save.max_energy : max_energy),
        is_sleeping(false),
        inventory(PLAYER_INVENTORY_SLOTS) {
    for (size_t i = 0; i < save.inventory.size() && i < inventory.capacity(); i++) {
        const InventorySlotDTO& slot = save.inventory[i];
        if (slot.item_id != ITEM_NONE)
            inventory.set(
                    i,
                    Item{.type = slot.item_id, .quality = slot.quality, .quantity = slot.quantity});
    }
}

void Player::give_starter_kit() {
    for (uint16_t tool: {ITEM_PICKAXE, ITEM_WATERING_CAN, ITEM_SHOVEL, ITEM_SWORD}) {
        inventory.add(tool, QUALITY_BASE, 1);
    }
}

void Player::add_gold(uint16_t amount) {
    this->gold = amount > UINT16_MAX - this->gold ? UINT16_MAX : this->gold + amount;
}

bool Player::spend_gold(uint16_t amount) {
    if (amount > this->gold)
        return false;
    this->gold -= amount;
    return true;
}

void Player::remove_gold(uint16_t amount) {
    this->gold = amount >= this->gold ? 0 : this->gold - amount;
}

void Player::set_hp(uint16_t value) { this->hp = value; }

void Player::set_energy(uint16_t value) { this->energy = value; }

const Inventory& Player::get_inventory() const { return this->inventory; }

std::optional<Item> Player::get_item(size_t slot) const {
    if (slot >= inventory.capacity())
        return std::nullopt;
    return inventory.get(slot);
}

bool Player::remove_item(size_t slot, uint8_t quantity) { return inventory.remove(slot, quantity); }


bool Player::add_item(size_t slot, uint8_t quality, uint8_t quantity) {
    return inventory.add(slot, quality, quantity);
}


std::vector<InventorySlotDTO> Player::inventory_to_dto() const { return inventory.to_dto(); }

std::vector<std::pair<int, int>> Player::reach_tiles() const {
    const auto [tile_x, tile_y] = facing_tile();
    if (this->direction == DOWN)
        return {{tile_x, tile_y}};
    return {{tile_x, tile_y}, {tile_x, tile_y - 1}};
}

std::pair<int, int> Player::closest_body_point(int y) const {
    const int head_y = this->pos_y + TILE_SIZE / 2;
    const int feet_y = this->pos_y + PLAYER_HEIGHT - TILE_SIZE / 2;
    return {this->pos_x + PLAYER_WIDTH / 2, std::clamp(y, head_y, feet_y)};
}

std::pair<int, int> Player::facing_tile() const {
    int tile_x = (this->pos_x + PLAYER_WIDTH / 2) / TILE_SIZE;
    int tile_y = (this->pos_y + PLAYER_HEIGHT - 1) / TILE_SIZE;
    switch (this->direction) {
        case UP:
            tile_y--;
            break;
        case DOWN:
            tile_y++;
            break;
        case RIGHT:
            tile_x++;
            break;
        case LEFT:
            tile_x--;
            break;
        default:
            break;
    }
    return {tile_x, tile_y};
}

void Player::start_moving(uint8_t dir) {
    this->direction = dir;
    this->moving = true;
}

void Player::stop_moving() { this->moving = false; }

bool Player::is_moving() const { return moving; }

void Player::move(uint8_t new_direction, uint16_t step, uint8_t exhausted_percent) {
    wake_up();
    this->direction = new_direction;
    if (is_exhausted(exhausted_percent))
        step = step / 2;

    int x = pos_x;
    int y = pos_y;
    switch (direction) {
        case UP:
            y -= step;
            break;
        case DOWN:
            y += step;
            break;
        case RIGHT:
            x += step;
            break;
        case LEFT:
            x -= step;
            break;
        default:
            break;
    }

    // El mapa arranca en (0,0), entonces un paso que se pasa del borde te deja justo en el borde.
    // EL borde de abajo y el de la derecha los resulve clamp_position.
    pos_x = static_cast<uint16_t>(std::max(x, 0));
    pos_y = static_cast<uint16_t>(std::max(y, 0));
}

void Player::place_at(uint16_t x, uint16_t y) {
    pos_x = x;
    pos_y = y;
}

void Player::clamp_position(int zone_width, int zone_height) {
    const int max_x = std::clamp(zone_width - PLAYER_WIDTH, 0, static_cast<int>(UINT16_MAX));
    const int max_y = std::clamp(zone_height - PLAYER_HEIGHT, 0, static_cast<int>(UINT16_MAX));
    pos_x = static_cast<uint16_t>(std::min(static_cast<int>(pos_x), max_x));
    pos_y = static_cast<uint16_t>(std::min(static_cast<int>(pos_y), max_y));
}

void Player::change_zone(uint8_t new_zone, uint16_t spawn_x, uint16_t spawn_y) {
    wake_up();
    this->current_zone = new_zone;
    this->pos_x = spawn_x;
    this->pos_y = spawn_y;
}

ServerResponseDTO Player::build_movement_dto() const {
    ServerResponseDTO dto{};
    dto.domain = MOVEMENT;
    dto.action = this->direction;
    dto.status = STATUS_OK;
    dto.pos_x = this->pos_x;
    dto.pos_y = this->pos_y;
    dto.energy = this->energy;
    return dto;
}

ServerResponseDTO Player::build_stats_dto() const {
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = STATS_UPDATE;
    dto.actor_id = this->id;
    dto.hp = this->hp;
    dto.energy = this->energy;
    dto.gold = this->gold;
    dto.unconscious = is_unconscious();
    return dto;
}

ServerResponseDTO Player::build_inventory_dto() const {
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = INVENTORY_UPDATE;
    dto.actor_id = this->id;
    dto.items = inventory.to_dto();
    return dto;
}

EntityDTO Player::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = this->id;
    ent.type = ENTITY_TYPE_PLAYER;
    ent.pos_x = this->pos_x;
    ent.pos_y = this->pos_y;
    ent.direction = this->direction;

    if (is_unconscious())
        ent.state = ENTITY_STATE_UNCONSCIOUS;
    else if (is_sleeping)
        ent.state = ENTITY_STATE_SLEEPING;
    else
        ent.state = ENTITY_STATE_IDLE;

    ent.hp = this->hp;
    ent.energy = this->energy;
    ent.max_hp = this->max_hp;
    ent.max_energy = this->max_energy;
    ent.gold = this->gold;
    ent.name = this->name;
    ent.held_tool = this->held_tool;
    ent.tool_uses = this->tool_uses;
    ent.skin = this->skin;
    return ent;
}

void Player::register_tool_use(uint16_t tool) {
    this->held_tool = tool;
    this->tool_uses++;
}

void Player::decrease_hp(uint16_t damage) { this->hp = damage >= this->hp ? 0 : this->hp - damage; }

void Player::spend_energy(uint16_t amount) {
    this->energy = amount >= this->energy ? 0 : this->energy - amount;
}

bool Player::is_exhausted(uint8_t percent) const {
    return this->energy * 100 <= this->max_energy * percent;
}

bool Player::is_badly_hurt(uint8_t percent) const {
    return this->hp * 100 <= this->max_hp * percent;
}

bool Player::is_unconscious() const { return this->hp == 0 or this->energy == 0; }

void Player::boost_max_stats(uint8_t percent) {
    const uint16_t extra_hp = static_cast<uint16_t>(this->max_hp * percent / 100);
    const uint16_t extra_energy = static_cast<uint16_t>(this->max_energy * percent / 100);
    this->max_hp += extra_hp;
    this->max_energy += extra_energy;
    this->hp += extra_hp;
    this->energy += extra_energy;
}

void Player::restore_full() {
    this->hp = this->max_hp;
    this->energy = this->max_energy;
}

void Player::restore_half() {
    this->hp = this->max_hp / 2;
    this->energy = this->max_energy / 2;
}

bool Player::is_on(const Bed& bed) const {
    return bed.contains(pos_x + PLAYER_WIDTH / 2, pos_y + PLAYER_HEIGHT - 1);
}

bool Player::sleep(const Bed& bed) {
    if (!is_on(bed))
        return false;
    is_sleeping = true;
    return true;
}

bool Player::is_sleeping_right_now() const { return this->is_sleeping; }

void Player::wake_up() { is_sleeping = false; }

PlayerSave Player::to_save() const {
    return PlayerSave{.name = name,
                      .skin = skin,
                      .hp = hp,
                      .energy = energy,
                      .gold = gold,
                      .inventory = inventory.to_dto(),
                      .max_hp = max_hp,
                      .max_energy = max_energy};
}
