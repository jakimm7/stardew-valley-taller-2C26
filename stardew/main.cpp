#include "sdl_src/sdl_wrappers/game.h"

int main(int argc, char* argv[]) {
  if (argc != 2) {
    std::cerr << "Uso: ./cliente <1 o 2>\n";
    return 1;
  }

  int mi_id = std::stoi(argv[1]);

  try {
    Socket skt("127.0.0.1", "8080");

    ProtocolSdl protocolo(std::move(skt));

    Game app(mi_id, protocolo);
    app.execute();

  } catch (const std::exception& e) {
    std::cerr << "Error crítico: " << e.what() << '\n';
    return 1;
  }
  return 0;
}
