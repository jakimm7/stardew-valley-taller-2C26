#ifndef SERVER_SERIALIZER_H
#define SERVER_SERIALIZER_H

#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

#include "../../common_src/dto_codec.h"
#include "../../common_src/dtos.h"
#include "../../common_src/protocol.h"

class ServerSerializer {
protected:
    using Handler = std::function<void(const ServerResponseDTO&)>;
    Protocol& protocol;
    DtoCodec dto_codec;
    std::unordered_map<uint8_t, Handler> actionDispatcher;

public:
    explicit ServerSerializer(Protocol& protocol);
    ServerSerializer(const ServerSerializer&) = delete;
    ServerSerializer& operator=(const ServerSerializer&) = delete;
    ServerSerializer(ServerSerializer&&) = delete;
    ServerSerializer& operator=(ServerSerializer&&) = delete;

    void serialize(const ServerResponseDTO& dto);
    virtual ~ServerSerializer() = default;
};

class SessionAdmin_SS: public ServerSerializer {
public:
    explicit SessionAdmin_SS(Protocol& protocol);
};

class Movement_SS: public ServerSerializer {
public:
    explicit Movement_SS(Protocol& protocol);
};

class Map_SS: public ServerSerializer {
public:
    explicit Map_SS(Protocol& protocol);
};

class Interact_SS: public ServerSerializer {
public:
    explicit Interact_SS(Protocol& protocol);
};

class Chat_SS: public ServerSerializer {
public:
    explicit Chat_SS(Protocol& protocol);
};

class Settings_SS: public ServerSerializer {
public:
    explicit Settings_SS(Protocol& protocol);
};

class ServerImpulse_SS: public ServerSerializer {
public:
    explicit ServerImpulse_SS(Protocol& protocol);
};

#endif
