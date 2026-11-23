//
// Created by lorenzopuchetta on 20/11/26.
//

#include "sprite_loader.h"

#include <algorithm>
#include <utility>

#include <QColor>
#include <QDebug>
#include <QImage>
#include <QTransform>

SpriteLoader::SpriteLoader(QString assets_dir) : assets_dir(std::move(assets_dir)) {}

const QPixmap& SpriteLoader::sheet(const std::string& relative_path) {
    const QString full_path = assets_dir + "/" + QString::fromStdString(relative_path);
    auto it = sheets.find(full_path);
    if (it == sheets.end()) {
        QPixmap loaded(full_path);
        if (loaded.isNull()) {
            qWarning() << "No se pudo cargar la hoja de sprites:" << full_path;
        }
        it = sheets.insert(full_path, loaded);
    }
    return it.value();
}

QPixmap SpriteLoader::crop(const SpriteRef& sprite, const Rgb& fallback) {
    if (!sprite.sheet.empty() && sprite.w > 0 && sprite.h > 0) {
        const QPixmap& source = sheet(sprite.sheet);
        if (!source.isNull()) {
            const QPixmap piece = source.copy(sprite.x, sprite.y, sprite.w, sprite.h);
            if (!sprite.flip_x && !sprite.flip_y) {
                return piece;
            }
            return piece.transformed(
                    QTransform::fromScale(sprite.flip_x ? -1 : 1, sprite.flip_y ? -1 : 1));
        }
    }
    QPixmap square(std::max(16, sprite.w), std::max(16, sprite.h));
    square.fill(QColor(fallback.r, fallback.g, fallback.b));
    return square;
}

QPixmap SpriteLoader::crop_at(const SpriteRef& sprite, int x, int y, const Rgb& fallback,
                              const std::vector<ColorSwap>& swaps) {
    SpriteRef piece = sprite;
    piece.x = x;
    piece.y = y;
    if (swaps.empty()) {
        return crop(piece, fallback);
    }

    QImage image = crop(piece, fallback).toImage();
    for (const ColorSwap& swap : swaps) {
        const QRgb from = qRgb(swap.from.r, swap.from.g, swap.from.b) & 0xFFFFFF;
        const QRgb to = qRgb(swap.to.r, swap.to.g, swap.to.b) & 0xFFFFFF;
        for (int iy = 0; iy < image.height(); iy++) {
            for (int ix = 0; ix < image.width(); ix++) {
                const QRgb pixel = image.pixel(ix, iy);
                if (qAlpha(pixel) > 0 && (pixel & 0xFFFFFF) == from) {
                    image.setPixel(ix, iy, (pixel & 0xFF000000) | to);  // conserva la transparencia
                }
            }
        }
    }
    return QPixmap::fromImage(image);
}
