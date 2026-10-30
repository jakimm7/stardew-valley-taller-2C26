#ifndef CLIENT_DESERIALIZER_H
#define CLIENT_DESERIALIZER_H

#include <cstdint>
#include <functional>
#include <unordered_map>

#include "../common_src/dtos.h"
#include "../common_src/protocol.h"

// El deserializador no es dueño del protocolo: lo recibe por referencia y quien
// maneja la conexion (el receiver) es quien tiene el socket y el Protocol.
class ClientDeserializer {
protected:
    using Handler = std::function<ServerResponseDTO()>;
    Protocol& protocol;
    std::unordered_map<uint8_t, Handler> actionDispatcher;

    std::vector<EntityDTO> receive_entities();
    std::vector<InventorySlotDTO> receive_items();

public:
    explicit ClientDeserializer(Protocol& protocol);
    ClientDeserializer(const ClientDeserializer&) = delete;
    ClientDeserializer& operator=(const ClientDeserializer&) = delete;
    ClientDeserializer(ClientDeserializer&&) = delete;
    ClientDeserializer& operator=(ClientDeserializer&&) = delete;

    ServerResponseDTO deserialize();
    virtual ~ClientDeserializer() = default;
};

class SesionAdminResponse: public ClientDeserializer {
public:
    explicit SesionAdminResponse(Protocol& protocol);
    ~SesionAdminResponse() override = default;
};

class MovementResponse: public ClientDeserializer {
public:
    explicit MovementResponse(Protocol& protocol);
    ~MovementResponse() override = default;
};

class InteractResponse: public ClientDeserializer {
public:
    explicit InteractResponse(Protocol& protocol);
    ~InteractResponse() override = default;
};

class MapResponse: public ClientDeserializer {
public:
    explicit MapResponse(Protocol& protocol);
    ~MapResponse() override = default;
};

class ChatResponse: public ClientDeserializer {
public:
    explicit ChatResponse(Protocol& protocol);
    ~ChatResponse() override = default;
};

class SettingsResponse: public ClientDeserializer {
public:
    explicit SettingsResponse(Protocol& protocol);
    ~SettingsResponse() override = default;
};

// PROVISORIO

class DecreaseLifeResponse: public ClientDeserializer {
public:
    explicit DecreaseLifeResponse(Protocol& protocol);
    ~DecreaseLifeResponse() override = default;
};

class ServerImpulseResponse: public ClientDeserializer {
public:
    explicit ServerImpulseResponse(Protocol& protocol);
    ~ServerImpulseResponse() override = default;
};
#endif
