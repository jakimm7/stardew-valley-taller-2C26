//
// Created by lorenzopuchetta on 26/10/26.
//

#include "lobby_window.h"

#include <QHeaderView>
#include <QString>
#include <QIntValidator>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <string>
#include <vector>
#include <qt6/QtCore/qstring.h>
#include <sys/socket.h>

lobby_window::lobby_window(lobby_backend& backend, QWidget* parent): QMainWindow(parent), backend(backend) {
    stacked_widget = new QStackedWidget(this);
    setCentralWidget(stacked_widget);

    setupConnectPage();
    setupMainMenuPage();
    setupCreateRoomPage();
    setupJoinByCodePage();
    setupLoadGamePage();

    stacked_widget->setCurrentIndex(PAGE_CONNECT);
}

void lobby_window::setupConnectPage() {
    auto page = new QWidget();
    auto layout = new QVBoxLayout(page);
    input_player_name = new QLineEdit();
    input_player_name->setPlaceholderText("Your character name");
    input_player_name->setMaxLength(MAX_NAME_LEN);

    input_host = new QLineEdit("127.0.0.1");
    input_port = new QLineEdit("8080");
    input_port->setValidator(new QIntValidator(1, 65535, this));
    auto btn_connect = new QPushButton("Connect");

    layout->addStretch();
    layout->addWidget(new QLabel("Player name:"));
    layout->addWidget(input_player_name);
    layout->addWidget(new QLabel("Server IP:"));
    layout->addWidget(input_host);
    layout->addWidget(new QLabel("Port:"));
    layout->addWidget(input_port);
    layout->addWidget(btn_connect);
    layout->addStretch();

    connect(btn_connect, &QPushButton::clicked, this, [this]() {
        const std::string name = playername();
        const std::string ip = input_host->text().trimmed().toStdString();
        const std::string port = input_port->text().trimmed().toStdString();
        if (name.empty() || ip.empty() || port.empty()) {
            QMessageBox::warning(this, "Error", "Fill in the player name, the server and the port.");
            return;
        }
        try {
            backend.connectToServer(ip, port);
            stacked_widget->setCurrentIndex(PAGE_MAIN_MENU);
        } catch (const std::exception& error) {
            QMessageBox::warning(this, "Could not connect", QString("Couldnot connect to %1:%2\n%3")
                .arg(QString::fromStdString(ip), QString::fromStdString(port), QString::fromUtf8(error.what())));
        }
    });
    stacked_widget->addWidget(page);
}

void lobby_window::setupMainMenuPage() {
    auto page = new QWidget();
    auto layout = new QVBoxLayout(page);

    auto btn_new_game = new QPushButton("New Game");
    auto btn_load_game = new QPushButton("Load Game");
    auto btn_join_code = new QPushButton("Join with code");

    layout->addWidget(btn_new_game);
    layout->addWidget(btn_load_game);
    layout->addWidget(btn_join_code);

    connect(btn_new_game, &QPushButton::clicked, this, [this]() {
        runGuarded([this]() {
            refreshMapList();
            if (combo_maps->count() == 0) {
                QMessageBox::warning(this, "Error", "The server has no maps available.");
                return;
            }
            input_room_name->clear();
            stacked_widget->setCurrentIndex(PAGE_CREATE_ROOM);
        });
    });
    connect(btn_load_game, &QPushButton::clicked, this, [this]() {
        runGuarded([this]() {
            refreshRoomTable();
            stacked_widget->setCurrentIndex(PAGE_LOAD_GAME);
        });
    });
    connect(btn_join_code, &QPushButton::clicked, this, [this]() {
        input_join_code->clear();
        stacked_widget->setCurrentIndex(PAGE_JOIN_BY_CODE);
    });
    stacked_widget->addWidget(page);
}

void lobby_window::setupCreateRoomPage() {
    auto page = new QWidget();
    auto layout = new QVBoxLayout(page);

    input_room_name = new QLineEdit();
    input_room_name->setPlaceholderText("Name of the game");
    input_room_name->setMaxLength(MAX_NAME_LEN);

    combo_maps = new QComboBox();

    auto btn_create = new QPushButton("Create Game");
    auto btn_back = new QPushButton("Back Menu");

    layout->addWidget(new QLabel("Game name:"));
    layout->addWidget(input_room_name);
    layout->addWidget(new QLabel("Play Map:"));
    layout->addWidget(combo_maps);
    layout->addWidget(btn_create);
    layout->addWidget(btn_back);

    connect(btn_back, &QPushButton::clicked, this, [this]() {
        stacked_widget->setCurrentIndex(PAGE_MAIN_MENU);
    });

    connect(btn_create, &QPushButton::clicked, this, [this]() {
        const std::string &game_name = input_room_name->text().trimmed().toStdString();
        if (game_name.empty()) {
            QMessageBox::warning(this, "Error", "The game must have a name.");
            return;
        }
        runGuarded([this, game_name]() {
            const auto map_id = static_cast<uint8_t>(combo_maps->currentData().toUInt());
            enterGame(backend.createRoom(playername(), game_name, map_id));
        });
    });
    stacked_widget->addWidget(page);
}

void lobby_window::setupJoinByCodePage() {
    auto page = new QWidget();
    auto layout = new QVBoxLayout(page);

    input_join_code = new QLineEdit();
    input_join_code->setPlaceholderText("Ej: A5BPXZ");

    auto btn_join = new QPushButton("Join");
    auto btn_back = new QPushButton("Back");

    layout->addStretch();
    layout->addWidget(new QLabel("Enter the invitation code:"));
    layout->addWidget(input_join_code);
    layout->addWidget(btn_join);
    layout->addWidget(btn_back);
    layout->addStretch();

    connect(btn_back, &QPushButton::clicked, this, [this]() {
        stacked_widget->setCurrentIndex(PAGE_MAIN_MENU);
    });

    connect(btn_join, &QPushButton::clicked, this, [this]() {
        const std::string code = input_join_code->text().trimmed().toStdString();
        if (code.empty()) {
            QMessageBox::warning(this, "Error", "The code cannot be empty.");
            return;
        }
        runGuarded([this, code]() {
            enterGame(backend.joinRoom(code, playername()));
        });
    });
    stacked_widget->addWidget(page);
}

void lobby_window::setupLoadGamePage() {
    auto page = new QWidget();
    auto layout = new QVBoxLayout(page);

    table_rooms = new QTableWidget();
    table_rooms->setColumnCount(2);
    table_rooms->setHorizontalHeaderLabels({"Game", "Players"});
    table_rooms->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_rooms->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_rooms->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    auto btn_load = new QPushButton("Load Game");
    auto btn_back = new QPushButton("Back");

    layout->addWidget(new QLabel("Your Saved Games:"));
    layout->addWidget(table_rooms);
    layout->addWidget(btn_load);
    layout->addWidget(btn_back);

    connect(btn_back, &QPushButton::clicked, this, [this]() {
        stacked_widget->setCurrentIndex(PAGE_MAIN_MENU);
    });

    connect(btn_load, &QPushButton::clicked, this, [this]() {
        const int row = table_rooms->currentRow();
        if (row < 0) return;
        const auto game_id = static_cast<uint16_t>(table_rooms->item(row, 0)->data(Qt::UserRole).toUInt());
        runGuarded([this, game_id]() { enterGame(backend.loadRoom(game_id)); });
    });
    stacked_widget->addWidget(page);
}

void lobby_window::refreshMapList() {
    combo_maps->clear();
    for (const MapInfoDTO& map: backend.getMapList()) {
        combo_maps->addItem(QString::fromStdString(map.name),
                            (map.map_id));
    }
}

void lobby_window::refreshRoomTable() {
    const std::vector<GameInfoDTO> games = backend.getRoomList(playername());
    table_rooms->setRowCount(0);

    for (const auto& game: games) {
        const int row = table_rooms->rowCount();
        table_rooms->insertRow(row);

        auto name_item = new QTableWidgetItem(QString::fromStdString(game.game_name));
        name_item->setData(Qt::UserRole, static_cast<unsigned int>(game.game_id));
        table_rooms->setItem(row, 0, name_item);
        table_rooms->setItem(row, 1, new QTableWidgetItem(QString::number(static_cast<int>(game.players_count))));
    }
}

void lobby_window::enterGame(const JoinResults& result) {
    if (!result.ok) {
        QMessageBox::warning(this, "Could not enter the game", QString::fromStdString(result.message));
        return;
    }
    emit gameStarted(result.game_id, result.player_id, result.map_id);
}

void lobby_window::runGuarded(const std::function<void()>& action) {
    try {
        action();
    } catch (const std::exception& error) {
        handleConnectionLost(error);
    }
}

void lobby_window::handleConnectionLost(const std::exception& error) {
    QMessageBox::critical(this, "Connection Lost", QString::fromUtf8(error.what()));
    backend.disconnect();
    stacked_widget->setCurrentIndex(PAGE_CONNECT);
}

std::string lobby_window::playername() const {
    return input_player_name->text().trimmed().toStdString();
}
