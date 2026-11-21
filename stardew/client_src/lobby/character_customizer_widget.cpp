//
// Created by lorenzopuchetta on 31/10/26.
//

#include "character_customizer_widget.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QPushButton>

#include "SkinRender.h"
#include "skin_catalog.h"

using namespace Protocol_constants;
using namespace SkinCatalog;

namespace {

    struct LayerMeta {
        uint8_t layer_id;
        const char* label;
        uint16_t max_options;
    };

    constexpr std::array<LayerMeta, SKIN_LAYER_COUNT> LAYER_CONFIG = {{
        {LAYER_BODY,      "Body",           static_cast<uint16_t>(BODIES.size())},
        {LAYER_PANTS,     "Pants / Bottom", static_cast<uint16_t>(PANTS.size())},
        {LAYER_SHIRT,     "Shirt / Top",    static_cast<uint16_t>(SHIRTS.size())},
        {LAYER_ACCESSORY, "Accessory",      static_cast<uint16_t>(ACCESSORIES.size() + 1)},
        {LAYER_HAIR,      "Hairstyle",      static_cast<uint16_t>(HAIRS.size())},
        {LAYER_HAT,       "Hat",            static_cast<uint16_t>(HATS.size() + 1)},
    }};

    QString formatLayerValue(uint8_t layer_id, uint16_t val) {
        if (layer_id == LAYER_BODY && val < BODIES.size()) {
            return BODIES[val].female ? "Female" : "Male";
        }
        if ((layer_id == LAYER_ACCESSORY || layer_id == LAYER_HAT) && val == 0) {
            return "None";
        }
        return QString::number(val);
    }

} // namespace

CharacterCustomizerWidget::CharacterCustomizerWidget(QWidget* parent)
    : QGroupBox("Customize Character", parent) {
    auto custom_layout = new QHBoxLayout(this);

    lbl_skin_preview = new QLabel();
    lbl_skin_preview->setFixedSize(120, 180);
    lbl_skin_preview->setAlignment(Qt::AlignCenter);
    lbl_skin_preview->setStyleSheet(
        "QLabel { background-color: #1e1e2e; border: 1px solid #555; border-radius: 6px; }");
    custom_layout->addWidget(lbl_skin_preview);

    auto selectors_grid = new QGridLayout();
    for (size_t i = 0; i < SKIN_LAYER_COUNT; ++i) {
        const uint8_t layer_id = LAYER_CONFIG[i].layer_id;
        auto lbl_title = new QLabel(LAYER_CONFIG[i].label);
        auto btn_prev = new QPushButton("<");
        btn_prev->setFixedWidth(32);
        auto lbl_val = new QLabel("0");
        lbl_val->setAlignment(Qt::AlignCenter);
        lbl_val->setMinimumWidth(40);
        auto btn_next = new QPushButton(">");
        btn_next->setFixedWidth(32);

        lbl_layer_values[layer_id] = lbl_val;

        int row = static_cast<int>(i);
        selectors_grid->addWidget(lbl_title, row, 0);
        selectors_grid->addWidget(btn_prev, row, 1);
        selectors_grid->addWidget(lbl_val, row, 2);
        selectors_grid->addWidget(btn_next, row, 3);

        connect(btn_prev, &QPushButton::clicked, this, [this, i, layer_id]() {
            const uint16_t max_opt = LAYER_CONFIG[i].max_options;
            current_custo_ids[layer_id] =
                (current_custo_ids[layer_id] == 0)
                    ? static_cast<uint16_t>(max_opt - 1)
                    : static_cast<uint16_t>(current_custo_ids[layer_id] - 1);
            updatePreview();
        });

        connect(btn_next, &QPushButton::clicked, this, [this, i, layer_id]() {
            const uint16_t max_opt = LAYER_CONFIG[i].max_options;
            current_custo_ids[layer_id] =
                static_cast<uint16_t>((current_custo_ids[layer_id] + 1) % max_opt);
            updatePreview();
        });
    }
    custom_layout->addLayout(selectors_grid, 1);
    updatePreview();
}

void CharacterCustomizerWidget::reset() {
    current_custo_ids.fill(0);
    updatePreview();
}

std::vector<SkinLayerDTO> CharacterCustomizerWidget::buildSelectedSkin() const {
    std::vector<SkinLayerDTO> skin;
    skin.reserve(SKIN_LAYER_COUNT);
    for (const auto& meta : LAYER_CONFIG) {
        skin.push_back({meta.layer_id, current_custo_ids[meta.layer_id]});
    }
    return skin;
}

void CharacterCustomizerWidget::updatePreview() {
    for (size_t i = 0; i < SKIN_LAYER_COUNT; ++i) {
        if (lbl_layer_values[i]) {
            const auto layer_id = static_cast<uint8_t>(i);
            lbl_layer_values[i]->setText(formatLayerValue(layer_id, current_custo_ids[layer_id]));
        }
    }
    if (lbl_skin_preview) {
        lbl_skin_preview->setPixmap(SkinRender::render(current_custo_ids));
    }
}
