//
// Created by lorenzopuchetta on 26/10/26.
//

#ifndef TPF_LOBBY_WINDOW_H
#define TPF_LOBBY_WINDOW_H

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QWidget>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <string>

#include "character_customizer_widget.h"
#include "lobby_ambience.h"
#include "lobby_backend.h"


class lobby_window: public QMainWindow {
    Q_OBJECT

signals:
    void gameStarted(uint16_t game_id, uint16_t player_id, uint8_t map_id);

private:
    enum PageIndex {
        PAGE_CONNECT = 0,
        PAGE_MAIN_MENU = 1,
        PAGE_CREATE_ROOM = 2,
        PAGE_JOIN_BY_CODE = 3,
        PAGE_LOAD_GAME = 4,
    };

    static constexpr int MAX_NAME_LEN = 32;
    static constexpr int WINDOW_WIDTH = 1152;
    static constexpr int WINDOW_HEIGHT = 648;
    static constexpr int PANEL_WIDTH = 460;
    static constexpr int PANEL_CREATE_WIDTH = 860;
    static constexpr int PANEL_LOAD_WIDTH = 760;
    static constexpr int MAIN_BUTTON_WIDTH = 222;  // botones del menu principal
    static constexpr int MAIN_BUTTON_HEIGHT = 62;
    static constexpr int MAIN_BUTTON_SPACING = 18;
    static constexpr int TABLE_MIN_HEIGHT = 300;  // tabla de partidas guardadas
    static constexpr int TABLE_ROW_HEIGHT = 56;
    static constexpr int AVATAR_ICON_SIZE = 48;
    static constexpr int MIN_PORT = 1;
    static constexpr int MAX_PORT = 65535;
    static constexpr char DEFAULT_HOST[] = "127.0.0.1";
    static constexpr char DEFAULT_PORT[] = "8080";

    lobby_backend& backend;
    QStackedWidget* stacked_widget = nullptr;
    QFrame* panel = nullptr;
    QWidget* main_menu_bar = nullptr;
    QWidget* title_board = nullptr;

    QLineEdit* input_player_name = nullptr;
    QLineEdit* input_host = nullptr;
    QLineEdit* input_port = nullptr;

    QLineEdit* input_room_name = nullptr;
    QComboBox* combo_maps = nullptr;

    QLineEdit* input_join_code = nullptr;
    QTableWidget* table_rooms = nullptr;

    QWidget* farm_container = nullptr;
    CharacterCustomizerWidget* customizer = nullptr;
    QPushButton* btn_confirm_setup = nullptr;

    bool is_joining_by_code = false;
    std::unique_ptr<LobbyAmbience> ambience;  // pajaros de fondo; se apaga al entrar al juego

    void setupConnectPage();
    void setupMainMenuPage();
    void setupCreateRoomPage();
    void setupJoinByCodePage();
    void setupLoadGamePage();

    void openRoomSetup(bool joining_by_code);
    void refreshMapList();
    void refreshRoomTable();
    void showPage(PageIndex page);
    static void setButtonText(QPushButton* button, const QString& text_file);
    QPushButton* woodButton(const QString& text_file);
    QLabel* textImage(const QString& text_file);

    void enterGame(const JoinResults& result);
    void runGuarded(const std::function<void()>& action);
    void handleConnectionLost(const std::exception& error);

public:
    explicit lobby_window(lobby_backend& backend, QWidget* parent = nullptr);
    ~lobby_window() override = default;

    std::string playername() const;
    void resumeSession(const std::string& player_name);
};


#endif  // TPF_LOBBY_WINDOW_H
