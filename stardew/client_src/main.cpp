#include <cstdint>
#include <iostream>
#include <memory>
#include <QApplication>
#include "lobby/lobby_window.h"
#include "lobby/lobby_backend.h"
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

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
    std::cout << "Entraste a la partida como jugador " << player_id << "\n";
    // TODO: Game game(player_id, *protocol); game.execute();  (el Game SDL esta en dev)

    return qt_exit_code;
}
