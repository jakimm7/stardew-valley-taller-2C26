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

class SessionAdmin_CD: public ClientDeserializer {
public:
    explicit SessionAdmin_CD(Protocol& shared_protocol);

    ~SessionAdmin_CD() override = default;
};

class Movement_CD: public ClientDeserializer {
public:
    explicit Movement_CD(Protocol& shared_protocol);

    ~Movement_CD() override = default;
};

class Map_CD: public ClientDeserializer {
public:
    explicit Map_CD(Protocol& protocol);

    ~Map_CD() override = default;
};

class Interact_CD: public ClientDeserializer {
public:
    explicit Interact_CD(Protocol& protocol);

    ~Interact_CD() override = default;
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

#endif