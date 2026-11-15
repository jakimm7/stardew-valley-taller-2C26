#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <cstdint>
#include <string>
#include <vector>

#include "socket.h"

class Protocol {
protected:
    Socket socket;
    std::vector<uint8_t> send_buffer;

public:
    explicit Protocol(Socket&& socket);

    Protocol(const Protocol& other) = delete;
    Protocol& operator=(const Protocol& other) = delete;

    void send_uint8(const uint8_t& value);
    void send_uint16(const uint16_t& value);
    void send_string(const std::string& str);
    void send_uint32(const uint32_t& value);
    void send_long_string(const std::string& str);

    void flush(); // manda el msj armado de una
    void discard_pending();

    uint8_t receive_uint8();
    uint16_t receive_uint16();
    std::string receive_string();
    uint32_t receive_uint32();
    std::string receive_long_string();

    void shutdown();

    virtual ~Protocol();
};

#endif