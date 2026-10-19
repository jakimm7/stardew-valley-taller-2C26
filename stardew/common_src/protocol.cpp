#include "protocol.h"

#include <stdexcept>
#include <utility>

#include <arpa/inet.h>

#include "conexion_closed.h"
#include "connection_closed.h"

Protocol::Protocol(Socket socket): socket(std::move(socket)) {}

uint8_t Protocol::read1Byte() {
    uint8_t returnedByte = 0;
    int readBytes = socket.recvall(&returnedByte, sizeof(returnedByte));
    if (readBytes == 0) {
        throw ConnectionClosed();
    }

    return returnedByte;
}

uint16_t Protocol::read2Bytes() {
    uint16_t returnedBytes = 0;
    int readBytes = socket.recvall(&returnedBytes, sizeof(returnedBytes));
    if (readBytes == 0) {
        throw ConnectionClosed();
    }

    return ntohs(returnedBytes);
}

std::string Protocol::readString(uint16_t stringSize) {
    std::string returnedString(stringSize, '\0');
    if (stringSize == 0) {
        return returnedString;
    }
    int readBytes = socket.recvall(returnedString.data(), returnedString);
    if (readBytes == 0) {
        throw ConnectionClosed();
    }
    return returnedString;
}

void Protocol::send1Byte(uint8_t byte) {
    int sendedBytes = socket.sendall(&byte, sizeof(byte));
    if (sendedBytes == 0) {
        throw ConnectionClosed();
    }
}

void Protocol::send2Bytes(uint16_t bytes) {
    uint16_t translatedBytes = htons(bytes);
    int sendedBytes = socket.sendall(&translatedBytes, sizeof(translatedBytes));
    if (sendedBytes == 0) {
        throw ConnectionClosed();
    }
}

void Protocol::sendString(const std::string& string) {
    if (string.empty()) {
        return;
    }
    int sendedBytes = socket.sendall(string.data(), string.size());
    if (sendedBytes == 0) {
        throw ConnectionClosed();
    }
}

Protocol::~Protocol() {}
