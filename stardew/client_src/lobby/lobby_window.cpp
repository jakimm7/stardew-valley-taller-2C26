//
// Created by lorenzopuchetta on 26/10/26.
//

#include "lobby_window.h"

#include <QHeaderView>
#include <QIntValidator>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>
#include <string>
#include <vector>

#include <qt6/QtCore/qstring.h>
#include <sys/socket.h>

lobby_window::lobby_window(lobby_backend& backend, QWidget* parent):
        QMainWindow(parent), backend(backend) {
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
            QMessageBox::warning(this, "Error",
                                 "Fill in the player name, the server and the port.");
            return;
        }
        try {
            backend.connectToServer(ip, port);
            stacked_widget->setCurrentIndex(PAGE_MAIN_MENU);
        } catch (const std::exception& error) {
            QMessageBox::warning(
                    this, "Could not connect",
                    QString("Couldnot connect to %1:%2\n%3")
                            .arg(QString::fromStdString(ip), QString::fromStdString(port),
                                 QString::fromUtf8(error.what())));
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
            is_joining_by_code = false;
            farm_container->setVisible(true);
            btn_confirm_setup->setText("Create Game");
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

    farm_container = new QWidget();
    auto farm_layout = new QVBoxLayout(farm_container);
    farm_layout->setContentsMargins(0, 0, 0, 0);

    input_room_name = new QLineEdit();
    input_room_name->setPlaceholderText("Name of the game");
    input_room_name->setMaxLength(MAX_NAME_LEN);
    combo_maps = new QComboBox();

    farm_layout->addWidget(new QLabel("Game name:"));
    farm_layout->addWidget(input_room_name);
    farm_layout->addWidget(new QLabel("Play Map:"));
    farm_layout->addWidget(combo_maps);

    lbl_skin_preview = new QLabel();
    lbl_skin_preview->setAlignment(Qt::AlignCenter);
    auto skin_controls = new QHBoxLayout();
    auto btn_prev_skin = new QPushButton("<");
    auto btn_next_skin = new QPushButton(">");
    skin_controls->addWidget(btn_prev_skin);
    skin_controls->addWidget(lbl_skin_preview);
    skin_controls->addWidget(btn_next_skin);
    updateSkinPreview();

    btn_confirm_setup = new QPushButton("Create Game");
    auto btn_back = new QPushButton("Back Menu");

    layout->addWidget(farm_container);
    layout->addWidget(new QLabel("Customize Character:"));
    layout->addLayout(skin_controls);
    layout->addWidget(btn_confirm_setup);
    layout->addWidget(btn_back);

    connect(btn_prev_skin, &QPushButton::clicked, this, [this]() {
        current_skin_id = (current_skin_id == 0) ? 2 : current_skin_id - 1;
        updateSkinPreview();
    });

    connect(btn_next_skin, &QPushButton::clicked, this, [this]() {
        current_skin_id = (current_skin_id + 1) % 3;
        updateSkinPreview();
    });

    connect(btn_back, &QPushButton::clicked, this, [this]() {
        stacked_widget->setCurrentIndex(is_joining_by_code ? PAGE_JOIN_BY_CODE : PAGE_MAIN_MENU);
    });

    connect(btn_confirm_setup, &QPushButton::clicked, this, [this]() {
        if (!is_joining_by_code) {
            const std::string game_name = input_room_name->text().trimmed().toStdString();
            if (game_name.empty()) {
                QMessageBox::warning(this, "Error", "The game must have a name.");
                return;
            }
            runGuarded([this, game_name]() {
                const auto map_id = static_cast<uint8_t>(combo_maps->currentData().toUInt());
                enterGame(backend.createRoom(playername(), game_name, map_id, current_skin_id));
            });
        } else {
            const std::string code = input_join_code->text().trimmed().toStdString();
            runGuarded([this, code]() {
                enterGame(backend.joinRoom(code, playername(), current_skin_id));
            });
        }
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

    connect(btn_back, &QPushButton::clicked, this,
            [this]() { stacked_widget->setCurrentIndex(PAGE_MAIN_MENU); });

    connect(btn_join, &QPushButton::clicked, this, [this]() {
        const std::string code = input_join_code->text().trimmed().toStdString();
        if (code.empty()) {
            QMessageBox::warning(this, "Error", "The code cannot be empty.");
            return;
        }
        is_joining_by_code = true;
        farm_container->setVisible(false);
        btn_confirm_setup->setText("Join Game");
        current_skin_id = 0;
        updateSkinPreview();
        stacked_widget->setCurrentIndex(PAGE_CREATE_ROOM);
    });
    stacked_widget->addWidget(page);
}

void lobby_window::setupLoadGamePage() {
    auto page = new QWidget();
    auto layout = new QVBoxLayout(page);

    table_rooms = new QTableWidget();
    table_rooms->setColumnCount(4);
    table_rooms->setHorizontalHeaderLabels({"Game", "Character", "Avatar", "Multiplayer"});
    table_rooms->setIconSize(QSize(32, 32));
    table_rooms->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_rooms->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_rooms->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    auto btn_load = new QPushButton("Load Game");
    auto btn_back = new QPushButton("Back");

    layout->addWidget(new QLabel("Your Saved Games:"));
    layout->addWidget(table_rooms);
    layout->addWidget(btn_load);
    layout->addWidget(btn_back);

    connect(btn_back, &QPushButton::clicked, this,
            [this]() { stacked_widget->setCurrentIndex(PAGE_MAIN_MENU); });

    connect(btn_load, &QPushButton::clicked, this, [this]() {
        const int row = table_rooms->currentRow();
        if (row < 0)
            return;
        const auto game_id =
                static_cast<uint16_t>(table_rooms->item(row, 0)->data(Qt::UserRole).toUInt());
        runGuarded([this, game_id]() { enterGame(backend.loadRoom(game_id)); });
    });
    stacked_widget->addWidget(page);
}

void lobby_window::refreshMapList() {
    combo_maps->clear();
    for (const MapInfoDTO& map: backend.getMapList()) {
        combo_maps->addItem(QString::fromStdString(map.name), (map.map_id));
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

        table_rooms->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(game.char_name)));

        // 3. Imagen del personaje de esa partida
        auto avatar_item = new QTableWidgetItem();
        avatar_item->setIcon(QIcon(getSkinPixmap(game.skin_id)));
        table_rooms->setItem(row, 2, avatar_item);

        // 4. Si la partida es o no multiplayer
        QString is_mp = game.is_multiplayer ? "Multiplayer" : "Singleplayer";
        table_rooms->setItem(row, 3, new QTableWidgetItem(is_mp));
    }
}

QPixmap lobby_window::getSkinPixmap(uint8_t skin_id) const {
    QPixmap pix(48, 48);
    if (skin_id == 0)
        pix.fill(Qt::cyan);
    else if (skin_id == 1)
        pix.fill(Qt::magenta);
    else
        pix.fill(Qt::yellow);
    return pix;
}

void lobby_window::updateSkinPreview() {
    if (lbl_skin_preview) {
        lbl_skin_preview->setPixmap(getSkinPixmap(current_skin_id));
    }
}

void lobby_window::enterGame(const JoinResults& result) {
    if (!result.ok) {
        QMessageBox::warning(this, "Could not enter the game",
                             QString::fromStdString(result.message));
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
