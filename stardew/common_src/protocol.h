#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <cstdint>
#include <string>
#include <vector>

#include "socket.h"

class Protocol {
 protected:
  Socket socket;

 public:
  explicit Protocol(Socket socket);

  Protocol(const Protocol& other) = delete;
  Protocol& operator=(const Protocol& other) = delete;

  Protocol(Protocol&& other) = default;
  Protocol& operator=(Protocol&& other) = default;

  void send_uint8(const uint8_t& value);
  uint8_t receive_uint8();

  void send_uint16(const uint16_t& value);
  uint16_t receive_uint16();

  void send_string(const std::string& str);
  std::string receive_string();

  void shutdown();

  virtual ~Protocol();
};

#endif
