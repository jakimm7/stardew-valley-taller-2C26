//
// Created by lorenzopuchetta on 20/11/26.
//

#ifndef STARDEW_VALLEY_SPRITE_LOADER_H
#define STARDEW_VALLEY_SPRITE_LOADER_H

#include <vector>

#include <QMap>
#include <QPixmap>
#include <QString>

#include "../common_src/catalog_types.h"

// Recorta sprites de las hojas de assets/img para el editor. Cada hoja se carga una sola vez
class SpriteLoader {
public:
    explicit SpriteLoader(QString assets_dir);

    QPixmap crop(const SpriteRef& sprite, const Rgb& fallback);

    // Recorta un cuadro del mismo tamano que `sprite`, en (x, y) de su misma hoja, y reemplaza
    // colores. Lo usan las piezas de borde de los autotiles.
    QPixmap crop_at(const SpriteRef& sprite, int x, int y, const Rgb& fallback,
                    const std::vector<ColorSwap>& swaps);

private:
    QString assets_dir;
    QMap<QString, QPixmap> sheets;

    const QPixmap& sheet(const std::string& relative_path);
};

#endif  // STARDEW_VALLEY_SPRITE_LOADER_H
