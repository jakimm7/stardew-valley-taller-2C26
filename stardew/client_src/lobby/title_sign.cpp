//
// Created by lorenzopuchetta on 21/11/26.
//

#include "title_sign.h"

#include <utility>
#include <vector>

#include <QPainter>
#include <QPainterPath>

namespace {
    constexpr int OUTLINE_PX = 3;
}

TitleSign::TitleSign(QString title, QWidget* parent)
        : QWidget(parent), text(std::move(title)), board("assets/menu/ui/title_sign.png") {
    setFixedSize(576, 234);
}

void TitleSign::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.drawPixmap(rect(), board);

    QFont font("Stardew Valley");
    font.setStyleName("All Caps");
    int size = 72;
    do {
        font.setPixelSize(size);
        size -= 2;
    } while (QFontMetrics(font).horizontalAdvance(text) > width() - 90 && size > 20);

    const QFontMetrics fm(font);
    QPainterPath path;
    path.addText((width() - fm.horizontalAdvance(text)) / 2.0,
                 (height() + fm.ascent() - fm.descent()) / 2.0, font, text);

    p.setRenderHint(QPainter::Antialiasing);
    p.fillPath(path.translated(5, 5), QColor(59, 31, 12, 150));                                     // sombra
    p.strokePath(path, QPen(QColor("#4A2A12"), 9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));  // contorno
    QLinearGradient grad(0, height() * 0.3, 0, height() * 0.7);
    grad.setColorAt(0.0, QColor("#FFF3A8"));
    grad.setColorAt(0.5, QColor("#F7B733"));
    grad.setColorAt(1.0, QColor("#E0761F"));
    p.fillPath(path, grad);
}

