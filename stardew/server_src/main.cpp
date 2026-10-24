#include <iostream>
#include <string>

#include "game_monitor.h"
#include "server.h"

int main() {
  try {
    Server server("8080");
    server.run();
    return 0;

  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  } catch (...) {
    return 1;
  }
}
