#include "client.h"

#include "../sdl_src/sdl_wrappers/game.h"
#include "lobby/lobby_theme.h"

Client::Client(int& argc, char* argv[]): qt_app(argc, argv) { LobbyTheme::apply_to_app(); }


int Client::run() {
    std::unique_ptr<ClientProtocol> session;
    std::string player_name;
    while (true) {
        const bool resuming = session != nullptr;
        auto backend = resuming ? std::make_unique<lobby_backend>(std::move(session)) :
                                  std::make_unique<lobby_backend>();
        auto window = std::make_unique<lobby_window>(*backend);
        if (resuming)
            window->resumeSession(player_name);
        bool entered_game = false;
        uint16_t player_id = 0;

        QObject::connect(window.get(), &lobby_window::gameStarted, window.get(),
                         [&](uint16_t, uint16_t id, uint8_t) {
                             entered_game = true;
                             player_id = id;
                             window->close();
                         });
        window->show();

        int qt_exit_code = qt_app.exec();
        if (!entered_game) {
            backend->notifyExitClient();
            return qt_exit_code;
        }

        player_name = window->playername();
        std::unique_ptr<ClientProtocol> protocol = backend->releaseProtocol();
        WorldMap world_map = backend->takeWorldMap();
        std::cout << "Mapa descargado: " << world_map.get_name() << " (" << world_map.zone_count()
                  << " zonas)\n";

        try {
            Game game(player_id, *protocol, world_map);
            if (!game.execute())
                return 0;
            session = std::move(protocol);
        } catch (const std::exception& error) {
            std::cerr << "Error del cliente: " << error.what() << '\n';
            return 1;
        }
    }
}
