//
// Created by lorenzopuchetta on 26/10/26.
//

#include "lobby_window.h"

#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIntValidator>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>
#include <array>
#include <string>
#include <vector>

namespace {
    struct LayerMeta {
        uint8_t layer_id;
        const char* label;
        uint16_t max_options;
    };
    constexpr std::array<LayerMeta, Protocol_constants::SKIN_LAYER_COUNT> LAYER_CONFIG = {
        {
            {Protocol_constants::LAYER_BODY, "Body / Skin Tone", 8 },
            {Protocol_constants::LAYER_PANTS, "Pants / Bottom", 8},
            {Protocol_constants::LAYER_SHIRT, "Shirt / Top", 16},
            {Protocol_constants::LAYER_ACCESSORY, "Accessory", 29},
            {Protocol_constants::LAYER_HAIR, "Hairstyle", 16},
            {Protocol_constants::LAYER_HAT, "Hat", 13},
        }};
}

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
            QMessageBox::warning(
                this, "Could not connect",
                QString("Could not connect to %1:%2\n%3")
                    .arg(QString::fromStdString(ip),
                         QString::fromStdString(port),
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
            resetSkinSelection();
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

    auto custom_group = new QGroupBox("Customize Character");
    auto custom_layout = new QHBoxLayout(custom_group);

    lbl_skin_preview = new QLabel();
    lbl_skin_preview->setFixedSize(120, 180);
    lbl_skin_preview->setAlignment(Qt::AlignCenter);
    lbl_skin_preview->setStyleSheet(
        "QLabel { background-color: #1e1e2e; border: 1px solid #555; border-radius: 6px; }");
    custom_layout->addWidget(lbl_skin_preview);

    auto selectors_grid = new QGridLayout();
    for (size_t i = 0; i < Protocol_constants::SKIN_LAYER_COUNT; ++i) {
        const uint8_t layer_id = LAYER_CONFIG[i].layer_id;
        auto lbl_title = new QLabel(LAYER_CONFIG[i].label);
        auto btn_prev = new QPushButton("<");
        btn_prev->setFixedWidth(32);
        auto lbl_val = new QLabel("0");
        lbl_val->setAlignment(Qt::AlignCenter);
        lbl_val->setMinimumWidth(40);
        auto btn_next = new QPushButton(">");
        btn_next->setFixedWidth(32);

        lbl_layer_values[layer_id] = lbl_val;

        int row = static_cast<int>(i);
        selectors_grid->addWidget(lbl_title, row, 0);
        selectors_grid->addWidget(btn_prev, row, 1);
        selectors_grid->addWidget(lbl_val, row, 2);
        selectors_grid->addWidget(btn_next, row, 3);

        connect(btn_prev, &QPushButton::clicked, this, [this, i, layer_id]() {
            const uint16_t max_opt = LAYER_CONFIG[i].max_options;
            current_custo_ids[layer_id] =
                (current_custo_ids[layer_id] == 0)
                    ? static_cast<uint16_t>(max_opt - 1)
                    : static_cast<uint16_t>(current_custo_ids[layer_id] - 1);
            updateSkinPreview();
        });

        connect(btn_next, &QPushButton::clicked, this, [this, i, layer_id]() {
            const uint16_t max_opt = LAYER_CONFIG[i].max_options;
            current_custo_ids[layer_id] =
                static_cast<uint16_t>((current_custo_ids[layer_id] + 1) % max_opt);
            updateSkinPreview();
        });
    }
    custom_layout->addLayout(selectors_grid, 1);

    updateSkinPreview();

    btn_confirm_setup = new QPushButton("Create Game");
    auto btn_back = new QPushButton("Back Menu");

    layout->addWidget(farm_container);
    layout->addWidget(custom_group);
    layout->addWidget(btn_confirm_setup);
    layout->addWidget(btn_back);

    connect(btn_back, &QPushButton::clicked, this, [this]() {
        stacked_widget->setCurrentIndex(is_joining_by_code ? PAGE_JOIN_BY_CODE : PAGE_MAIN_MENU);
    });

    connect(btn_confirm_setup, &QPushButton::clicked, this, [this]() {
        const std::vector<SkinLayerDTO> selected_skin = buildSelectedSkin();

        if (!is_joining_by_code) {
            const std::string game_name = input_room_name->text().trimmed().toStdString();
            if (game_name.empty()) {
                QMessageBox::warning(this, "Error", "The game must have a name.");
                return;
            }
            runGuarded([this, game_name, selected_skin]() {
                const auto map_id = static_cast<uint8_t>(combo_maps->currentData().toUInt());
                enterGame(backend.createRoom(playername(), game_name, map_id, selected_skin));
            });
        } else {
            const std::string code = input_join_code->text().trimmed().toStdString();
            runGuarded([this, code, selected_skin]() {
                enterGame(backend.joinRoom(code, playername(), selected_skin));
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

    connect(btn_back, &QPushButton::clicked, this, [this]() {
        stacked_widget->setCurrentIndex(PAGE_MAIN_MENU);
    });

    connect(btn_join, &QPushButton::clicked, this, [this]() {
        const std::string code = input_join_code->text().trimmed().toStdString();
        if (code.empty()) {
            QMessageBox::warning(this, "Error", "The code cannot be empty.");
            return;
        }
        is_joining_by_code = true;
        farm_container->setVisible(false);
        btn_confirm_setup->setText("Join Game");
        resetSkinSelection();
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

    connect(btn_back, &QPushButton::clicked, this, [this]() {
        stacked_widget->setCurrentIndex(PAGE_MAIN_MENU);
    });

    connect(btn_load, &QPushButton::clicked, this, [this]() {
        const int row = table_rooms->currentRow();
        if (row < 0) return;
        const auto game_id =
            static_cast<uint16_t>(table_rooms->item(row, 0)->data(Qt::UserRole).toUInt());
        runGuarded([this, game_id]() { enterGame(backend.loadRoom(game_id)); });
    });
    stacked_widget->addWidget(page);
}

void lobby_window::refreshMapList() {
    combo_maps->clear();
    for (const MapInfoDTO& map : backend.getMapList()) {
        combo_maps->addItem(QString::fromStdString(map.name), (map.map_id));
    }
}

void lobby_window::refreshRoomTable() {
    const std::vector<GameInfoDTO> games = backend.getRoomList(playername());
    table_rooms->setRowCount(0);

    for (const auto& game : games) {
        const int row = table_rooms->rowCount();
        table_rooms->insertRow(row);

        auto name_item = new QTableWidgetItem(QString::fromStdString(game.game_name));
        name_item->setData(Qt::UserRole, static_cast<unsigned int>(game.game_id));
        table_rooms->setItem(row, 0, name_item);

        table_rooms->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(game.char_name)));

        auto avatar_item = new QTableWidgetItem();
        avatar_item->setIcon(QIcon(getCustomSkinPixmap(game.skin)));
        table_rooms->setItem(row, 2, avatar_item);

        QString is_mp = game.is_multiplayer ? "Multiplayer" : "Singleplayer";
        table_rooms->setItem(row, 3, new QTableWidgetItem(is_mp));
    }
}

std::vector<SkinLayerDTO> lobby_window::buildSelectedSkin() const {
    std::vector<SkinLayerDTO> skin;
    skin.reserve(Protocol_constants::SKIN_LAYER_COUNT);
    for (const auto& meta : LAYER_CONFIG) {
        skin.push_back({meta.layer_id, current_custo_ids[meta.layer_id]});
    }
    return skin;
}

void lobby_window::resetSkinSelection() {
    current_custo_ids.fill(0);
    updateSkinPreview();
}

QPixmap lobby_window::getCustomSkinPixmap(const std::vector<SkinLayerDTO>& skin) const {
    std::array<uint16_t, Protocol_constants::SKIN_LAYER_COUNT> ids = {0, 0, 0, 0, 0, 0};
    for (const auto& layer : skin) {
        if (layer.layer_id < Protocol_constants::SKIN_LAYER_COUNT) {
            ids[layer.layer_id] = layer.custo_id;
        }
    }
    return getCustomSkinPixmap(ids);
}

QPixmap lobby_window::getCustomSkinPixmap(
    const std::array<uint16_t, Protocol_constants::SKIN_LAYER_COUNT>& custo_ids) const {
    auto get_sheet = [](const QString& filename) -> const QPixmap& {
        static QMap<QString, QPixmap> cache;
        auto it = cache.find(filename);
        if (it != cache.end()) {
            return it.value();
        }

        const QStringList base_paths = {
            "assets/img/Characters/StardewValley/",
            "../assets/img/Characters/StardewValley/",
            "../../assets/img/Characters/StardewValley/",
            "/stardew/assets/img/Characters/StardewValley/"
        };

        QPixmap loaded;
        for (const QString& base : base_paths) {
            if (loaded.load(base + filename)) {
                break;
            }
        }
        return cache.insert(filename, loaded).value();
    };

    const QPixmap& base_sheet = get_sheet("StardewValley_Character_Farmer Base.png");
    const QPixmap& pants_sheet = get_sheet("StardewValley_Character_Pants.png");
    const QPixmap& shirt_sheet = get_sheet("StardewValley_Character_Shirts.png");
    const QPixmap& acc_sheet = get_sheet("StardewValley_Character_Accessories.png");
    const QPixmap& hair_sheet = get_sheet("StardewValley_Character_Hairstyles.png");
    const QPixmap& hat_sheet = get_sheet("StardewValley_Character_Hats.png");

    QPixmap canvas(20, 36);
    canvas.fill(Qt::transparent);
    QPainter p(&canvas);

    constexpr int OX = 2;
    constexpr int OY = 4;

    int body_origin_x = 0;
    int body_origin_y = 0;
    if (!base_sheet.isNull()) {
        const uint16_t body_idx = custo_ids[Protocol_constants::LAYER_BODY] % 8;
        constexpr int BLOCK_W = 288;
        const int block_h = base_sheet.height() / 2;

        body_origin_x = (body_idx % 4) * BLOCK_W;
        body_origin_y = (body_idx / 4) * block_h;

        if (body_origin_x + 16 <= base_sheet.width() && body_origin_y + 32 <= base_sheet.height()) {
            p.drawPixmap(OX, OY, base_sheet.copy(body_origin_x, body_origin_y, 16, 32));
        }
    }

    if (!pants_sheet.isNull()) {
        constexpr int PANTS_BLOCK_W = 192;
        constexpr int PANTS_BLOCK_H = 672;
        const int cols = std::max(1, pants_sheet.width() / PANTS_BLOCK_W);
        const uint16_t pants_idx = custo_ids[Protocol_constants::LAYER_PANTS];

        const int px = (pants_idx % cols) * PANTS_BLOCK_W;
        const int py = (pants_idx / cols) * PANTS_BLOCK_H;
        if (px + 16 <= pants_sheet.width() && py + 32 <= pants_sheet.height()) {
            p.drawPixmap(OX, OY, pants_sheet.copy(px, py, 16, 32));
        }
    }

    if (!shirt_sheet.isNull()) {
        constexpr int SHIRT_COLS = 16;
        const uint16_t shirt_idx = custo_ids[Protocol_constants::LAYER_SHIRT];
        const int sx = (shirt_idx % SHIRT_COLS) * 8;
        const int sy = (shirt_idx / SHIRT_COLS) * 32;

        if (sx + 8 <= shirt_sheet.width() && sy + 8 <= shirt_sheet.height()) {
            p.drawPixmap(OX + 4, OY + 15, shirt_sheet.copy(sx, sy, 8, 8));
        }
    }

    if (!base_sheet.isNull()) {
        if (body_origin_x + 96 + 16 <= base_sheet.width() && body_origin_y + 32 <= base_sheet.height()) {
            p.drawPixmap(OX, OY, base_sheet.copy(body_origin_x + 96, body_origin_y, 16, 32));
        }
    }

    if (!acc_sheet.isNull() && custo_ids[Protocol_constants::LAYER_ACCESSORY] > 0) {
        const uint16_t acc_idx = custo_ids[Protocol_constants::LAYER_ACCESSORY] - 1;
        constexpr int ACC_COLS = 8;
        const int ax = (acc_idx % ACC_COLS) * 16;
        const int ay = (acc_idx / ACC_COLS) * 32;

        if (ax + 16 <= acc_sheet.width() && ay + 16 <= acc_sheet.height()) {
            p.drawPixmap(OX, OY + 2, acc_sheet.copy(ax, ay, 16, 16));
        }
    }

    if (!hair_sheet.isNull()) {
        constexpr int HAIR_COLS = 8;
        const uint16_t hair_idx = custo_ids[Protocol_constants::LAYER_HAIR];
        const int hx = (hair_idx % HAIR_COLS) * 16;
        const int hy = (hair_idx / HAIR_COLS) * 96;

        if (hx + 16 <= hair_sheet.width() && hy + 32 <= hair_sheet.height()) {
            p.drawPixmap(OX, OY, hair_sheet.copy(hx, hy, 16, 32));
        }
    }

    if (!hat_sheet.isNull() && custo_ids[Protocol_constants::LAYER_HAT] > 0) {
        const uint16_t hat_idx = custo_ids[Protocol_constants::LAYER_HAT] - 1;
        constexpr int HAT_COLS = 12;
        const int tx = (hat_idx % HAT_COLS) * 20;
        const int ty = (hat_idx / HAT_COLS) * 80;

        if (tx + 20 <= hat_sheet.width() && ty + 20 <= hat_sheet.height()) {
            p.drawPixmap(0, 0, hat_sheet.copy(tx, ty, 20, 20));
        }
    }

    p.end();
    return canvas.scaled(100, 180, Qt::KeepAspectRatio, Qt::FastTransformation);
}

void lobby_window::updateSkinPreview() {
    for (size_t i = 0; i < Protocol_constants::SKIN_LAYER_COUNT; ++i) {
        if (lbl_layer_values[i]) {
            lbl_layer_values[i]->setText(QString::number(current_custo_ids[i]));
        }
    }
    if (lbl_skin_preview) {
        lbl_skin_preview->setPixmap(getCustomSkinPixmap(current_custo_ids));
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
