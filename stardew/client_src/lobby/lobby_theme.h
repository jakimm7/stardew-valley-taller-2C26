//
// Created by lorenzopuchetta on 23/11/26.
//

#ifndef STARDEW_VALLEY_LOBBY_THEME_H
#define STARDEW_VALLEY_LOBBY_THEME_H
#include <QPalette>
#include <QString>


// Paleta, rutas de assets y hoja de estilo (QSS) del lobby, en un solo lugar.
// Los colores son los mismos que usa tools/lobby_theme_gen.cpp para generar los assets.
class LobbyTheme {
public:
    // Paleta
    static constexpr char TEXT[] = "#4A1D0D";         // etiquetas y texto de los campos
    static constexpr char BUTTON_TEXT[] = "#A8422D";  // flechitas del personaje
    static constexpr char FRAME[] = "#C67232";        // bordes de campos, tabla y recuadros
    static constexpr char FIELD[] = "#FFF2CC";        // fondo de campos, tabla y preview
    static constexpr char PARCHMENT[] = "#FDE09B";    // fondo del recuadro del personaje
    static constexpr char HIGHLIGHT[] = "#E69445";    // seleccion

    // Assets
    static constexpr char UI_DIR[] = "assets/menu/ui/";
    static constexpr char TEXT_DIR[] = "assets/menu/ui/text/";  // textos con la fuente del juego
    static constexpr char TITLE_LOGO[] = "assets/menu/ui/title_logo.png";

    // QSS de toda la ventana del lobby
    static QString style_sheet();
    // Fondo y borde del preview del personaje
    static QString preview_style();
    // Paleta clara fija para toda la app: asi lo que el QSS no estila (lista desplegable,
    // scrollbars, carteles) no toma los colores del modo oscuro del sistema.
    static QPalette palette();
    // Estilo Fusion + palette(): el lobby se ve igual en cualquier PC.
    static void apply_to_app();
};


#endif  // STARDEW_VALLEY_LOBBY_THEME_H
