//
// Created by lorenzopuchetta on 31/10/26.
//

#include "SkinRender.h"

#include <QMap>
#include <QPainter>
#include <QStringList>
#include <algorithm>

using namespace Protocol_constants;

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
    LayerArray ids = {0, 0, 0, 0, 0, 0};
    for (const auto& layer : skin) {
        if (layer.layer_id < SKIN_LAYER_COUNT) {
            ids[layer.layer_id] = layer.custo_id;
        }
    }
    return render(ids);
}

QPixmap SkinRender::render(const LayerArray& custo_ids) {
    QPixmap& base_sheet = getSheet("StardewValley_Character_Farmer Base.png");
    QPixmap& pants_sheet = getSheet("StardewValley_Character_Pants.png");
    QPixmap& shirt_sheet = getSheet("StardewValley_Character_Shirts.png");
    QPixmap& acc_sheet = getSheet("StardewValley_Character_Accessories.png");
    QPixmap& hair_sheet = getSheet("StardewValley_Character_Hairstyles.png");
    QPixmap& hat_sheet = getSheet("StardewValley_Character_Hats.png");

    QPixmap canvas(20, 36);
    canvas.fill(Qt::transparent);
    QPainter p(&canvas);

    constexpr int OX = 2;
    constexpr int OY = 4;

    int body_origin_x = 0;
    int body_origin_y = 0;
    if (!base_sheet.isNull()) {
        const uint16_t body_idx = custo_ids[LAYER_BODY] % 8;
        constexpr int BLOCK_W = 288;
        const int block_h = base_sheet.height() / 2;
        body_origin_x = (body_idx % 4) * BLOCK_W;
        body_origin_y = (body_idx / 4) * block_h;

        if (body_origin_x + 16 <= base_sheet.width() && body_origin_y + 32 <= base_sheet.height()) {
            p.drawPixmap(OX, OY, base_sheet.copy(body_origin_x, body_origin_y, 16, 32));
        }
    }

    if (!pants_sheet.isNull()) {
        constexpr int PANTS_BLOCK_W = 192;
        constexpr int PANTS_BLOCK_H = 672;
        const int cols = std::max(1, pants_sheet.width() / PANTS_BLOCK_W);
        const uint16_t pants_idx = custo_ids[LAYER_PANTS];
        const int px = (pants_idx % cols) * PANTS_BLOCK_W;
        const int py = (pants_idx / cols) * PANTS_BLOCK_H;

        if (px + 16 <= pants_sheet.width() && py + 32 <= pants_sheet.height()) {
            p.drawPixmap(OX, OY, pants_sheet.copy(px, py, 16, 32));
        }
    }

    if (!shirt_sheet.isNull()) {
        constexpr int SHIRT_COLS = 16;
        const uint16_t shirt_idx = custo_ids[LAYER_SHIRT];
        const int sx = (shirt_idx % SHIRT_COLS) * 8;
        const int sy = (shirt_idx / SHIRT_COLS) * 32;

        if (sx + 8 <= shirt_sheet.width() && sy + 8 <= shirt_sheet.height()) {
            p.drawPixmap(OX + 4, OY + 15, shirt_sheet.copy(sx, sy, 8, 8));
        }
    }

    if (!base_sheet.isNull()) {
        if (body_origin_x + 96 + 16 <= base_sheet.width() && body_origin_y + 32 <= base_sheet.height()) {
            p.drawPixmap(OX, OY, base_sheet.copy(body_origin_x + 96, body_origin_y, 16, 32));
        }
    }

    if (!acc_sheet.isNull() && custo_ids[LAYER_ACCESSORY] > 0) {
        const uint16_t acc_idx = custo_ids[LAYER_ACCESSORY] - 1;
        constexpr int ACC_COLS = 8;
        const int ax = (acc_idx % ACC_COLS) * 16;
        const int ay = (acc_idx / ACC_COLS) * 32;

        if (ax + 16 <= acc_sheet.width() && ay + 16 <= acc_sheet.height()) {
            p.drawPixmap(OX, OY + 2, acc_sheet.copy(ax, ay, 16, 16));
        }
    }

    if (!hair_sheet.isNull()) {
        constexpr int HAIR_COLS = 8;
        const uint16_t hair_idx = custo_ids[LAYER_HAIR];
        const int hx = (hair_idx % HAIR_COLS) * 16;
        const int hy = (hair_idx / HAIR_COLS) * 96;

        if (hx + 16 <= hair_sheet.width() && hy + 32 <= hair_sheet.height()) {
            p.drawPixmap(OX, OY, hair_sheet.copy(hx, hy, 16, 32));
        }
    }

    if (!hat_sheet.isNull() && custo_ids[LAYER_HAT] > 0) {
        const uint16_t hat_idx = custo_ids[LAYER_HAT] - 1;
        constexpr int HAT_COLS = 12;
        const int tx = (hat_idx % HAT_COLS) * 20;
        const int ty = (hat_idx / HAT_COLS) * 80;

        if (tx + 20 <= hat_sheet.width() && ty + 20 <= hat_sheet.height()) {
            p.drawPixmap(0, 0, hat_sheet.copy(tx, ty, 20, 20));
        }
    }

    p.end();
    return canvas.scaled(100, 180, Qt::KeepAspectRatio, Qt::FastTransformation);
}
