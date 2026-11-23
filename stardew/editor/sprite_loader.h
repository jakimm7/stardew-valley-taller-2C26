//
// Created by lorenzopuchetta on 20/11/26.
//

#ifndef STARDEW_VALLEY_SPRITE_LOADER_H
#define STARDEW_VALLEY_SPRITE_LOADER_H

#include <QMap>
#include <QPixmap>
#include <QString>
#include <vector>

#include "../common_src/catalog_types.h"

class SpriteLoader {
public:
    explicit SpriteLoader(QString assets_dir);

    QPixmap crop(const SpriteRef& sprite, const Rgb& fallback);

    QPixmap crop_at(const SpriteRef& sprite, int x, int y, const Rgb& fallback,
                    const std::vector<ColorSwap>& swaps);

private:
    QString assets_dir;
    QMap<QString, QPixmap> sheets;

    const QPixmap& sheet(const std::string& relative_path);
};

#endif  // STARDEW_VALLEY_SPRITE_LOADER_H
