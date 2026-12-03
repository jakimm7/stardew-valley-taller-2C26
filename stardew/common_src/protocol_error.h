#ifndef PROTOCOL_ERROR_H
#define PROTOCOL_ERROR_H

#include <cstdint>
#include <stdexcept>
#include <string>

class ProtocolError: public std::runtime_error {
public:
    explicit ProtocolError(const std::string& message):
            std::runtime_error("Protocol Error: " + message) {}

    static ProtocolError unknown_domain(uint8_t domain) {
        return ProtocolError("dominio desconocido " + std::to_string(domain));
    }

    static ProtocolError unknown_action(uint8_t domain, uint8_t action) {
        return ProtocolError("accion " + std::to_string(action) + " desconocida en el dominio " +
                             std::to_string(domain));
    }
};

#endif