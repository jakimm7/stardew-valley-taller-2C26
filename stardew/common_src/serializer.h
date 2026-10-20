#ifndef SEREALIZER_H
#define SEREALIZER_H

#include <cstdint>
#include <unordered_map>
#include <functional>
#include "socket.h"
#include "dtos.h"
#include "protocol.h"

class Serealizer {
protected:
    Protocol protocol;
    std::unordered_map<uint8_t, std::function<OperationDTO()>> actionDispatcher;
public:
    Serealizer(Socket&& socket);
    virtual OperationDTO serealize() = 0;
    virtual ~Serealizer() = default;
};

class GestionSesion: public Serealizer {
public:
    explicit GestionSesion(Socket&& socket);

    OperationDTO serealize() override;

    virtual ~GestionSesion() = default;
};

class Movimiento: public Serealizer {
public:
    using Serealizer::Serealizer;

    OperationDTO serealize() override;

    virtual ~Movimiento() = default;
};

class Mapa: public Serealizer {
public:
    using Serealizer::Serealizer;

    OperationDTO serealize() override;

    virtual ~Mapa() = default;
};

class Interactuar: public Serealizer {
public:
    using Serealizer::Serealizer;

    OperationDTO serealize() override;

    virtual ~Interactuar() = default;
};

class Chat: public Serealizer {
public:
    using Serealizer::Serealizer;

    OperationDTO serealize() override;

    virtual ~Chat() = default;
};

class Configuracion: public Serealizer {
public:
    using Serealizer::Serealizer;

    OperationDTO serealize() override;

    virtual ~Configuracion() = default;
};

#endif
