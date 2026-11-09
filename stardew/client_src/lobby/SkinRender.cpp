//
// Created by lorenzopuchetta on 31/10/26.
//

#include "SkinRender.h"

#include <QMap>
#include <QPainter>
#include <QStringList>
#include <algorithm>
#include "skin_catalog.h"

using namespace Protocol_constants;
using namespace SkinCatalog;

namespace {
    template <typename Arr>
    const auto& pick(const Arr& options, uint16_t id) {
        return options[id < options.size() ? id : 0];
    }

    QPixmap recolorSleeves(const QPixmap& arms, const QImage& shirts, int sx, int sy) {
        const QRgb from[3] = {qRgb(142,31,12), qRgb(112, 23, 24), qRgb(74, 12, 6)};
        const QRgb to[3] = {shirts.pixel(sx, sy + 2), shirts.pixel(sx, sy + 3), shirts.pixel(sx, sy + 4)};

        QImage img = arms.toImage().convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < img.height(); ++y) {
            for (int x = 0; x < img.width(); ++x) {
                const QRgb px = img.pixel(x, y);
                if (qAlpha(px) == 0) continue;
                for (int k = 0; k < 3; ++k) {
                    if (qRgb(qRed(px), qGreen(px), qBlue(px)) == from[k]) {
                        img.setPixel(x, y, qRgba(qRed(to[k]), qGreen(to[k]), qBlue(to[k]), qAlpha(px)));
                        break;
                    }
                }
            }
        }
        return QPixmap::fromImage(img);
    }

    QPixmap tinted(const QPixmap& src, const uint8_t rgb[3]) {
        QImage img = src.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        QPainter p(&img);
        p.setCompositionMode(QPainter::CompositionMode_Multiply);
        p.fillRect(img.rect(), QColor(rgb[0], rgb[1], rgb[2]));
        p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        p.drawPixmap(0, 0, src);
        p.end();
        return QPixmap::fromImage(img);
    }
}

QPixmap& SkinRender::getSheet(const QString& filename) {
    static QMap<QString, QPixmap> cache;
    auto it = cache.find(filename);
    if (it != cache.end()) {
        return it.value();
    };

    const QStringList base_paths = {
        "assets/img/Characters/StardewValley/",
        "../assets/img/Characters/StardewValley/",
        "../../assets/img/Characters/StardewValley/",
        "/stardew/assets/img/Characters/StardewValley/"
    };

    QPixmap loaded;
    for (const QString& base : base_paths) {
        if (loaded.load(base + filename)) {
            break;
        }
    }
    return cache.insert(filename, loaded).value();
}

QPixmap SkinRender::render(const std::vector<SkinLayerDTO>& skin) {
    LayerArray ids{};
    for (const auto& layer : skin) {
        if (layer.layer_id < SKIN_LAYER_COUNT) {
            ids[layer.layer_id] = layer.custo_id;
        }
    }
    return render(ids);
}

QPixmap SkinRender::render(const LayerArray& ids) {
    QPixmap& base_sheet = getSheet("StardewValley_Character_Farmer Base.png");
    QPixmap& pants_sheet = getSheet("StardewValley_Character_Pants.png");
    QPixmap& shirt_sheet = getSheet("StardewValley_Character_Shirts.png");
    QPixmap& acc_sheet = getSheet("StardewValley_Character_Accessories.png");
    QPixmap& hair_sheet = getSheet("StardewValley_Character_Hairstyles.png");
    QPixmap& hat_sheet = getSheet("StardewValley_Character_Hats.png");

    QPixmap canvas(20, 36);
    canvas.fill(Qt::transparent);
    QPainter painter(&canvas);

    constexpr int OX = 2;
    constexpr int OY = 4;

    const auto& body = pick(SkinCatalog::BODIES, ids[LAYER_BODY]);
    const int dy = body.female ? FEMALE_DY : 0;

    constexpr int SHIRT_COLS = 16;
    const auto shirt_idx = pick(SHIRTS, ids[LAYER_SHIRT]);
    const int sx = (shirt_idx % SHIRT_COLS) * 8;
    const int sy = (shirt_idx / SHIRT_COLS) * 32;

    // 1. Cuerpo (con la cara)
    if (!base_sheet.isNull() && body.x + 16 <= base_sheet.width() && body.y + 32 <= base_sheet.height()) {
        painter.drawPixmap(OX, OY, base_sheet.copy(body.x, body.y, 16, 32));
    }

    // 2. Pantalon
    if (!pants_sheet.isNull()) {
        const auto& p = pick(PANTS, ids[LAYER_PANTS]);
        const int px = (p.index % 10) * 192;
        const int py = (p.index / 10) * 688;

        if (px + 16 <= pants_sheet.width() && py + 32 <= pants_sheet.height()) {
            QPixmap pants_pix = pants_sheet.copy(px, py, 16, 32);
            if (p.tintable) {
                pants_pix = tinted(pants_pix, PANTS_COLOR);
            }
            painter.drawPixmap(OX, OY, pants_pix);
        }
    }

    // 3. Remera
    if (!shirt_sheet.isNull() && sx + 8 <= shirt_sheet.width() && sy + 8 <= shirt_sheet.height()) {
        painter.drawPixmap(OX + SHIRT_X, OY + SHIRT_Y + dy, shirt_sheet.copy(sx, sy, 8, 8));
    }

    // 4. Brazos, con las mangas del color de la remera
    if (!base_sheet.isNull()) {
        const int arms_x = body.x + ARMS_DX;
        if (arms_x + 16 <= base_sheet.width() && body.y + 32 <= base_sheet.height()) {
            QPixmap arms = base_sheet.copy(arms_x, body.y, 16, 32);
            if (!shirt_sheet.isNull() && sy + 5 <= shirt_sheet.height()) {
                arms = recolorSleeves(arms, shirt_sheet.toImage(), sx, sy);
            }
            painter.drawPixmap(OX, OY, arms);
        }
    }

    if (!acc_sheet.isNull() && ids[LAYER_ACCESSORY] > 0) {
        constexpr int ACC_COLS = 8;
        const auto index = pick(ACCESSORIES, ids[LAYER_ACCESSORY] - 1);
        const int ax = (index % ACC_COLS) * 16;
        const int ay = (index / ACC_COLS) * 32;

        if (ax + 16 <= acc_sheet.width() && ay + 16 <= acc_sheet.height()) {
            QPixmap acc_pix = acc_sheet.copy(ax, ay, 16, 16);
            if (accessory_uses_hair_color(index)) {
                acc_pix = tinted(acc_pix, HAIR_COLOR);
            }
            painter.drawPixmap(OX, OY + ACCESSORY_Y + dy, acc_pix);
        }
    }

    if (!hair_sheet.isNull()) {
        constexpr int HAIR_COLS = 16;
        const auto hair_idx = pick(HAIRS, ids[LAYER_HAIR]);
        const int hx = (hair_idx % HAIR_COLS) * 16;
        const int hy = (hair_idx / HAIR_COLS) * 96;

        if (hx + 16 <= hair_sheet.width() && hy + 32 <= hair_sheet.height()) {
            QPixmap hair_pix = tinted(hair_sheet.copy(hx, hy, 16, 32), HAIR_COLOR);
            painter.drawPixmap(OX, OY + dy, hair_pix);
        }
    }

    if (!hat_sheet.isNull() && ids[LAYER_HAT] > 0) {
        constexpr int HAT_COLS = 12;
        const auto hat_idx = pick(HATS, ids[LAYER_HAT] - 1);
        const int tx = (hat_idx % HAT_COLS) * 20;
        const int ty = (hat_idx / HAT_COLS) * 80;

        if (tx + 20 <= hat_sheet.width() && ty + 20 <= hat_sheet.height()) {
            painter.drawPixmap(OX + HAT_X, OY + HAT_Y + dy,
                               hat_sheet.copy(tx, ty, 20, 20));
        }
    }

    painter.end();
    return canvas.scaled(100, 180, Qt::KeepAspectRatio, Qt::FastTransformation);

}
