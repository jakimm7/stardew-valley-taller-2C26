// Genera los assets de UI del lobby (botones, panel, logo y textos con la fuente del juego) a
// partir de una sola paleta (namespace Palette, los mismos colores que
// client_src/lobby/lobby_theme.h).
//
// No es parte del build: se corre a mano cuando hay que cambiar un color o agregar un texto.
//   g++ -std=c++20 -fPIC tools/lobby_theme_gen.cpp -o /tmp/theme_gen $(pkg-config --cflags --libs
//   Qt6Gui) QT_QPA_PLATFORM=offscreen /tmp/theme_gen assets/menu
//
// Necesita la fuente "Stardew Valley" en assets/menu/stardew_valley/ (no esta en el repo por su
// licencia: bajarla de DaFont).
// Para un texto nuevo: sumarlo a `buttons` o `titles` y usarlo con woodButton("nombre") o
// textImage("nombre") en lobby_window.
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <vector>

namespace Palette {
// Botones
const QColor BTN_FILL("#FDD998"), BTN_FILL_HOVER("#FFE6B5"), BTN_FILL_PRESSED("#F3C77E");
const QColor BTN_FRAME("#C67232"), BTN_FRAME_HOVER("#E69445"), BTN_FRAME_PRESSED("#A85C24");
const QColor OUTLINE("#4A1C0A");
const QColor BTN_TEXT("#A8422D"), BTN_TEXT_SHADOW("#DFA264");
// Titulos de pantalla (cartelito)
const QColor TITLE_FILL("#FDE09B"), TITLE_TEXT("#5C2210"), TITLE_SHADOW("#D89A5E");
// Logo
const QColor LOGO_TEXT("#D9783B"), LOGO_TEXT_LIGHT("#F0A35E"), LOGO_SHADOW("#D69B56");
const QColor SIGN_PLANK("#FDE09B"), SIGN_GRAIN("#E0A354"), SIGN_FRAME("#C87232");
// Panel
const QColor PANEL_FILL("#FCE0A6"), PANEL_FILL_ALT("#F8D292"), PANEL_FRAME("#C67232"),
        PANEL_BEVEL("#F0B66A");
}  // namespace Palette
using namespace Palette;

static QColor darker(const QColor& c, int d) {
    return QColor(std::max(0, c.red() - d), std::max(0, c.green() - d), std::max(0, c.blue() - d));
}
static QColor lighter(const QColor& c, int d) {
    return QColor(std::min(255, c.red() + d), std::min(255, c.green() + d),
                  std::min(255, c.blue() + d));
}

// Recuadro pixel art: borde oscuro de 1px (esquinas redondeadas), marco de 'frame_px' con bisel
// (claro arriba/izq, oscuro abajo/der) y relleno. 'sunken' invierte el bisel.
static QImage box(int w, int h, int frame_px, QColor fill, QColor frame, bool sunken = false) {
    QImage img(w, h, QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    const QColor light = lighter(frame, 40), dark = darker(frame, 45);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const bool corner = (x == 0 || x == w - 1) && (y == 0 || y == h - 1);
            if (corner)
                continue;
            QColor c;
            if (x == 0 || y == 0 || x == w - 1 || y == h - 1)
                c = OUTLINE;
            else if (x <= frame_px || y <= frame_px || x >= w - 1 - frame_px ||
                     y >= h - 1 - frame_px) {
                c = frame;
                if (y == 1 || x == 1)
                    c = sunken ? dark : light;
                if (y == h - 2 || x == w - 2)
                    c = sunken ? light : dark;
            } else {
                c = fill;
                // borde interno: sombra arriba/izq (hundido) o brillo, para separar marco y relleno
                if (y == frame_px + 1 || x == frame_px + 1)
                    c = sunken ? darker(fill, 25) : lighter(fill, 12);
                if (y == h - 2 - frame_px)
                    c = darker(fill, 14);
            }
            img.setPixelColor(x, y, c);
        }
    return img;
}
static QImage up(const QImage& img, int s) {
    return img.scaled(img.width() * s, img.height() * s, Qt::IgnoreAspectRatio,
                      Qt::FastTransformation);
}

// --- Texto ---------------------------------------------------------------
// La fuente de Stardew es de lineas: para que se lea, se rellena el interior de cada trazo.
// Trazo fino: dibuja las lineas de la fuente (sin negrita) y rellena solo los huecos encerrados
// chicos (el interior de cada trazo). Los huecos grandes (el ojo de a, e, o, R) quedan abiertos.
static QImage thinMask(QFont f, const QString& t, double grow, int pad, int max_hole) {
    f.setBold(false);
    QFontMetrics fm(f);
    const int W = fm.horizontalAdvance(t) + pad * 2, H = fm.height() + pad * 2;
    QImage m(W, H, QImage::Format_ARGB32_Premultiplied);
    m.fill(Qt::transparent);
    QPainterPath path;
    path.addText(pad, pad + fm.ascent(), f, t);
    {
        QPainter q(&m);
        q.setRenderHint(QPainter::Antialiasing);
        q.fillPath(path, Qt::black);
        if (grow > 0)
            q.strokePath(path, QPen(Qt::black, grow, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    }
    std::vector<int> label(W * H, 0);
    int next = 1;
    auto solid = [&](int i) { return qAlpha(m.pixel(i % W, i / W)) > 90; };
    for (int s0 = 0; s0 < W * H; ++s0) {
        if (label[s0] || solid(s0))
            continue;
        std::vector<int> comp, st{s0};
        bool border = false;
        label[s0] = next;
        while (!st.empty()) {
            int i = st.back();
            st.pop_back();
            comp.push_back(i);
            int x = i % W, y = i / W;
            if (x == 0 || y == 0 || x == W - 1 || y == H - 1)
                border = true;
            const int nb[4] = {x > 0 ? i - 1 : -1, x < W - 1 ? i + 1 : -1, y > 0 ? i - W : -1,
                               y < H - 1 ? i + W : -1};
            for (int n: nb)
                if (n >= 0 && !label[n] && !solid(n)) {
                    label[n] = next;
                    st.push_back(n);
                }
        }
        if (!border && (int)comp.size() <= max_hole)
            for (int i: comp) m.setPixel(i % W, i / W, qRgba(0, 0, 0, 255));
        ++next;
    }
    return m;
}

static QImage tint(const QImage& m, const QBrush& b) {
    QImage o = m;
    QPainter q(&o);
    q.setCompositionMode(QPainter::CompositionMode_SourceIn);
    q.fillRect(o.rect(), b);
    return o;
}
static QImage dilate(const QImage& m, int r) {
    QImage o(m.size(), QImage::Format_ARGB32_Premultiplied);
    o.fill(Qt::transparent);
    QPainter q(&o);
    for (int dy = -r; dy <= r; ++dy)
        for (int dx = -r; dx <= r; ++dx)
            if (dx * dx + dy * dy <= r * r + 1)
                q.drawImage(dx, dy, m);
    return o;
}
// Texto sin contorno con sombra abajo-derecha (botones y titulos).
static QImage stampText(const QFont& f, const QString& t, QColor color, QColor shadow, int sh,
                        int max_hole) {
    QImage m = thinMask(f, t, 1.0, sh + 2, max_hole);
    QImage img(m.size(), QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.drawImage(sh, sh, tint(m, shadow));
    p.drawImage(0, 0, tint(m, color));
    return img;
}

int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    const QString ROOT = QString(argv[1]) + "/";
    QFontDatabase::addApplicationFont(ROOT + "stardew_valley/Stardew Valley Regular.ttf");
    QFont font("Stardew Valley");
    font.setStyleName("Regular");
    const int S = 3;  // escala pixel art
    QDir().mkpath(ROOT + "ui/text");

    // Botones 48x16 -> 144x48 (9-slice "9 15 9 15" = 3px/5px a escala 1)
    up(box(48, 16, 2, BTN_FILL, BTN_FRAME), S).save(ROOT + "ui/button.png");
    up(box(48, 16, 2, BTN_FILL_HOVER, BTN_FRAME_HOVER), S).save(ROOT + "ui/button_hover.png");
    up(box(48, 16, 2, BTN_FILL_PRESSED, BTN_FRAME_PRESSED, true), S)
            .save(ROOT + "ui/button_pressed.png");
    up(box(48, 16, 2, QColor("#E3D6C0"), QColor("#A8927A")), S)
            .save(ROOT + "ui/button_disabled.png");

    // Panel 48x48 -> 144x144 (9-slice 15 = 5px): marco de madera media con bisel claro, interior
    // pergamino
    {
        QImage img = box(48, 48, 4, PANEL_FILL, PANEL_FRAME, false);
        for (int y = 6; y < 42; ++y)
            for (int x = 6; x < 42; ++x)
                if ((x * 7 + y * 13) % 23 == 0)
                    img.setPixelColor(x, y, PANEL_FILL_ALT);  // textura de papel
        for (int i = 2; i < 46; ++i) {
            img.setPixelColor(i, 2, PANEL_BEVEL);
            img.setPixelColor(2, i, PANEL_BEVEL);
        }
        up(img, S).save(ROOT + "ui/panel.png");
    }

    // Cartel del logo 192x78 -> 576x234: tablas claras con vetas, marco medio, borde oscuro
    QImage sign;
    {
        const int W = 192, H = 78, F = 6;
        sign = box(W, H, F, SIGN_PLANK, SIGN_FRAME);
        for (int y = F + 2; y < H - F - 2; ++y)
            for (int x = F + 2; x < W - F - 2; ++x) {
                const int row = (y - F - 2) % 12;
                if (row == 11)
                    sign.setPixelColor(x, y, SIGN_GRAIN);  // union entre tablas
                else if (row == 0)
                    sign.setPixelColor(x, y, lighter(SIGN_PLANK, 8));
                else if ((x * 5 + y * 3 + (y / 12) * 17) % 41 == 0) {  // vetas cortas
                    sign.setPixelColor(x, y, SIGN_GRAIN);
                    if (x + 1 < W - F - 2)
                        sign.setPixelColor(x + 1, y, SIGN_GRAIN);
                }
            }
        sign = up(sign, S);
    }
    {
        QImage img = sign;
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing);
        QFont f = font;
        int s = 96;
        const QString t = "STARDEW VALLEY";
        do {
            f.setPixelSize(s);
            s -= 2;
        } while (QFontMetrics(f).horizontalAdvance(t) > img.width() - 120 && s > 20);
        const QImage m = thinMask(f, t, 3.0, 12, 45);
        const QImage ring = dilate(m, 3);
        QLinearGradient g(0, m.height() * 0.25, 0, m.height() * 0.75);
        g.setColorAt(0, LOGO_TEXT_LIGHT);
        g.setColorAt(0.55, LOGO_TEXT);
        g.setColorAt(1, darker(LOGO_TEXT, 25));
        const int ox = (img.width() - m.width()) / 2, oy = (img.height() - m.height()) / 2;
        p.drawImage(ox, oy + 6, tint(ring, LOGO_SHADOW));  // sombra solo abajo, sobre las tablas
        p.drawImage(ox, oy, tint(ring, OUTLINE));
        p.drawImage(ox, oy, tint(m, g));
        p.end();
        img.save(ROOT + "ui/title_logo.png");
    }

    // Textos de botones: grande, terracota, sin contorno, sombra tostada abajo-derecha
    struct L {
        const char* file;
        const char* text;
    };
    const L buttons[] = {{"crear_partida", "Crear partida"},
                         {"cargar_partida", "Cargar partida"},
                         {"unirse", "Unirse"},
                         {"salir", "Salir"},
                         {"conectar", "Conectar"},
                         {"crear", "Crear"},
                         {"volver", "Volver"},
                         {"cargar", "Cargar"}};
    for (const L& l: buttons) {
        QFont f = font;
        f.setPixelSize(28);
        stampText(f, l.text, BTN_TEXT, BTN_TEXT_SHADOW, 2, 10)
                .save(ROOT + "ui/text/" + l.file + ".png");
    }

    // Titulos: cartelito pergamino con marco medio y texto marron oscuro con sombra suave
    const L titles[] = {{"titulo_conectarse", "Conectarse"},
                        {"titulo_nueva_partida", "Nueva partida"},
                        {"titulo_tus_partidas", "Tus partidas"},
                        {"titulo_unirse", "Unirse a una partida"},
                        {"titulo_personaje", "Tu personaje"}};
    for (const L& l: titles) {
        QFont f = font;
        f.setPixelSize(32);
        const QImage txt = stampText(f, l.text, TITLE_TEXT, TITLE_SHADOW, 2, 14);
        const int bw = (txt.width() + 30) / S + 1, bh = (txt.height() + 12) / S + 1;
        QImage img = up(box(bw, bh, 1, TITLE_FILL, BTN_FRAME), S);
        QPainter p(&img);
        p.drawImage((img.width() - txt.width()) / 2, (img.height() - txt.height()) / 2, txt);
        p.end();
        img.save(ROOT + "ui/text/" + l.file + ".png");
    }
    return 0;
}
