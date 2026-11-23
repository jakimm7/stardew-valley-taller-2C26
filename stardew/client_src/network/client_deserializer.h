#ifndef CLIENT_DESERIALIZER_H
#define CLIENT_DESERIALIZER_H

#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

#include "../../common_src/dto_codec.h"
#include "../../common_src/dtos.h"
#include "../../common_src/protocol.h"

// El deserializador no es dueño del protocolo: lo recibe por referencia y quien
// maneja la conexion (el receiver) es quien tiene el socket y el Protocol.
class ClientDeserializer {
protected:
    using Handler = std::function<ServerResponseDTO()>;
    Protocol& protocol;
    DtoCodec dto_codec;
    std::unordered_map<uint8_t, Handler> actionDispatcher;

public:
    explicit ClientDeserializer(Protocol& protocol);
    ClientDeserializer(const ClientDeserializer&) = delete;
    ClientDeserializer& operator=(const ClientDeserializer&) = delete;
    ClientDeserializer(ClientDeserializer&&) = delete;
    ClientDeserializer& operator=(ClientDeserializer&&) = delete;

    ServerResponseDTO deserialize(uint8_t domain);
    virtual ~ClientDeserializer() = default;
};

class SessionAdmin_CD: public ClientDeserializer {
public:
    explicit SessionAdmin_CD(Protocol& protocol);
};

class Movement_CD: public ClientDeserializer {
public:
    explicit Movement_CD(Protocol& protocol);
};

class Interact_CD: public ClientDeserializer {
public:
    explicit Interact_CD(Protocol& protocol);
};

class Map_CD: public ClientDeserializer {
public:
    explicit Map_CD(Protocol& protocol);
};

class Chat_CD: public ClientDeserializer {
public:
    explicit Chat_CD(Protocol& protocol);
};

class Settings_CD: public ClientDeserializer {
public:
    explicit Settings_CD(Protocol& protocol);
};

class ServerImpulse_CD: public ClientDeserializer {
public:
    explicit ServerImpulse_CD(Protocol& protocol);
};
#endif
