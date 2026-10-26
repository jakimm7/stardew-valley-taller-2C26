#include <iostream>
#include <QApplication>
#include "lobby/lobby_window.h"
#include "lobby/lobby_backend.h"
int main(int argc, char* argv[]) {
    // 1. Inicializa el entorno de Qt con los argumentos del sistema
    QApplication app(argc, argv);

    // 2. Instancia tu pantalla de lobby (asegurate de usar el nombre exacto de tu clase)
    lobby_backend backend;
    lobby_window window(backend);
    window.show();

    // 3. Cede el control al loop gráfico. El programa se queda acá hasta que la ventana se cierre.
    int qt_exit_code = app.exec();

    // 4. (Futuro) Acá es donde vas a arrancar SDL
    // Si la ventana se cerró porque el usuario entró a una partida con éxito,
    // extraés el socket de 'window', instanciás tu cliente SDL y le das Play.

    return qt_exit_code;
}
