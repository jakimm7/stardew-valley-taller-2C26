#ifndef SERVER_DESERIALIZER_H
#define SERVER_DESERIALIZER_H

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>

#include "../../common_src/dto_codec.h"
#include "../../common_src/dtos.h"
#include "../../common_src/protocol.h"

// El deserializador no es dueño del protocolo: lo recibe por referencia y quien
// maneja la conexion (el receiver) es quien tiene el socket y el Protocol.
class ServerDeserializer {
protected:
    using Handler = std::function<OperationDTO()>;
    using SubHandler = std::function<void(OperationDTO&)>;  // completa el DTO segun la sub-accion
    using SubDispatcher = std::unordered_map<uint8_t, SubHandler>;
    Protocol& protocol;
    DtoCodec dto_codec;
    std::unordered_map<uint8_t, Handler> actionDispatcher;

    // Busca la sub-accion del dto y deja que su handler lea los campos que faltan.
    static void dispatch_sub_action(const SubDispatcher& dispatcher, OperationDTO& dto,
                                    const std::string& error);

public:
    explicit ServerDeserializer(Protocol& protocol);
    ServerDeserializer(const ServerDeserializer&) = delete;
    ServerDeserializer& operator=(const ServerDeserializer&) = delete;
    ServerDeserializer(ServerDeserializer&&) = delete;
    ServerDeserializer& operator=(ServerDeserializer&&) = delete;
    OperationDTO deserialize(uint8_t domain);
    virtual ~ServerDeserializer() = default;
};

class SessionAdmin_SD: public ServerDeserializer {
public:
    explicit SessionAdmin_SD(Protocol& protocol);

    ~SessionAdmin_SD() override = default;
};

class Movement_SD: public ServerDeserializer {
public:
    explicit Movement_SD(Protocol& protocol);

    ~Movement_SD() override = default;
};

class Map_SD: public ServerDeserializer {
public:
    explicit Map_SD(Protocol& protocol);

    ~Map_SD() override = default;
};

class Interact_SD: public ServerDeserializer {
public:
    explicit Interact_SD(Protocol& protocol);

    ~Interact_SD() override = default;
};

class Chat_SD: public ServerDeserializer {
public:
    explicit Chat_SD(Protocol& protocol);

    ~Chat_SD() override = default;
};

class Settings_SD: public ServerDeserializer {
public:
    explicit Settings_SD(Protocol& protocol);

    ~Settings_SD() override = default;
};

// PROVISORIO

class DecreaseLife_SD: public ServerDeserializer {
public:
    explicit DecreaseLife_SD(Protocol& protocol);

    ~DecreaseLife_SD() override = default;
};

class DecreaseEnergy_SD: public ServerDeserializer {
public:
    explicit DecreaseEnergy_SD(Protocol& protocol);

    ~DecreaseEnergy_SD() override = default;
};

class IncreaseGold_SD: public ServerDeserializer {
public:
    explicit IncreaseGold_SD(Protocol& protocol);

    ~IncreaseGold_SD() override = default;
};

#endif
