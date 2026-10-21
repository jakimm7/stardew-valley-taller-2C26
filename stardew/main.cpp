#include "sdl_src/sdl_wrappers/game.h"

int main(int argc, char* argv[]) {
  if (argc != 2) {
    std::cerr << "Uso: ./cliente <1 o 2>\n";
    return 1;
  }

  int mi_id = std::stoi(argv[1]);

  try {
    Game app(mi_id);
    app.execute();

  } catch (std::exception& e) {
    std::cerr << "Error crítico en el cliente: " << e.what() << std::endl;
    return 1;
  }

  return 0;
}
