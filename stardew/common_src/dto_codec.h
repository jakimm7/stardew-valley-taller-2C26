#ifndef DTO_CODEC_H
#define DTO_CODEC_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "dtos.h"
#include "protocol.h"

// Formato de los tipos compuestos que viajan en varios mensajes. Cada par send/receive
// esta junto para que el formato de escritura y de lectura no se puedan desincronizar.
class DtoCodec {
private:
    Protocol& protocol;

    void send_count(size_t count);

public:
    explicit DtoCodec(Protocol& protocol);

    void send_skin(const std::vector<SkinLayerDTO>& skin);
    std::vector<SkinLayerDTO> receive_skin();

    void send_entities(const std::vector<EntityDTO>& entities, bool with_skin);
    std::vector<EntityDTO> receive_entities(bool with_skin);

    void send_items(const std::vector<InventorySlotDTO>& items);
    std::vector<InventorySlotDTO> receive_items();

    void send_loot(const std::vector<LootDTO>& loot);
    std::vector<LootDTO> receive_loot();

    void send_maps(const std::vector<MapInfoDTO>& maps);
    std::vector<MapInfoDTO> receive_maps();

    void send_games(const std::vector<GameInfoDTO>& games);
    std::vector<GameInfoDTO> receive_games();

    void send_locations(const std::vector<PlayerLocationDTO>& locations);
    std::vector<PlayerLocationDTO> receive_locations();

    void send_bundles(const std::vector<BundleDTO>& bundles);
    std::vector<BundleDTO> receive_bundles();

    void send_catalog(const std::vector<CatalogEntryDTO>& catalog);
    std::vector<CatalogEntryDTO> receive_catalog();
};

#endif
