#include "dto_codec.h"

#include <string>
#include <utility>

#include "protocol_constants.h"

using namespace Protocol_constants;

DtoCodec::DtoCodec(Protocol& protocol): protocol(protocol) {}

// Siempre SKIN_LAYER_COUNT capas; si faltan, se completa con layer_id = indice y custo_id = 0.
void DtoCodec::send_skin(const std::vector<SkinLayerDTO>& skin) {
    for (uint8_t i = 0; i < SKIN_LAYER_COUNT; i++) {
        uint8_t layer_id = (i < skin.size()) ? skin[i].layer_id : i;
        uint16_t custo_id = (i < skin.size()) ? skin[i].custo_id : 0;
        protocol.send_uint8(layer_id);
        protocol.send_uint16(custo_id);
    }
}

std::vector<SkinLayerDTO> DtoCodec::receive_skin() {
    std::vector<SkinLayerDTO> skin;
    skin.reserve(SKIN_LAYER_COUNT);
    for (uint8_t i = 0; i < SKIN_LAYER_COUNT; i++) {
        uint8_t layer_id = protocol.receive_uint8();
        uint16_t custo_id = protocol.receive_uint16();
        skin.push_back(SkinLayerDTO{.layer_id = layer_id, .custo_id = custo_id});
    }
    return skin;
}

void DtoCodec::send_entities(const std::vector<EntityDTO>& entities, bool with_skin) {
    protocol.send_uint16(static_cast<uint16_t>(entities.size()));
    for (const auto& entity: entities) {
        protocol.send_uint16(entity.entity_id);
        protocol.send_uint8(entity.type);
        protocol.send_uint16(entity.pos_x);
        protocol.send_uint16(entity.pos_y);
        if (entity.type == ENTITY_TYPE_BED || entity.type == ENTITY_TYPE_FURNITURE ||
            entity.type == ENTITY_TYPE_TRAP) {
            protocol.send_uint16(entity.width);
            protocol.send_uint16(entity.height);
        }
        if (entity.type == ENTITY_TYPE_MONSTER || entity.type == ENTITY_TYPE_SOIL ||
            entity.type == ENTITY_TYPE_ANIMAL || entity.type == ENTITY_TYPE_ROCK ||
            entity.type == ENTITY_TYPE_FURNITURE || entity.type == ENTITY_TYPE_FLAME ||
            entity.type == ENTITY_TYPE_TRAP)
            protocol.send_uint8(entity.kind);
        if (entity.type == ENTITY_TYPE_SOIL)
            protocol.send_uint8(entity.watered ? 1 : 0);
        protocol.send_uint8(entity.direction);
        protocol.send_uint8(entity.state);
        protocol.send_uint16(entity.hp);
        protocol.send_uint16(entity.energy);
        if (entity.type == ENTITY_TYPE_PLAYER) {
            protocol.send_uint16(entity.max_hp);
            protocol.send_uint16(entity.max_energy);
        }
        if (entity.type == ENTITY_TYPE_ROCK)
            protocol.send_uint16(entity.max_hp);
        protocol.send_uint16(entity.gold);
        if (entity.type == ENTITY_TYPE_PLAYER) {
            protocol.send_string(entity.name);
            protocol.send_uint16(entity.held_tool);
            protocol.send_uint8(entity.tool_uses);
        }
        if (with_skin && entity.type == ENTITY_TYPE_PLAYER)
            send_skin(entity.skin);
    }
}

std::vector<EntityDTO> DtoCodec::receive_entities(bool with_skin) {
    uint16_t count = protocol.receive_uint16();
    std::vector<EntityDTO> entities;
    entities.reserve(count);
    for (uint16_t i = 0; i < count; i++) {
        EntityDTO entity;
        entity.entity_id = protocol.receive_uint16();
        entity.type = protocol.receive_uint8();
        entity.pos_x = protocol.receive_uint16();
        entity.pos_y = protocol.receive_uint16();
        if (entity.type == ENTITY_TYPE_BED || entity.type == ENTITY_TYPE_FURNITURE ||
            entity.type == ENTITY_TYPE_TRAP) {
            entity.width = protocol.receive_uint16();
            entity.height = protocol.receive_uint16();
        }
        if (entity.type == ENTITY_TYPE_MONSTER || entity.type == ENTITY_TYPE_SOIL ||
            entity.type == ENTITY_TYPE_ANIMAL || entity.type == ENTITY_TYPE_ROCK ||
            entity.type == ENTITY_TYPE_FURNITURE || entity.type == ENTITY_TYPE_FLAME ||
            entity.type == ENTITY_TYPE_TRAP)
            entity.kind = protocol.receive_uint8();
        if (entity.type == ENTITY_TYPE_SOIL)
            entity.watered = protocol.receive_uint8() != 0;
        entity.direction = protocol.receive_uint8();
        entity.state = protocol.receive_uint8();
        entity.hp = protocol.receive_uint16();
        entity.energy = protocol.receive_uint16();
        if (entity.type == ENTITY_TYPE_PLAYER) {
            entity.max_hp = protocol.receive_uint16();
            entity.max_energy = protocol.receive_uint16();
        }
        if (entity.type == ENTITY_TYPE_ROCK)
            entity.max_hp = protocol.receive_uint16();
        entity.gold = protocol.receive_uint16();
        if (entity.type == ENTITY_TYPE_PLAYER) {
            entity.name = protocol.receive_string();
            entity.held_tool = protocol.receive_uint16();
            entity.tool_uses = protocol.receive_uint8();
        }
        if (with_skin && entity.type == ENTITY_TYPE_PLAYER)
            entity.skin = receive_skin();
        entities.push_back(entity);
    }
    return entities;
}

void DtoCodec::send_items(const std::vector<InventorySlotDTO>& items) {
    protocol.send_uint16(static_cast<uint16_t>(items.size()));
    for (const auto& item: items) {
        protocol.send_uint16(item.item_id);
        protocol.send_uint8(item.quality);
        protocol.send_uint8(item.quantity);
    }
}

std::vector<InventorySlotDTO> DtoCodec::receive_items() {
    uint16_t count = protocol.receive_uint16();
    std::vector<InventorySlotDTO> items;
    items.reserve(count);
    for (uint16_t i = 0; i < count; i++) {
        uint16_t item_id = protocol.receive_uint16();
        uint8_t quality = protocol.receive_uint8();
        uint8_t quantity = protocol.receive_uint8();
        items.push_back(
                InventorySlotDTO{.item_id = item_id, .quality = quality, .quantity = quantity});
    }
    return items;
}

void DtoCodec::send_loot(const std::vector<LootDTO>& loot) {
    protocol.send_uint16(static_cast<uint16_t>(loot.size()));
    for (const auto& drop: loot) {
        protocol.send_uint16(drop.loot_id);
        protocol.send_uint16(drop.item_id);
        protocol.send_uint8(drop.quality);
        protocol.send_uint8(drop.quantity);
        protocol.send_uint16(drop.pos_x);
        protocol.send_uint16(drop.pos_y);
    }
}

std::vector<LootDTO> DtoCodec::receive_loot() {
    uint16_t count = protocol.receive_uint16();
    std::vector<LootDTO> loot;
    loot.reserve(count);
    for (uint16_t i = 0; i < count; i++) {
        LootDTO drop;
        drop.loot_id = protocol.receive_uint16();
        drop.item_id = protocol.receive_uint16();
        drop.quality = protocol.receive_uint8();
        drop.quantity = protocol.receive_uint8();
        drop.pos_x = protocol.receive_uint16();
        drop.pos_y = protocol.receive_uint16();
        loot.push_back(drop);
    }
    return loot;
}

void DtoCodec::send_maps(const std::vector<MapInfoDTO>& maps) {
    protocol.send_uint16(static_cast<uint16_t>(maps.size()));
    for (const auto& map: maps) {
        protocol.send_uint8(map.map_id);
        protocol.send_string(map.name);
    }
}

std::vector<MapInfoDTO> DtoCodec::receive_maps() {
    uint16_t count = protocol.receive_uint16();
    std::vector<MapInfoDTO> maps;
    maps.reserve(count);
    for (uint16_t i = 0; i < count; i++) {
        uint8_t map_id = protocol.receive_uint8();
        std::string name = protocol.receive_string();
        maps.push_back(MapInfoDTO{.map_id = map_id, .name = std::move(name)});
    }
    return maps;
}

void DtoCodec::send_games(const std::vector<GameInfoDTO>& games) {
    protocol.send_uint16(static_cast<uint16_t>(games.size()));
    for (const auto& game: games) {
        protocol.send_uint16(game.game_id);
        protocol.send_string(game.game_name);
        protocol.send_uint8(game.players_count);
        protocol.send_string(game.char_name);
        send_skin(game.skin);
        protocol.send_uint8(game.is_multiplayer ? 1 : 0);
    }
}

std::vector<GameInfoDTO> DtoCodec::receive_games() {
    uint16_t count = protocol.receive_uint16();
    std::vector<GameInfoDTO> games;
    games.reserve(count);
    for (uint16_t i = 0; i < count; i++) {
        uint16_t game_id = protocol.receive_uint16();
        std::string game_name = protocol.receive_string();
        uint8_t players_count = protocol.receive_uint8();
        std::string char_name = protocol.receive_string();
        std::vector<SkinLayerDTO> skin = receive_skin();
        bool is_multiplayer = protocol.receive_uint8() != 0;
        games.push_back(GameInfoDTO{.game_id = game_id,
                                    .game_name = std::move(game_name),
                                    .players_count = players_count,
                                    .char_name = std::move(char_name),
                                    .skin = std::move(skin),
                                    .is_multiplayer = is_multiplayer});
    }
    return games;
}

void DtoCodec::send_locations(const std::vector<PlayerLocationDTO>& locations) {
    protocol.send_uint16(static_cast<uint16_t>(locations.size()));
    for (const auto& location: locations) {
        protocol.send_uint16(location.player_id);
        protocol.send_uint8(location.zone);
        protocol.send_uint16(location.pos_x);
        protocol.send_uint16(location.pos_y);
        protocol.send_string(location.name);
        send_skin(location.skin);
    }
}

std::vector<PlayerLocationDTO> DtoCodec::receive_locations() {
    const uint16_t count = protocol.receive_uint16();
    std::vector<PlayerLocationDTO> locations;
    locations.reserve(count);
    for (uint16_t i = 0; i < count; i++) {
        PlayerLocationDTO location;
        location.player_id = protocol.receive_uint16();
        location.zone = protocol.receive_uint8();
        location.pos_x = protocol.receive_uint16();
        location.pos_y = protocol.receive_uint16();
        location.name = protocol.receive_string();
        location.skin = receive_skin();
        locations.push_back(location);
    }
    return locations;
}

void DtoCodec::send_bundles(const std::vector<BundleDTO>& bundles) {
    protocol.send_uint16(static_cast<uint16_t>(bundles.size()));
    for (const auto& bundle: bundles) {
        protocol.send_string(bundle.name);
        protocol.send_string(bundle.reward);
        protocol.send_string(bundle.note);
        protocol.send_uint8(bundle.completed ? 1 : 0);
        protocol.send_uint16(static_cast<uint16_t>(bundle.entries.size()));
        for (const auto& entry: bundle.entries) {
            protocol.send_uint16(entry.item_id);
            protocol.send_uint8(entry.min_quality);
            protocol.send_string(entry.label);
            protocol.send_uint16(entry.donated);
            protocol.send_uint16(entry.required);
        }
    }
}

std::vector<BundleDTO> DtoCodec::receive_bundles() {
    const uint16_t count = protocol.receive_uint16();
    std::vector<BundleDTO> bundles;
    bundles.reserve(count);
    for (uint16_t i = 0; i < count; i++) {
        BundleDTO bundle;
        bundle.name = protocol.receive_string();
        bundle.reward = protocol.receive_string();
        bundle.note = protocol.receive_string();
        bundle.completed = protocol.receive_uint8() != 0;
        const uint16_t entries = protocol.receive_uint16();
        bundle.entries.reserve(entries);
        for (uint16_t j = 0; j < entries; j++) {
            BundleEntryDTO entry;
            entry.item_id = protocol.receive_uint16();
            entry.min_quality = protocol.receive_uint8();
            entry.label = protocol.receive_string();
            entry.donated = protocol.receive_uint16();
            entry.required = protocol.receive_uint16();
            bundle.entries.push_back(entry);
        }
        bundles.push_back(bundle);
    }
    return bundles;
}

void DtoCodec::send_catalog(const std::vector<CatalogEntryDTO>& catalog) {
    protocol.send_uint16(static_cast<uint16_t>(catalog.size()));
    for (const auto& entry: catalog) {
        protocol.send_uint8(entry.product);
        protocol.send_uint16(entry.id);
        protocol.send_uint8(entry.trade);
        protocol.send_uint16(entry.price);
        protocol.send_string(entry.name);
    }
}

std::vector<CatalogEntryDTO> DtoCodec::receive_catalog() {
    uint16_t count = protocol.receive_uint16();
    std::vector<CatalogEntryDTO> catalog;
    catalog.reserve(count);
    for (uint16_t i = 0; i < count; i++) {
        CatalogEntryDTO entry;
        entry.product = protocol.receive_uint8();
        entry.id = protocol.receive_uint16();
        entry.trade = protocol.receive_uint8();
        entry.price = protocol.receive_uint16();
        entry.name = protocol.receive_string();
        catalog.push_back(entry);
    }
    return catalog;
}
