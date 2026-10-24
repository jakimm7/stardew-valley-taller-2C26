#ifndef DESERIALIZER_H
#define DESERIALIZER_H

#include <cstdint>
#include <unordered_map>
#include <functional>
#include "dtos.h"
#include "protocol.h"

// El deserializador no es dueño del protocolo: lo recibe por referencia y quien
// maneja la conexion (el receiver) es quien tiene el socket y el Protocol.
class Deserializer {
protected:
    using Handler = std::function<OperationDTO(Protocol&)>;

    Protocol& protocol;
    std::unordered_map<uint8_t, Handler> actionDispatcher;

    static OperationDTO build_2_bytes_dto(Protocol& protocol, uint8_t domain, uint8_t action);
public:
    explicit Deserializer(Protocol& shared_protocol);
    OperationDTO deserialize();
    virtual ~Deserializer() = default;
};

class SessionAdmin_D: public Deserializer {
public:
    explicit SessionAdmin_D(Protocol& shared_protocol);

    ~SessionAdmin_D() override = default;
};

class Movement_D: public Deserializer {
public:
    explicit Movement_D(Protocol& shared_protocol);

    ~Movement_D() override = default;
};

class Map_D: public Deserializer {
public:
    explicit Map_D(Protocol& protocol);

    ~Map_D() override = default;
};

class Interact_D: public Deserializer {
public:
    explicit Interact_D(Protocol& protocol);

    ~Interact_D() override = default;
};

class Chat_D: public Deserializer {
public:
    explicit Chat_D(Protocol& protocol);

    ~Chat_D() override = default;
};

class Settings_D: public Deserializer {
public:
    explicit Settings_D(Protocol& protocol);

    ~Settings_D() override = default;
};

#endif