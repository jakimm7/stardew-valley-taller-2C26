#ifndef SERIALIZER_H
#define SERIALIZER_H

#include <cstdint>
#include <unordered_map>
#include <string>
#include "../common_src/dtos.h"
#include "../common_src/protocol.h"
#include <functional>

class ClientSerializer {
protected:
    using Handler = std::function<void(const OperationDTO&)>;

    Protocol& protocol;
    std::unordered_map<uint8_t, Handler> actionDispatcher;

    void send_2_strings(const std::string& string1, const std::string& string2);
    void send_3_bytes(uint8_t byte, uint16_t id);
public:
    explicit ClientSerializer(Protocol& protocol);
    ClientSerializer(const ClientSerializer&) = delete;
    ClientSerializer& operator=(const ClientSerializer&) = delete;
    ClientSerializer(ClientSerializer&&) = delete;
    ClientSerializer& operator=(ClientSerializer&&) = delete;
    void serialize(const OperationDTO& operationDTO);
    virtual ~ClientSerializer() = default;
};

class SessionAdmin_S: public ClientSerializer {
public:
    explicit SessionAdmin_S(Protocol& protocol);

    ~SessionAdmin_S() override = default;
};

class Movement_S: public ClientSerializer {
public:
    explicit Movement_S(Protocol& protocol);

    ~Movement_S() override = default;
};

class Map_S: public ClientSerializer {
public:
    explicit Map_S(Protocol& protocol);

    ~Map_S() override = default;
};

class Interact_S: public ClientSerializer {
public:
    explicit Interact_S(Protocol& protocol);

    ~Interact_S() override = default;
};

class Chat_S: public ClientSerializer {
public:
    explicit Chat_S(Protocol& protocol);

    ~Chat_S() override = default;
};

class Settings_S: public ClientSerializer {
public:
    explicit Settings_S(Protocol& protocol);

    ~Settings_S() override = default;
};

#endif
