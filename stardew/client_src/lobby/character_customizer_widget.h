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

class CharacterCustomizerWidget : public QGroupBox{
    Q_OBJECT
private:
    QLabel* lbl_skin_preview = nullptr;
    std::array<uint16_t, Protocol_constants::SKIN_LAYER_COUNT> current_custo_ids = {0, 0, 0, 0, 0, 0};
    std::array<QLabel*, Protocol_constants::SKIN_LAYER_COUNT> lbl_layer_values = {
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
    };

    void updatePreview();
public:
    explicit CharacterCustomizerWidget(QWidget* parent = nullptr);

    void reset();

    void rect();
    std::vector<SkinLayerDTO> buildSelectedSkin() const;
};


#endif //STARDEW_VALLEY_CHARACTER_CUSTOMIZER_WIDGET_H
