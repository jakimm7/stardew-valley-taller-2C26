//
// Created by lorenzopuchetta on 21/11/26.
//

#ifndef STARDEW_VALLEY_MENU_BACKGROUND_H
#define STARDEW_VALLEY_MENU_BACKGROUND_H

#include <array>
#include <vector>

#include <QPixmap>
#include <QTimer>
#include <QWidget>

// Fondo animado del lobby: paisaje en capas (assets/menu), nubes que pasan en loop
// y pajaros que cruzan el cielo aleteando.
class MenuBackground : public QWidget {
    Q_OBJECT

public:
    explicit MenuBackground(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    struct Bird {
        double x;
        double y;
        double speed;
        int frame;
    };

    // Orden de dibujo: de atras hacia adelante.
    enum Layer { Sky, Clouds, Mountains, Ground, Bushes, TreeBack, TreeFront, Grass, LayerCount };

    static constexpr int TICK_MS = 33;           // ~30 fps
    static constexpr int BIRD_COUNT = 4;
    static constexpr int BIRD_FRAMES = 8;
    static constexpr int BIRD_SIZE = 16;         // cuadro del sprite, en pixeles
    static constexpr int BIRD_SCALE = 3;
    static constexpr int TICKS_PER_FRAME = 3;    // velocidad del aleteo
    static constexpr double TREE_BACK_SHIFT = -0.30;
    static constexpr double TREE_FRONT_SHIFT = 0.33;

    std::array<QPixmap, LayerCount> originals;
    std::array<QPixmap, LayerCount> scaled;
    std::array<QPixmap, BIRD_FRAMES> bird_frames;
    std::vector<Bird> birds;
    QTimer timer;
    double clouds_x = 0;
    int ticks = 0;

    void tick();
    Bird newBird(bool anywhere) const;
    void drawLooping(QPainter& p, const QPixmap& layer, double offset) const;
};

#endif  // STARDEW_VALLEY_MENU_BACKGROUND_H
