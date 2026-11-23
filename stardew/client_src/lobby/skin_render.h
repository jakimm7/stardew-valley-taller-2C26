//
// Created by lorenzopuchetta on 31/10/26.
//

#ifndef STARDEW_VALLEY_SKIN_RENDER_H
#define STARDEW_VALLEY_SKIN_RENDER_H

#include <QPixmap>
#include <QString>
#include <array>
#include <cstdint>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../common_src/protocol_constants.h"


class SkinRender {
public:
    using LayerArray = std::array<uint16_t, Protocol_constants::SKIN_LAYER_COUNT>;

    static QPixmap render(const LayerArray& custo_ids);
    static QPixmap render(const std::vector<SkinLayerDTO>& skin);

private:
    static QPixmap& getSheet(const QString& filename);
};


#endif  // STARDEW_VALLEY_SKIN_RENDER_H
