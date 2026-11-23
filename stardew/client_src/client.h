#ifndef CLIENT_H
#define CLIENT_H

#include <QApplication>
#include <cstdint>
#include <memory>

#include "lobby/lobby_backend.h"
#include "lobby/lobby_window.h"

class Client {
private:
    QApplication qt_app;

public:
    Client(int& argc, char* argv[]);

    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
    Client(Client&&) = default;
    Client& operator=(Client&&) = default;

    int run();
};

#endif
