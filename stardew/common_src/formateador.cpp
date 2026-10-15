#include "formateador.h"

#include <stdexcept>
#include <utility>

#include <arpa/inet.h>

#include "conexion_cerrada_e.h"

Formateador::Formateador(Socket socket): socket(std::move(socket)) {}

uint8_t Formateador::leerCadena1Byte() {
    uint8_t cadenaRetornada = 0;
    int bytesLeidos = socket.recvall(&cadenaRetornada, sizeof(cadenaRetornada));
    if (bytesLeidos == 0) {
        throw ConexionCerradaE();
    }

    return cadenaRetornada;
}

uint16_t Formateador::leerCadena2Bytes() {
    uint16_t cadenaRetornada = 0;
    int bytesLeidos = socket.recvall(&cadenaRetornada, sizeof(cadenaRetornada));
    if (bytesLeidos == 0) {
        throw ConexionCerradaE();
    }

    return ntohs(cadenaRetornada);
}

void Formateador::enviarCadena1Byte(uint8_t cadena) {
    int bytesEnviados = socket.sendall(&cadena, sizeof(cadena));
    if (bytesEnviados == 0) {
        throw ConexionCerradaE();
    }
}

void Formateador::enviarCadena2Bytes(uint16_t cadena) {
    uint16_t cadenaTraducida = htons(cadena);
    int bytesEnviados = socket.sendall(&cadenaTraducida, sizeof(cadenaTraducida));
    if (bytesEnviados == 0) {
        throw ConexionCerradaE();
    }
}

void Formateador::enviarString(const std::string& cadena) {
    if (cadena.empty()) {
        return;
    }
    int bytesEnviados = socket.sendall(cadena.data(), cadena.size());
    if (bytesEnviados == 0) {
        throw ConexionCerradaE();
    }
}

std::string Formateador::leerString(uint16_t lenCadena) {
    std::string resultado(lenCadena, '\0');
    if (lenCadena == 0) {
        return resultado;
    }
    int bytesLeidos = socket.recvall(resultado.data(), lenCadena);
    if (bytesLeidos == 0) {
        throw ConexionCerradaE();
    }
    return resultado;
}

Formateador::~Formateador { socket.shutdown(2); }


