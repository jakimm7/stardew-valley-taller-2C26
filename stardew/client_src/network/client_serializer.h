#ifndef CLIENT_SERIALIZER_H
#define CLIENT_SERIALIZER_H

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/dto_codec.h"
#include "../../common_src/dtos.h"
#include "../../common_src/protocol.h"

class ClientSerializer {
protected:
    using Handler = std::function<void(const OperationDTO&)>;
    using SubDispatcher = std::unordered_map<uint8_t, Handler>;
    Protocol& protocol;
    DtoCodec dto_codec;
    std::unordered_map<uint8_t, Handler> actionDispatcher;

    static void dispatch_sub_action(const SubDispatcher& dispatcher,
                                    const OperationDTO& operationDTO, const std::string& error);

    void send_2_strings(const std::string& string1, const std::string& string2);
    void send_sub_action_and_id(uint8_t sub_action, uint16_t id);

public:
    explicit ClientSerializer(Protocol& protocol);
    ClientSerializer(const ClientSerializer&) = delete;
    ClientSerializer& operator=(const ClientSerializer&) = delete;
    ClientSerializer(ClientSerializer&&) = delete;
    ClientSerializer& operator=(ClientSerializer&&) = delete;
    void serialize(const OperationDTO& operationDTO);
    virtual ~ClientSerializer() = default;
};

class SessionAdmin_CS: public ClientSerializer {
public:
    explicit SessionAdmin_CS(Protocol& protocol);

    ~SessionAdmin_CS() override = default;
};

class Movement_CS: public ClientSerializer {
public:
    explicit Movement_CS(Protocol& protocol);

    ~Movement_CS() override = default;
};

class Map_CS: public ClientSerializer {
public:
    explicit Map_CS(Protocol& protocol);

    ~Map_CS() override = default;
};

class Interact_CS: public ClientSerializer {
public:
    explicit Interact_CS(Protocol& protocol);

    ~Interact_CS() override = default;
};

class Chat_CS: public ClientSerializer {
public:
    explicit Chat_CS(Protocol& protocol);

    ~Chat_CS() override = default;
};

class Settings_CS: public ClientSerializer {
public:
    explicit Settings_CS(Protocol& protocol);

    ~Settings_CS() override = default;
};

class Cheats_CS: public ClientSerializer {
public:
    explicit Cheats_CS(Protocol& protocol);

    ~Cheats_CS() override = default;
};

#endif
