#ifndef FORMATEADOR_H
#define FORMATEADOR_H
#include <cstdint>
#include <string>

#include "socket.h"

class Formateador {
private:
    // Representa el socket de la cual el protocolo leera y enviara bytes que representan
    // información.
    Socket socket;

public:
    // Constructor de la clase
    explicit Formateador(Socket socket);

    // Lee exactamente un byte del socket y lo convierte al endianess del host.
    uint8_t leerCadena1Byte();

    // Lee exactamente 2 bytes del socket y lo convierte al endianess del host.
    uint16_t leerCadena2Bytes();

    // Lee la cantidad de "char" especificada por parámetro para devolver un string con ellos y esa
    // longitud
    std::string leerString(uint16_t len);

    // Envia un byte al puerto determinado del socket.
    void enviarCadena1Byte(uint8_t cadena);

    // Convierte 2 bytes al endianess de la red y los envia al puerto determinado del host.
    void enviarCadena2Bytes(uint16_t cadena);

    // Envía un string al puerto determinado del host
    void enviarString(const std::string& cadena);

    // Destructor de la clase Formateador
    ~Formateador();
};

#endif
