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
#include <cstdint>
#include <exception>
#include <functional>
#include <string>

#include <qt6/QtCore/qcompilerdetection.h>
#include <qt6/QtCore/qtmetamacros.h>
#include <qt6/QtWidgets/QApplication>

#include "../../common_src/protocol_constants.h"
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

    lobby_backend& backend;
    QStackedWidget* stacked_widget = nullptr;

    QLineEdit* input_player_name = nullptr;
    QLineEdit* input_host = nullptr;
    QLineEdit* input_port = nullptr;

    QLineEdit* input_room_name = nullptr;
    QComboBox* combo_maps = nullptr;

    QLineEdit* input_join_code = nullptr;
    QTableWidget* table_rooms = nullptr;

    QWidget* farm_container = nullptr;
    QLabel* lbl_skin_preview = nullptr;
    QPushButton* btn_confirm_setup = nullptr;

    bool is_joining_by_code = false;

    std::array<uint16_t, Protocol_constants::SKIN_LAYER_COUNT> current_custo_ids = {0, 0 , 0, 0, 0, 0};
    std::array<QLabel*, Protocol_constants::SKIN_LAYER_COUNT> lbl_layer_values = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};


    std::vector<SkinLayerDTO> buildSelectedSkin() const;
    void resetSkinSelection();

    QPixmap getCustomSkinPixmap(
        const std::array<uint16_t, Protocol_constants::SKIN_LAYER_COUNT>& custo_ids) const;
    QPixmap getCustomSkinPixmap(const std::vector<SkinLayerDTO>& skin) const;
    void updateSkinPreview();

    void setupConnectPage();
    void setupMainMenuPage();
    void setupCreateRoomPage();
    void setupJoinByCodePage();
    void setupLoadGamePage();

    void refreshMapList();
    void refreshRoomTable();

    void enterGame(const JoinResults& result);

    void runGuarded(const std::function<void()>& action);
    void handleConnectionLost(const std::exception& error);

    std::string playername() const;

public:
    explicit lobby_window(lobby_backend& backend, QWidget* parent = nullptr);
    ~lobby_window() override = default;
};


#endif  // TPF_LOBBY_WINDOW_H
