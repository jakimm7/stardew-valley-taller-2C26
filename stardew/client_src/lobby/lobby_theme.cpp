//
// Created by lorenzopuchetta on 23/11/26.
//

#include "lobby_theme.h"

#include <QApplication>
#include <QColor>
#include <QStyleFactory>

QString LobbyTheme::style_sheet() {
    // %1 UI_DIR, %2 BUTTON_TEXT, %3 TEXT, %4 FIELD, %5 FRAME, %6 HIGHLIGHT, %7 PARCHMENT
    return QString(R"(
        QFrame#lobbyPanel {
            border-image: url(%1panel.png) 15 15 15 15 stretch;
            border-width: 15px;
        }
        QPushButton {
            border-image: url(%1button.png) 9 15 9 15 stretch;
            border-width: 9px 15px;
            color: %2;
            font-size: 18px;
            font-weight: bold;
            min-height: 22px;
        }
        QPushButton:hover    { border-image: url(%1button_hover.png) 9 15 9 15 stretch; }
        QPushButton:pressed  { border-image: url(%1button_pressed.png) 9 15 9 15 stretch; padding-top: 3px; }
        QPushButton:disabled { border-image: url(%1button_disabled.png) 9 15 9 15 stretch; }
        QPushButton#arrowButton {
            border-image: url(%1button.png) 6 6 6 6 stretch;
            border-width: 4px;
            font-size: 16px;
            min-height: 0px;
        }

        QLabel { color: %3; font-size: 15px; font-weight: bold; background: transparent; }
        QLineEdit, QComboBox, QTableWidget {
            background: %4;
            border: 3px solid %5;
            border-radius: 3px;
            padding: 4px 6px;
            color: %3;
            selection-background-color: %6;
            selection-color: %4;
        }
        QLineEdit, QComboBox { min-height: 20px; font-size: 16px; }
        QHeaderView::section { background: %5; color: %4; border: none; padding: 4px; font-weight: bold; }

        QGroupBox { border: 3px solid %5; border-radius: 4px; padding: 8px; background: %7; }
    )")
            .arg(QString(UI_DIR), QString(BUTTON_TEXT), QString(TEXT), QString(FIELD), QString(FRAME),
                 QString(HIGHLIGHT), QString(PARCHMENT));
}


QString LobbyTheme::preview_style() {
    return QString("QLabel { background-color: %1; border: 3px solid %2; border-radius: 4px; }")
            .arg(QString(FIELD), QString(FRAME));
}

QPalette LobbyTheme::palette() {
    const QColor text(TEXT);
    const QColor field(FIELD);
    const QColor parchment(PARCHMENT);
    QPalette palette;
    palette.setColor(QPalette::Window, parchment);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, field);
    palette.setColor(QPalette::AlternateBase, parchment);
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::PlaceholderText, QColor(FRAME));
    palette.setColor(QPalette::Button, parchment);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::Highlight, QColor(HIGHLIGHT));
    palette.setColor(QPalette::HighlightedText, field);
    palette.setColor(QPalette::ToolTipBase, field);
    palette.setColor(QPalette::ToolTipText, text);
    return palette;
}

void LobbyTheme::apply_to_app() {
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setPalette(palette());
}
