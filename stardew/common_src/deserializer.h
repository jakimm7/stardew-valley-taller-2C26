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
    Protocol protocol;
    std::unordered_map<uint8_t, std::function<OperationDTO()>> actionDispatcher;

    template <typename... Args>
    OperationDTO read_u8_u16(Args... args);

    template <typename... Args>
    OperationDTO read_u16(Args... args);
public:
    Deserializer(Socket&& socket);
    OperationDTO deserialize();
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
