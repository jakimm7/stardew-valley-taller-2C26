//
// Created by lorenzopuchetta on 21/11/26.
//

#include "menu_background.h"

#include <QPainter>
#include <QRandomGenerator>
#include <QResizeEvent>
#include <algorithm>

namespace {

constexpr char MENU_DIR[] = "assets/menu/";
constexpr char BIRD_SHEET[] = "assets/menu/Pixel Art Bird 16x16/BirdSprite.png";
constexpr int BIRD_FLY_ROW = 1;  // fila del sprite con el aleteo (la 0 es parado, la 2 aterrizando)

}  // namespace

MenuBackground::MenuBackground(QWidget* parent): QWidget(parent) {
    const std::array<const char*, LayerCount> files = {
            "sky", "clouds", "mountains", "ground", "bushes", "tree_back", "tree_front", "grass"};
    for (int i = 0; i < LayerCount; ++i) {
        originals[i] = QPixmap(QString(MENU_DIR) + files[i] + ".png");
    }

    // Recorta los cuadros del aleteo una sola vez, ya escalados (sin suavizar: pixel art nitido).
    const QPixmap sheet(BIRD_SHEET);
    for (int f = 0; f < BIRD_FRAMES; ++f) {
        bird_frames[f] = sheet.copy(f * BIRD_SIZE, BIRD_FLY_ROW * BIRD_SIZE, BIRD_SIZE, BIRD_SIZE)
                                 .scaled(BIRD_SIZE * BIRD_SCALE, BIRD_SIZE * BIRD_SCALE,
                                         Qt::IgnoreAspectRatio, Qt::FastTransformation);
    }

    for (int i = 0; i < BIRD_COUNT; ++i) {
        birds.push_back(newBird(true));
    }

    connect(&timer, &QTimer::timeout, this, &MenuBackground::tick);
    timer.start(TICK_MS);
}

// Un pajaro nuevo entra por la derecha (el sprite mira a la izquierda), o en cualquier lugar al
// arrancar.
MenuBackground::Bird MenuBackground::newBird(bool anywhere) const {
    auto* rng = QRandomGenerator::global();
    const double w = std::max(width(), 1152);
    return Bird{anywhere ? rng->bounded(w) : w + rng->bounded(200.0), 30 + rng->bounded(150.0),
                1.0 + rng->bounded(1.2), static_cast<int>(rng->bounded(BIRD_FRAMES))};
}

// Escala cada capa al tamano de la ventana una sola vez por resize, no en cada repintado.
void MenuBackground::resizeEvent(QResizeEvent* event) {
    for (int i = 0; i < LayerCount; ++i) {
        scaled[i] =
                originals[i].scaled(event->size(), Qt::IgnoreAspectRatio, Qt::FastTransformation);
    }
    QWidget::resizeEvent(event);
}

void MenuBackground::tick() {
    ++ticks;
    clouds_x += 0.4;
    const int size = BIRD_SIZE * BIRD_SCALE;
    for (Bird& b: birds) {
        b.x -= b.speed;
        if (ticks % TICKS_PER_FRAME == 0) {
            b.frame = (b.frame + 1) % BIRD_FRAMES;
        }
        if (b.x < -size) {
            b = newBird(false);  // salio por la izquierda: vuelve a entrar por la derecha
        }
    }
    update();
}

// Dibuja la capa dos veces, una al lado de la otra, para que el loop no tenga cortes.
void MenuBackground::drawLooping(QPainter& p, const QPixmap& layer, double offset) const {
    const int w = layer.width();
    if (w == 0)
        return;
    const int x = -(static_cast<int>(offset) % w);
    p.drawPixmap(x, 0, layer);
    p.drawPixmap(x + w, 0, layer);
}

void MenuBackground::paintEvent(QPaintEvent* /*event*/) {
    QPainter p(this);
    p.drawPixmap(0, 0, scaled[Sky]);
    drawLooping(p, scaled[Clouds], clouds_x);
    for (const Bird& b: birds) {
        p.drawPixmap(static_cast<int>(b.x), static_cast<int>(b.y), bird_frames[b.frame]);
    }
    for (int i = Mountains; i < LayerCount; ++i) {
        int x = 0;
        if (i == TreeBack)
            x = static_cast<int>(width() * TREE_BACK_SHIFT);
        if (i == TreeFront)
            x = static_cast<int>(width() * TREE_FRONT_SHIFT);
        p.drawPixmap(x, 0, scaled[i]);
    }
}
