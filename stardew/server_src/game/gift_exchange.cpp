#include "gift_exchange.h"

#include <algorithm>
#include <cstdlib>

#include "../../common_src/map_constants.h"
#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;
using namespace MapConstants;

GiftExchange::GiftExchange(const GiftsConfig& config, int ticks_per_second):
        config(config), ticks_per_second(ticks_per_second) {}

std::string GiftExchange::describe(const Item& item) {
    std::string text = std::to_string(item.quantity) + " " + item_name(item.type);
    const std::string quality = quality_name(item.quality);
    if (!quality.empty())
        text += " (" + quality + ")";
    return text;
}

GiftDelivery GiftExchange::reply(uint16_t player_id, uint8_t sub_action, bool ok,
                                 uint16_t other_id, const Player& player,
                                 const std::string& message) {
    ServerResponseDTO dto{};
    dto.domain = INTERACT;
    dto.action = PLAYER;
    dto.status = ok ? STATUS_OK : STATUS_ERROR;
    dto.sub_action = sub_action;
    dto.target_id = other_id;
    dto.items = player.get_inventory().to_dto();
    dto.message = message;
    return GiftDelivery{player_id, dto};
}

GiftDelivery GiftExchange::result(uint16_t player_id, uint8_t how, bool ok, const Player& player,
                                  const std::string& other_name, const std::string& message) {
    ServerResponseDTO dto{};
    dto.domain = SERVER_IMPULSE;
    dto.action = GIFT_RESULT;
    dto.status = ok ? STATUS_OK : STATUS_ERROR;
    dto.sub_action = how;
    dto.sender_name = other_name;
    dto.items = player.get_inventory().to_dto();
    dto.message = message;
    return GiftDelivery{player_id, dto};
}

std::vector<GiftDelivery> GiftExchange::handle(uint16_t actor_id, const OperationDTO& dto,
                                               std::map<uint16_t, Player>& players) {
    if (!players.contains(actor_id))
        return {};
    switch (dto.sub_action) {
        case GIFT_OFFER:
            return offer(actor_id, dto.target_id, dto.sub_target_id, players);
        case GIFT_ACCEPT:
            return answer(actor_id, dto.target_id, true, players);
        case GIFT_REJECT:
            return answer(actor_id, dto.target_id, false, players);
        default:
            return {reply(actor_id, dto.sub_action, false, dto.target_id, players.at(actor_id),
                          "Accion de regalo invalida")};
    }
}

std::vector<GiftDelivery> GiftExchange::offer(uint16_t giver_id, uint16_t receiver_id,
                                              uint16_t slot,
                                              std::map<uint16_t, Player>& players) {
    Player& giver = players.at(giver_id);
    auto fail = [&](const std::string& message) {
        return std::vector<GiftDelivery>{
                reply(giver_id, GIFT_OFFER, false, receiver_id, giver, message)};
    };

    if (receiver_id == giver_id)
        return fail("No podes regalarte algo a vos mismo");
    auto receiver_it = players.find(receiver_id);
    if (receiver_it == players.end())
        return fail("Ese jugador no esta conectado");
    const Player& receiver = receiver_it->second;

    if (!can_reach(giver, receiver))
        return fail("Tenes que estar cerca de " + receiver.get_name() + " para regalarle algo");

    const Inventory& inventory = giver.get_inventory();
    if (slot >= inventory.capacity() || !inventory.get(slot))
        return fail("Elegi un item del inventario para regalar");
    const Item item = *inventory.get(slot);
    if (is_starter_item(item.type))
        return fail("Las herramientas y la cama no se pueden regalar");

    for (const PendingGift& gift: pending) {
        if (gift.giver_id == giver_id)
            return fail("Ya tenes un regalo esperando respuesta");
        if (gift.receiver_id == receiver_id)
            return fail(receiver.get_name() + " ya tiene un regalo pendiente");
    }

    pending.push_back(PendingGift{.giver_id = giver_id,
                                  .receiver_id = receiver_id,
                                  .slot = slot,
                                  .item = item,
                                  .ticks_left = config.offer_seconds * ticks_per_second});

    ServerResponseDTO offered{};
    offered.domain = SERVER_IMPULSE;
    offered.action = GIFT_OFFERED;
    offered.actor_id = giver_id;
    offered.sender_name = giver.get_name();
    offered.items = {InventorySlotDTO{
            .item_id = item.type, .quality = item.quality, .quantity = item.quantity}};
    offered.message = giver.get_name() + " te quiere regalar " + describe(item);

    return {reply(giver_id, GIFT_OFFER, true, receiver_id, giver,
                  "Le ofreciste " + describe(item) + " a " + receiver.get_name()),
            GiftDelivery{receiver_id, offered}};
}

std::vector<GiftDelivery> GiftExchange::answer(uint16_t receiver_id, uint16_t giver_id,
                                               bool accept, std::map<uint16_t, Player>& players) {
    Player& receiver = players.at(receiver_id);
    const uint8_t sub_action = accept ? GIFT_ACCEPT : GIFT_REJECT;
    auto gift = std::find_if(pending.begin(), pending.end(), [&](const PendingGift& g) {
        return g.receiver_id == receiver_id && g.giver_id == giver_id;
    });
    if (gift == pending.end())
        return {reply(receiver_id, sub_action, false, giver_id, receiver,
                      "No tenes ningun regalo pendiente de ese jugador")};

    auto giver_it = players.find(giver_id);
    if (giver_it == players.end()) {  // no deberia pasar: al irse se cancelan sus regalos
        pending.erase(gift);
        return {reply(receiver_id, sub_action, false, giver_id, receiver,
                      "Ese jugador ya no esta conectado")};
    }
    Player& giver = giver_it->second;
    const PendingGift offer = *gift;

    if (!accept) {
        pending.erase(gift);
        return {reply(receiver_id, GIFT_REJECT, true, giver_id, receiver,
                      "Rechazaste el regalo de " + giver.get_name()),
                result(giver_id, GIFT_REJECT, false, giver, receiver.get_name(),
                       receiver.get_name() + " rechazo tu regalo")};
    }

    // Quien regala tiene que seguir teniendo lo que ofrecio, en el mismo slot
    Inventory& giver_inventory = giver.get_inventory();
    const std::optional<Item>& now = giver_inventory.get(offer.slot);
    if (!now || now->type != offer.item.type || now->quality != offer.item.quality ||
        now->quantity < offer.item.quantity) {
        pending.erase(gift);
        return {reply(receiver_id, GIFT_ACCEPT, false, giver_id, receiver,
                      giver.get_name() + " ya no tiene ese regalo"),
                result(giver_id, GIFT_CANCELLED, false, giver, receiver.get_name(),
                       "Tu regalo para " + receiver.get_name() +
                               " se cancelo: ya no tenes ese item")};
    }

    // Si no entra, la oferta sigue en pie para que haga lugar y vuelva a aceptar
    Inventory& receiver_inventory = receiver.get_inventory();
    if (!receiver_inventory.can_add(offer.item.type, offer.item.quality, offer.item.quantity))
        return {reply(receiver_id, GIFT_ACCEPT, false, giver_id, receiver,
                      "No tenes lugar en el inventario para el regalo")};

    giver_inventory.remove(offer.slot, offer.item.quantity);
    receiver_inventory.add(offer.item.type, offer.item.quality, offer.item.quantity);
    pending.erase(gift);
    return {reply(receiver_id, GIFT_ACCEPT, true, giver_id, receiver,
                  "Recibiste " + describe(offer.item) + " de " + giver.get_name()),
            result(giver_id, GIFT_ACCEPT, true, giver, receiver.get_name(),
                   receiver.get_name() + " acepto tu regalo: " + describe(offer.item))};
}

std::vector<GiftDelivery> GiftExchange::update(int ticks,
                                               const std::map<uint16_t, Player>& players) {
    std::vector<GiftDelivery> deliveries;
    for (auto it = pending.begin(); it != pending.end();) {
        it->ticks_left -= ticks;
        if (it->ticks_left > 0) {
            ++it;
            continue;
        }
        auto giver = players.find(it->giver_id);
        auto receiver = players.find(it->receiver_id);
        if (giver != players.end() && receiver != players.end()) {
            deliveries.push_back(result(it->giver_id, GIFT_EXPIRED, false, giver->second,
                                        receiver->second.get_name(),
                                        receiver->second.get_name() +
                                                " no respondio a tu regalo"));
            deliveries.push_back(result(it->receiver_id, GIFT_EXPIRED, false, receiver->second,
                                        giver->second.get_name(),
                                        "Vencio el regalo de " + giver->second.get_name()));
        }
        it = pending.erase(it);
    }
    return deliveries;
}

std::vector<GiftDelivery> GiftExchange::cancel_for(uint16_t player_id,
                                                   const std::map<uint16_t, Player>& players) {
    std::vector<GiftDelivery> deliveries;
    auto leaving = players.find(player_id);
    const std::string name = leaving != players.end() ? leaving->second.get_name() : "";
    for (auto it = pending.begin(); it != pending.end();) {
        if (it->giver_id != player_id && it->receiver_id != player_id) {
            ++it;
            continue;
        }
        const uint16_t other_id = it->giver_id == player_id ? it->receiver_id : it->giver_id;
        auto other = players.find(other_id);
        if (other != players.end())
            deliveries.push_back(result(other_id, GIFT_CANCELLED, false, other->second, name,
                                        "Se cancelo el regalo: " + name + " se fue"));
        it = pending.erase(it);
    }
    return deliveries;
}

bool GiftExchange::can_reach(const Player& giver, const Player& receiver) const {
    // Cerca: misma zona y los centros a `range` px o menos en cada eje
    const int dx = std::abs((giver.get_x() + PLAYER_WIDTH / 2) - (receiver.get_x() + PLAYER_WIDTH / 2));
    const int dy = std::abs(giver.get_y() - receiver.get_y());
    return giver.get_zone() == receiver.get_zone() && dx <= config.range && dy <= config.range;
}
