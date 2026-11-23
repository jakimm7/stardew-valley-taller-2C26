//
// Created by lorenzopuchetta on 31/10/26.
//

#ifndef STARDEW_VALLEY_CHARACTER_CUSTOMIZER_WIDGET_H
#define STARDEW_VALLEY_CHARACTER_CUSTOMIZER_WIDGET_H

#include <QGroupBox>
#include <QLabel>
#include <array>
#include <cstdint>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../common_src/protocol_constants.h"

class CharacterCustomizerWidget: public QGroupBox {
    Q_OBJECT
private:
    static constexpr int PREVIEW_WIDTH = 150;
    static constexpr int PREVIEW_HEIGHT = 220;
    static constexpr int ARROW_WIDTH = 34;
    static constexpr int ARROW_HEIGHT = 30;
    static constexpr int VALUE_MIN_WIDTH = 40;

    QLabel* lbl_skin_preview = nullptr;
    std::array<uint16_t, Protocol_constants::SKIN_LAYER_COUNT> current_custo_ids{};
    std::array<QLabel*, Protocol_constants::SKIN_LAYER_COUNT> lbl_layer_values{};

    void updatePreview();

public:
    explicit CharacterCustomizerWidget(QWidget* parent = nullptr);

    void reset();

    std::vector<SkinLayerDTO> buildSelectedSkin() const;
};


#endif  // STARDEW_VALLEY_CHARACTER_CUSTOMIZER_WIDGET_H
