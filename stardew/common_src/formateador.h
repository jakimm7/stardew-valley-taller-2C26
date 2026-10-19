#ifndef SOCKET_INTERFACE_H
#define SOCKET_INTERFACE_H
#include <cstdint>
#include <string>
#include "socket.h"

class SocketInterface {
private:
    // Representa el socket de la cual el protocolo leera y enviara bytes que representan
    // información.
    Socket socket;

public:
    // Constructor de la clase
    explicit SocketInterface(Socket socket);

    // Lee exactamente un byte del socket y lo convierte al endianess del host.
    uint8_t read1Byte();

    // Lee exactamente 2 bytes del socket y lo convierte al endianess del host.
    uint16_t read2Bytes();

    // Lee la cantidad de "char" especificada por parámetro para devolver un string con ellos y esa
    // longitud
    std::string readString(uint16_t len);

    // Envia un byte al puerto determinado del socket.
    void send1Byte(uint8_t cadena);

    // Convierte 2 bytes al endianess de la red y los envia al puerto determinado del host.
    void send2Bytes(uint16_t cadena);

    // Envía un string al puerto determinado del host
    void sendString(const std::string& cadena);

    // Destructor de la clase Formateador
    ~SocketInterface();
};

#endif
