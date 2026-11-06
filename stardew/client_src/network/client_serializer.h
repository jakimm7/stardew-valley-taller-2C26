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
    // Handler que se guarda dentro del actionDispatcher que representa la funcion serializadora
    // según el byte que llega
    using Handler = std::function<void(const OperationDTO&)>;
    // Map de sub-accion -> handler que manda los campos extra de esa sub-accion
    using SubDispatcher = std::unordered_map<uint8_t, Handler>;

    Protocol& protocol;

    // Clase que resuelve funciones comunes de envio o recepción de entidades u objetos del juego
    DtoCodec dto_codec;

    // Map de funciones que guarda los handlers del serializador
    std::unordered_map<uint8_t, Handler> actionDispatcher;

    // Busca la sub-accion del dto y deja que su handler mande los campos que faltan.
    static void dispatch_sub_action(const SubDispatcher& dispatcher,
                                    const OperationDTO& operationDTO, const std::string& error);

    // Funciones que mandan 2 strings y 1 byte y luego 2 bytes llamando a su metodo correspondiente
    // en el protocolo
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

class DecreaseLife_CS: public ClientSerializer {
public:
    explicit DecreaseLife_CS(Protocol& protocol);

    ~DecreaseLife_CS() override = default;
};

class DecreaseEnergy_CS: public ClientSerializer {
public:
    explicit DecreaseEnergy_CS(Protocol& protocol);

    ~DecreaseEnergy_CS() override = default;
};

class IncreaseGold_CS: public ClientSerializer {
public:
    explicit IncreaseGold_CS(Protocol& protocol);

    ~IncreaseGold_CS() override = default;
};

#endif
