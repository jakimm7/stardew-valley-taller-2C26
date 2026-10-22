#ifndef DESERIALIZER_H
#define DESERIALIZER_H

#include <cstdint>
#include <unordered_map>
#include <functional>
#include "socket.h"
#include "dtos.h"
#include "protocol.h"

class Deserializer {
protected:
    Protocol& protocol;
    std::unordered_map<uint8_t, std::function<OperationDTO()>> actionDispatcher;
    OperationDTO build_3_bytes_dto(uint8_t domain, uint8_t action);
    OperationDTO build_2_bytes_dto(uint8_t domain, uint8_t action);
public:
    Deserializer(Socket&& socket);
    OperationDTO deserialize();
    Deserializer(const Deserializer&) = delete;
    Deserializer& operator=(const Deserializer&) = delete;
    Deserializer(Deserializer&&) = delete;
    Deserializer& operator=(Deserializer&&) = delete;
    virtual ~Deserializer() = default;
};

class SesionAdmin: public Deserializer {
public:
    explicit SesionAdmin(Socket&& socket);

    ~SesionAdmin() override = default;
};

class Movement: public Deserializer {
public:
    explicit Movement(Socket&& socket);

    ~Movement() override = default;
};

class Map: public Deserializer {
public:
    explicit Map(Socket&& socket);

    ~Map() override = default;
};

class Interact: public Deserializer {
public:
    explicit Interact(Socket&& socket);

    ~Interact() override = default;
};

class Chat: public Deserializer {
public:
    explicit Chat(Socket&& socket);

    ~Chat() override = default;
};

class Settings: public Deserializer {
public:
    explicit Settings(Socket&& socket);

    ~Settings() override = default;
};

#endif
