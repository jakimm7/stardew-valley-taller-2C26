//
// Created by lorenzopuchetta on 26/10/26.
//

#include "lobby_window.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIntValidator>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QString>
#include <QVBoxLayout>
#include <string>
#include <vector>

#include "lobby_theme.h"
#include "menu_background.h"
#include "skin_render.h"


lobby_window::lobby_window(lobby_backend& backend, QWidget* parent):
        QMainWindow(parent), backend(backend) {
    auto* background = new MenuBackground(this);
    setCentralWidget(background);
    // Redimensionable (y maximizable): el fondo se reescala y los paneles quedan centrados.
    // El tamaño inicial es tambien el minimo, para que los paneles siempre entren.
    resize(WINDOW_WIDTH, WINDOW_HEIGHT);
    setMinimumSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    auto* fullscreen = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(fullscreen, &QShortcut::activated, this, [this]() {
        setWindowState(windowState() ^ Qt::WindowFullScreen);
    });
    setStyleSheet(LobbyTheme::style_sheet());

    auto* logo = new QLabel();
    logo->setPixmap(QPixmap(LobbyTheme::TITLE_LOGO));
    title_board = logo;
    panel = new QFrame();
    panel->setObjectName("lobbyPanel");
    panel->setFixedWidth(PANEL_WIDTH);
    auto* panel_layout = new QVBoxLayout(panel);
    stacked_widget = new QStackedWidget();
    panel_layout->addWidget(stacked_widget);

    main_menu_bar = new QWidget();
    main_menu_bar->setObjectName("mainMenuBar");

    auto* root = new QVBoxLayout(background);
    root->addStretch(2);
    root->addWidget(title_board, 0, Qt::AlignHCenter);
    root->addSpacing(12);
    root->addWidget(panel, 0, Qt::AlignHCenter);
    root->addStretch(3);
    root->addWidget(main_menu_bar, 0, Qt::AlignHCenter);
    root->addSpacing(28);

    setupConnectPage();
    setupMainMenuPage();
    setupCreateRoomPage();
    setupJoinByCodePage();
    setupLoadGamePage();

    showPage(PAGE_CONNECT);
    ambience = std::make_unique<LobbyAmbience>();
}

void lobby_window::setupConnectPage() {
    auto page = new QWidget();
    auto layout = new QVBoxLayout(page);
    input_player_name = new QLineEdit();
    input_player_name->setPlaceholderText("Nombre");
    input_player_name->setMaxLength(MAX_NAME_LEN);

    input_host = new QLineEdit(DEFAULT_HOST);
    input_port = new QLineEdit(DEFAULT_PORT);
    input_port->setValidator(new QIntValidator(MIN_PORT, MAX_PORT, this));
    auto btn_connect = woodButton("conectar");

    layout->addWidget(textImage("titulo_conectarse"));
    layout->addWidget(new QLabel("Nombre del jugador"));
    layout->addWidget(input_player_name);
    layout->addWidget(new QLabel("IP del servidor"));
    layout->addWidget(input_host);
    layout->addWidget(new QLabel("Puerto"));
    layout->addWidget(input_port);
    layout->addSpacing(8);
    layout->addWidget(btn_connect);

    connect(btn_connect, &QPushButton::clicked, this, [this]() {
        const std::string name = playername();
        const std::string ip = input_host->text().trimmed().toStdString();
        const std::string port = input_port->text().trimmed().toStdString();
        if (name.empty() || ip.empty() || port.empty()) {
            QMessageBox::warning(this, "Error", "Completá el nombre, el servidor y el puerto.");
            return;
        }
        try {
            backend.connectToServer(ip, port);
            showPage(PAGE_MAIN_MENU);
        } catch (const std::exception& error) {
            QMessageBox::warning(
                    this, "No se pudo conectar",
                    QString("No se pudo conectar a %1:%2\n%3")
                            .arg(QString::fromStdString(ip), QString::fromStdString(port),
                                 QString::fromUtf8(error.what())));
        }
    });
    stacked_widget->addWidget(page);
}

void lobby_window::setupMainMenuPage() {
    auto* bar_layout = new QHBoxLayout(main_menu_bar);
    bar_layout->setSpacing(MAIN_BUTTON_SPACING);
    auto* btn_new_game = woodButton("crear_partida");
    auto* btn_load_game = woodButton("cargar_partida");
    auto* btn_join_code = woodButton("unirse");
    auto* btn_exit = woodButton("salir");

    for (QPushButton* btn: {btn_new_game, btn_load_game, btn_join_code, btn_exit}) {
        btn->setFixedSize(MAIN_BUTTON_WIDTH, MAIN_BUTTON_HEIGHT);
        bar_layout->addWidget(btn);
    }

    connect(btn_new_game, &QPushButton::clicked, this, [this]() {
        runGuarded([this]() {
            refreshMapList();
            if (combo_maps->count() == 0) {
                QMessageBox::warning(this, "Error", "El servidor no tiene mapas disponibles.");
                return;
            }
            openRoomSetup(false);
        });
    });

    connect(btn_load_game, &QPushButton::clicked, this, [this]() {
        runGuarded([this]() {
            refreshRoomTable();
            showPage(PAGE_LOAD_GAME);
        });
    });

    connect(btn_join_code, &QPushButton::clicked, this, [this]() {
        input_join_code->clear();
        showPage(PAGE_JOIN_BY_CODE);
    });

    // Salir = cerrar sesion: avisa al servidor, corta y vuelve a nombre, IP y puerto.
    connect(btn_exit, &QPushButton::clicked, this, [this]() {
        backend.notifyExitClient();
        showPage(PAGE_CONNECT);
    });

    stacked_widget->addWidget(new QWidget());
}

void lobby_window::setupCreateRoomPage() {
    auto page = new QWidget();
    auto* layout = new QVBoxLayout(page);

    layout->addWidget(textImage("titulo_nueva_partida"));

    auto* left = new QVBoxLayout();
    left->setSpacing(8);

    farm_container = new QWidget();
    auto* farm_layout = new QVBoxLayout(farm_container);
    farm_layout->setContentsMargins(0, 0, 0, 0);
    farm_layout->setSpacing(6);

    input_room_name = new QLineEdit();
    input_room_name->setPlaceholderText("Ej: Granja del Oeste");
    input_room_name->setMaxLength(MAX_NAME_LEN);
    combo_maps = new QComboBox();

    farm_layout->addWidget(new QLabel("Nombre de la partida"));
    farm_layout->addWidget(input_room_name);
    farm_layout->addSpacing(8);
    farm_layout->addWidget(new QLabel("Mapa"));
    farm_layout->addWidget(combo_maps);

    btn_confirm_setup = woodButton("crear");
    auto* btn_back = woodButton("volver");
    auto* buttons = new QHBoxLayout();
    buttons->addWidget(btn_back);
    buttons->addWidget(btn_confirm_setup);

    left->addWidget(farm_container);
    left->addStretch();
    left->addLayout(buttons);

    customizer = new CharacterCustomizerWidget(this);
    auto* right = new QVBoxLayout();
    right->setSpacing(4);
    right->addWidget(textImage("titulo_personaje"));
    right->addWidget(customizer);

    auto* columns = new QHBoxLayout();
    columns->setSpacing(18);
    columns->addLayout(left, 2);
    columns->addLayout(right, 3);
    layout->addLayout(columns);

    connect(btn_back, &QPushButton::clicked, this,
            [this]() { showPage(is_joining_by_code ? PAGE_JOIN_BY_CODE : PAGE_MAIN_MENU); });
    connect(btn_confirm_setup, &QPushButton::clicked, this, [this]() {
        const auto selected_skin = customizer->buildSelectedSkin();

        if (!is_joining_by_code) {
            const std::string game_name = input_room_name->text().trimmed().toStdString();
            if (game_name.empty()) {
                QMessageBox::warning(this, "Error", "La partida tiene que tener un nombre.");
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

    auto btn_join = woodButton("unirse");
    auto btn_back = woodButton("volver");

    auto* buttons = new QHBoxLayout();
    buttons->addWidget(btn_back);
    buttons->addWidget(btn_join);

    layout->addWidget(textImage("titulo_unirse"));
    layout->addWidget(new QLabel("Código de invitación"));
    layout->addWidget(input_join_code);
    layout->addSpacing(8);
    layout->addLayout(buttons);

    connect(btn_back, &QPushButton::clicked, this, [this]() { showPage(PAGE_MAIN_MENU); });

    connect(btn_join, &QPushButton::clicked, this, [this]() {
        if (input_join_code->text().trimmed().toStdString().empty()) {
            QMessageBox::warning(this, "Error", "Ingresá el código de invitación.");
            return;
        }
        openRoomSetup(true);
    });
    stacked_widget->addWidget(page);
}

void lobby_window::setupLoadGamePage() {
    auto page = new QWidget();
    auto layout = new QVBoxLayout(page);

    table_rooms = new QTableWidget();
    table_rooms->setColumnCount(4);
    table_rooms->setHorizontalHeaderLabels({"Partida", "Personaje", "Avatar", "Modo"});
    table_rooms->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_rooms->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_rooms->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_rooms->setMinimumHeight(TABLE_MIN_HEIGHT);
    table_rooms->verticalHeader()->setVisible(false);
    table_rooms->verticalHeader()->setDefaultSectionSize(TABLE_ROW_HEIGHT);
    table_rooms->setIconSize(QSize(AVATAR_ICON_SIZE, AVATAR_ICON_SIZE));
    table_rooms->setSelectionMode(QAbstractItemView::SingleSelection);

    auto* btn_load = woodButton("cargar");
    auto* btn_back = woodButton("volver");

    auto* buttons = new QHBoxLayout();
    buttons->addStretch();
    buttons->addWidget(btn_back);
    buttons->addWidget(btn_load);

    layout->addWidget(textImage("titulo_tus_partidas"));
    layout->addWidget(table_rooms);
    layout->addLayout(buttons);

    connect(btn_back, &QPushButton::clicked, this, [this]() { showPage(PAGE_MAIN_MENU); });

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

void lobby_window::openRoomSetup(bool joining_by_code) {
    is_joining_by_code = joining_by_code;
    farm_container->setVisible(!joining_by_code);
    setButtonText(btn_confirm_setup, joining_by_code ? "unirse" : "crear");
    if (!joining_by_code) {
        input_room_name->clear();
    }
    customizer->reset();
    showPage(PAGE_CREATE_ROOM);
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

        auto avatar_item = new QTableWidgetItem();
        avatar_item->setIcon(QIcon(SkinRender::render(game.skin)));
        table_rooms->setItem(row, 2, avatar_item);

        QString is_mp = game.is_multiplayer ? "Multijugador" : "Un jugador";
        table_rooms->setItem(row, 3, new QTableWidgetItem(is_mp));
    }
}

void lobby_window::setButtonText(QPushButton* button, const QString& text_file) {
    const QPixmap label(QString(LobbyTheme::TEXT_DIR) + text_file + ".png");
    button->setIcon(label);
    button->setIconSize(label.size());
}

QPushButton* lobby_window::woodButton(const QString& text_file) {
    auto* button = new QPushButton();
    setButtonText(button, text_file);
    return button;
}

QLabel* lobby_window::textImage(const QString& text_file) {
    auto* label = new QLabel();
    label->setPixmap(QPixmap(QString(LobbyTheme::TEXT_DIR) + text_file + ".png"));
    return label;
}

void lobby_window::showPage(PageIndex page) {
    stacked_widget->setCurrentIndex(page);
    const bool main_menu = page == PAGE_MAIN_MENU;
    int panel_width = PANEL_WIDTH;
    if (page == PAGE_CREATE_ROOM)
        panel_width = PANEL_CREATE_WIDTH;
    if (page == PAGE_LOAD_GAME)
        panel_width = PANEL_LOAD_WIDTH;
    panel->setFixedWidth(panel_width);
    panel->setVisible(!main_menu);
    title_board->setVisible(main_menu);
    main_menu_bar->setVisible(main_menu);
}

void lobby_window::enterGame(const JoinResults& result) {
    if (!result.ok) {
        QMessageBox::warning(this, "No se pudo entrar a la partida",
                             QString::fromStdString(result.message));
        return;
    }
    ambience.reset();  // libera el audio antes de que el juego abra el suyo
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
    QMessageBox::critical(this, "Se perdió la conexión", QString::fromUtf8(error.what()));
    backend.disconnect();
    showPage(PAGE_CONNECT);
}

std::string lobby_window::playername() const {
    return input_player_name->text().trimmed().toStdString();
}

void lobby_window::resumeSession(const std::string& player_name) {
    input_player_name->setText(QString::fromStdString(player_name));
    showPage(PAGE_MAIN_MENU);
}
