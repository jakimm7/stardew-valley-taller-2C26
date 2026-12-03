#ifndef GIFT_EXCHANGE_H
#define GIFT_EXCHANGE_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "../../common_src/dtos.h"
#include "../config/gifts_config.h"
#include "model/item.h"

#include "player.h"

// Una respuesta que hay que mandarle a un jugador en particular.
struct GiftDelivery {
    uint16_t player_id;
    ServerResponseDTO response;
};

// Regalos entre jugadores. Quien regala ofrece el stack de un slot a un jugador cercano; el item
// no se mueve hasta que el otro acepta. Cada jugador puede tener a lo sumo un regalo pendiente
// para recibir y uno para dar. Si nadie responde en `offer_seconds`, el regalo vence.
//
// Mensajes:
//  - a quien actua: INTERACT/PLAYER (status, sub-accion, el otro jugador, inventario, mensaje)
//  - a quien recibe la oferta: SERVER_IMPULSE/GIFT_OFFERED (quien regala y que item)
//  - al otro jugador cuando termina: SERVER_IMPULSE/GIFT_RESULT (como termino, inventario)
class GiftExchange {
private:
    struct PendingGift {
        uint16_t giver_id;
        uint16_t receiver_id;
        uint16_t slot;  // slot del inventario de quien regala
        Item item;      // lo que se ofrecio (se vuelve a verificar al aceptar)
        int ticks_left;
    };

    const GiftsConfig& config;
    int ticks_per_second;
    std::vector<PendingGift> pending;

    std::vector<GiftDelivery> offer(uint16_t giver_id, uint16_t receiver_id, uint16_t slot,
                                    std::map<uint16_t, Player>& players);
    std::vector<GiftDelivery> answer(uint16_t receiver_id, uint16_t giver_id, bool accept,
                                     std::map<uint16_t, Player>& players);

    static GiftDelivery reply(uint16_t player_id, uint8_t sub_action, bool ok, uint16_t other_id,
                              const Player& player, const std::string& message);
    static GiftDelivery result(uint16_t player_id, uint8_t how, bool ok, const Player& player,
                               const std::string& other_name, const std::string& message);

public:
    GiftExchange(const GiftsConfig& config, int ticks_per_second);

    bool can_reach(const Player& giver, const Player& receiver) const;

    // INTERACT/PLAYER: GIFT_OFFER (target_id = quien recibe, sub_target_id = slot), GIFT_ACCEPT o
    // GIFT_REJECT (target_id = quien regalo).
    std::vector<GiftDelivery> handle(uint16_t actor_id, const OperationDTO& dto,
                                     std::map<uint16_t, Player>& players);
    // Descuenta el tiempo de las ofertas y avisa a los dos jugadores de las que vencieron.
    std::vector<GiftDelivery> update(int ticks, const std::map<uint16_t, Player>& players);
    // El jugador se va de la partida: se cancelan sus regalos y se avisa al otro.
    std::vector<GiftDelivery> cancel_for(uint16_t player_id,
                                         const std::map<uint16_t, Player>& players);

    // Descripcion legible del item, por ejemplo "3 papa (excelente)".
    static std::string describe(const Item& item);
};

#endif
