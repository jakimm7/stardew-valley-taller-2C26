#include <QApplication>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>

#include "../sdl_src/sdl_wrappers/game.h"
#include "lobby/lobby_backend.h"
#include "lobby/lobby_window.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    while (true) {
        lobby_backend backend;
        lobby_window window(backend);
        bool entered_game = false;
        uint16_t player_id = 0;
        QObject::connect(&window, &lobby_window::gameStarted, &window,
                         [&](uint16_t, uint16_t id, uint8_t) {
                             entered_game = true;
                             player_id = id;
                             window.close();
                         });
        window.show();

        int qt_exit_code = app.exec();
        if (!entered_game) {
            backend.notifyExitClient();
            return qt_exit_code;
        }

        std::unique_ptr<ClientProtocol> protocol = backend.releaseProtocol();
        WorldMap world_map = backend.takeWorldMap();
        std::cout << "Mapa descargado: " << world_map.get_name() << " (" << world_map.zone_count()
                  << " zonas)\n";

        try {
            Game game(player_id, *protocol);
            if (!game.execute())
                return 0;
        } catch (const std::exception& error) {
            std::cerr << "Error del cliente: " << error.what() << '\n';
            return 1;
        }
    }
}
