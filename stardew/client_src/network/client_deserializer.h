#ifndef CLIENT_DESERIALIZER_H
#define CLIENT_DESERIALIZER_H

#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../common_src/protocol.h"
#include "../../common_src/dto_codec.h"

// El deserializador no es dueño del protocolo: lo recibe por referencia y quien
// maneja la conexion (el receiver) es quien tiene el socket y el Protocol.
class ClientDeserializer {
protected:
    using Handler = std::function<ServerResponseDTO()>;
    Protocol& protocol;
    DtoCodec dto_codec;
    std::unordered_map<uint8_t, Handler> actionDispatcher;

    std::vector<EntityDTO> receive_entities();
    std::vector<InventorySlotDTO> receive_items();
    std::vector<SkinLayerDTO> receive_skin();
public:
    explicit ClientDeserializer(Protocol& protocol);
    ClientDeserializer(const ClientDeserializer&) = delete;
    ClientDeserializer& operator=(const ClientDeserializer&) = delete;
    ClientDeserializer(ClientDeserializer&&) = delete;
    ClientDeserializer& operator=(ClientDeserializer&&) = delete;

    ServerResponseDTO deserialize();
    virtual ~ClientDeserializer() = default;
};

class SessionAdmin_CD: public ClientDeserializer {
public:
    explicit SessionAdmin_CD(Protocol& protocol);
    ~SessionAdmin_CD() override = default;
};

class Movement_CD: public ClientDeserializer {
public:
    explicit Movement_CD(Protocol& protocol);
    ~Movement_CD() override = default;
};

class Interact_CD: public ClientDeserializer {
public:
    explicit Interact_CD(Protocol& protocol);
    ~Interact_CD() override = default;
};

class Map_CD: public ClientDeserializer {
public:
    explicit Map_CD(Protocol& protocol);
    ~Map_CD() override = default;
};

class Chat_CD: public ClientDeserializer {
public:
    explicit Chat_CD(Protocol& protocol);
    ~Chat_CD() override = default;
};

class Settings_CD: public ClientDeserializer {
public:
    explicit Settings_CD(Protocol& protocol);
    ~Settings_CD() override = default;
};

// PROVISORIO

class DecreaseLife_CD: public ClientDeserializer {
public:
    explicit DecreaseLife_CD(Protocol& protocol);
    ~DecreaseLife_CD() override = default;
};

class ServerImpulse_CD: public ClientDeserializer {
public:
    explicit ServerImpulse_CD(Protocol& protocol);
    ~ServerImpulse_CD() override = default;
};
#endif
