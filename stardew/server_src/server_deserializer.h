#ifndef DESERIALIZER_H
#define DESERIALIZER_H

#include <cstdint>
#include <unordered_map>
#include <functional>
#include "../common_src/dtos.h"
#include "../common_src/protocol.h"

// El deserializador no es dueño del protocolo: lo recibe por referencia y quien
// maneja la conexion (el receiver) es quien tiene el socket y el Protocol.
class Deserializer {
protected:
    using Handler = std::function<OperationDTO()>;

    Protocol& protocol;
    std::unordered_map<uint8_t, Handler> actionDispatcher;

    OperationDTO build_2_bytes_dto(uint8_t domain, uint8_t action);
public:
    explicit Deserializer(Protocol& protocol);
    Deserializer(const Deserializer&) = delete;
    Deserializer& operator=(const Deserializer&) = delete;
    Deserializer(Deserializer&&) = delete;
    Deserializer& operator=(Deserializer&&) = delete;
    OperationDTO deserialize();
    virtual ~Deserializer() = default;
};

class SesionAdmin_D: public Deserializer {
public:
    explicit SesionAdmin_D(Protocol& protocol);

    ~SesionAdmin_D() override = default;
};

class Movement_D: public Deserializer {
public:
    explicit Movement_D(Protocol& protocol);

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