#ifndef STARDEW_VALLEY_LOBBY_THEME_H
#define STARDEW_VALLEY_LOBBY_THEME_H
#include <QPalette>
#include <QString>


class LobbyTheme {
public:
    // Paleta
    static constexpr char TEXT[] = "#4A1D0D";
    static constexpr char BUTTON_TEXT[] = "#A8422D";
    static constexpr char FRAME[] = "#C67232";
    static constexpr char FIELD[] = "#FFF2CC";
    static constexpr char PARCHMENT[] = "#FDE09B";
    static constexpr char HIGHLIGHT[] = "#E69445";

    static constexpr char UI_DIR[] = "assets/menu/ui/";
    static constexpr char TEXT_DIR[] = "assets/menu/ui/text/";
    static constexpr char TITLE_LOGO[] = "assets/menu/ui/title_logo.png";

    static QString style_sheet();
    static QString preview_style();
    static QPalette palette();
    static void apply_to_app();
};


#endif
