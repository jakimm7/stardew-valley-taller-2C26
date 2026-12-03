#include "protocol.h"

#include <utility>

#include <arpa/inet.h>
#include <sys/socket.h>

#include "connection_closed.h"
#include "liberror.h"
#include "protocol_constants.h"
#include "protocol_error.h"

using namespace Protocol_constants;

Protocol::Protocol(Socket&& socket): socket(std::move(socket)) {}

void Protocol::send_uint8(uint8_t value) { send_buffer.push_back(value); }

void Protocol::send_uint16(uint16_t value) {
    uint16_t bytes_be = htons(value);
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&bytes_be);
    send_buffer.insert(send_buffer.end(), bytes, bytes + sizeof(bytes_be));
}

void Protocol::send_string(const std::string& str) {
    if (str.size() > UINT16_MAX)
        throw ProtocolError("string de " + std::to_string(str.size()) +
                            " bytes: supera el maximo de un string corto");
    send_uint16(static_cast<uint16_t>(str.size()));
    send_buffer.insert(send_buffer.end(), str.begin(), str.end());
}

void Protocol::send_uint32(uint32_t value) {
    uint32_t bytes_be = htonl(value);
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&bytes_be);
    send_buffer.insert(send_buffer.end(), bytes, bytes + sizeof(bytes_be));
}

void Protocol::send_long_string(const std::string& str) {
    if (str.size() > MAX_LONG_STRING)
        throw ProtocolError("string de " + std::to_string(str.size()) + " bytes supera el maximo");
    send_uint32(static_cast<uint32_t>(str.size()));
    send_buffer.insert(send_buffer.end(), str.begin(), str.end());
}

void Protocol::flush() {
    if (send_buffer.empty())
        return;
    int sent_bytes = socket.sendall(send_buffer.data(), send_buffer.size());
    bool complete = (sent_bytes == static_cast<int>(send_buffer.size()));
    send_buffer.clear();
    if (!complete)
        throw ConnectionClosed();
}

void Protocol::discard_pending() { send_buffer.clear(); }

uint8_t Protocol::receive_uint8() {
    uint8_t value = 0;
    if (socket.recvall(&value, sizeof(value)) != sizeof(value))
        throw ConnectionClosed();
    return value;
}

uint16_t Protocol::receive_uint16() {
    uint16_t big_endian_value = 0;
    if (socket.recvall(&big_endian_value, sizeof(big_endian_value)) != sizeof(big_endian_value))
        throw ConnectionClosed();
    return ntohs(big_endian_value);
}

std::string Protocol::receive_string() {
    uint16_t length = receive_uint16();
    std::string str(length, '\0');

    if (socket.recvall(str.data(), length) != length)
        throw ConnectionClosed();
    return str;
}

uint32_t Protocol::receive_uint32() {
    uint32_t big_endian_value = 0;
    if (socket.recvall(&big_endian_value, sizeof(big_endian_value)) != sizeof(big_endian_value))
        throw ConnectionClosed();
    return ntohl(big_endian_value);
}

std::string Protocol::receive_long_string() {
    uint32_t length = receive_uint32();
    if (length > MAX_LONG_STRING)
        throw ProtocolError("string de " + std::to_string(length) + " bytes supera el maximo");

    std::string str(length, '\0');

    if (length > 0 && socket.recvall(str.data(), length) != static_cast<int>(length))
        throw ConnectionClosed();
    return str;
}

void Protocol::shutdown() {
    try {
        socket.shutdown(SHUT_RDWR);
    } catch (const LibError&) {
        // El otro lado ya habia cerrado la conexion
    }
}
