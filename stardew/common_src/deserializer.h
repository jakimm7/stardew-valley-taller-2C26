#ifndef DESERIALIZER_H
#define DESERIALIZER_H

#include <cstdint>
#include <functional>
#include <unordered_map>

#include "dtos.h"
#include "protocol.h"

// El deserializador no es dueño del protocolo: lo recibe por referencia y quien
// maneja la conexion (el receiver) es quien tiene el socket y el Protocol.
class Deserializer {
 protected:
  using Handler = std::function<OperationDTO(Protocol&)>;

  Protocol& protocol;
  std::unordered_map<uint8_t, Handler> actionDispatcher;

  static OperationDTO build_2_bytes_dto(Protocol& protocol, uint8_t domain,
                                        uint8_t action);

 public:
  explicit Deserializer(Protocol& shared_protocol);
  OperationDTO deserialize();
  virtual ~Deserializer() = default;
};

class SesionAdmin : public Deserializer {
 public:
  explicit SesionAdmin(Protocol& shared_protocol);

  ~SesionAdmin() override = default;
};

class Movement : public Deserializer {
 public:
  explicit Movement(Protocol& shared_protocol);

  ~Movement() override = default;
};

class Map : public Deserializer {
 public:
  explicit Map(Protocol& protocol);

  ~Map() override = default;
};

class Interact : public Deserializer {
 public:
  explicit Interact(Protocol& protocol);

  ~Interact() override = default;
};

class Chat : public Deserializer {
 public:
  explicit Chat(Protocol& protocol);

  ~Chat() override = default;
};

class Settings : public Deserializer {
 public:
  explicit Settings(Protocol& protocol);

  ~Settings() override = default;
};

#endif
