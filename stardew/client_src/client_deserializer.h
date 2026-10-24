#ifndef CLIENT_DESERIALIZER_H
#define CLIENT_DESERIALIZER_H

#include <cstdint>
#include <unordered_map>
#include <functional>
#include "../common_src/dtos.h"
#include "../common_src/protocol.h"

// El deserializador no es dueño del protocolo: lo recibe por referencia y quien
// maneja la conexion (el receiver) es quien tiene el socket y el Protocol.
class ClientDeserializer {
protected:
    using Handler = std::function<OperationDTO(Protocol&)>;

    Protocol& protocol;
    std::unordered_map<uint8_t, Handler> actionDispatcher;

    static OperationDTO build_2_bytes_dto(Protocol& protocol, uint8_t domain, uint8_t action);
public:
    explicit ClientDeserializer(Protocol& shared_protocol);
    OperationDTO deserialize();
    virtual ~ClientDeserializer() = default;
};

class SessionAdmin_D: public ClientDeserializer {
public:
    explicit SessionAdmin_D(Protocol& shared_protocol);

    ~SessionAdmin_D() override = default;
};

class Movement_D: public ClientDeserializer {
public:
    explicit Movement_D(Protocol& shared_protocol);

    ~Movement_D() override = default;
};

class Map_D: public ClientDeserializer {
public:
    explicit Map_D(Protocol& protocol);

    ~Map_D() override = default;
};

class Interact_D: public ClientDeserializer {
public:
    explicit Interact_D(Protocol& protocol);

    ~Interact_D() override = default;
};

class Chat_D: public ClientDeserializer {
public:
    explicit Chat_D(Protocol& protocol);

    ~Chat_D() override = default;
};

class Settings_D: public ClientDeserializer {
public:
    explicit Settings_D(Protocol& protocol);

    ~Settings_D() override = default;
};

#endif