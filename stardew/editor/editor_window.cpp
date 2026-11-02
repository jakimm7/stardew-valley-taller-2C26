//
// Created by lorenzopuchetta on 27/10/26.
//

#include "editor_window.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

EditorWindow::EditorWindow(QWidget* parent)
    : QMainWindow(parent){
    setupUi();
    loadPaletteItems();
}

void EditorWindow::setupUi() {
    auto* central = new QWidget(this);
    auto* main_layout = new QHBoxLayout(central);

    auto* side_panel = new QWidget();
    side_panel->setFixedWidth(240);
    auto* side_layout = new QVBoxLayout(side_panel);

    input_map_name = new QLineEdit();
    input_map_name->setPlaceholderText("Ej: South Farm");

    spin_cols = new QSpinBox();
    spin_cols->setRange(5, 100);
    spin_cols->setValue(20);

    spin_rows = new QSpinBox();
    spin_rows->setRange(5, 100);
    spin_rows->setValue(15);

    auto* btn_resize = new QPushButton("Resize Grid");

    combo_layer = new QComboBox();
    combo_layer->addItem("Layer: Ground", static_cast<int>(MapCanvas::EditLayer::Ground));
    combo_layer->addItem("Layer: Objects", static_cast<int>(MapCanvas::EditLayer::Objects));
    combo_layer->addItem("Tool: Eraser", static_cast<int>(MapCanvas::EditLayer::Eraser));

    palette_list = new QListWidget();

    auto* btn_load = new QPushButton("Load Map (.toml)");
    auto* btn_save = new QPushButton("Save Map (.toml)");

    side_layout->addWidget(new QLabel("Nombre del mundo:"));
    side_layout->addWidget(input_map_name);
    side_layout->addWidget(new QLabel("Columnas / Filas:"));
    side_layout->addWidget(spin_cols);
    side_layout->addWidget(spin_rows);
    side_layout->addWidget(btn_resize);
    side_layout->addWidget(new QLabel("Modo de edición:"));
    side_layout->addWidget(combo_layer);
    side_layout->addWidget(new QLabel("Elementos:"));
    side_layout->addWidget(palette_list);
    side_layout->addWidget(btn_load);
    side_layout->addWidget(btn_save);

    canvas = new MapCanvas(20, 15, 32, this);
    auto* scroll_area = new QScrollArea();
    scroll_area->setWidget(canvas);

    main_layout->addWidget(side_panel);
    main_layout->addWidget(scroll_area, 1);
    setCentralWidget(central);

    connect(btn_resize, &QPushButton::clicked, this, [this] {
        canvas->resizeMap(spin_cols->value(), spin_rows->value());
    });

    connect(combo_layer, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        auto layer = static_cast<MapCanvas::EditLayer>(combo_layer->itemData(idx).toUInt());
        canvas->setActiveLayer(layer);
    });

    connect(palette_list, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* current, QListWidgetItem*) {
        if (!current) return;
        uint16_t tile_id = static_cast<uint16_t>(current->data(Qt::UserRole).toUInt());
        int target_layer = current->data(Qt::UserRole + 1).toInt();
        combo_layer->setCurrentIndex(target_layer);
        canvas->setCurrentTile(tile_id);
    });
    connect(btn_save, &QPushButton::clicked, this, &EditorWindow::exportToml);
    connect(btn_load, &QPushButton::clicked, this, &EditorWindow::importToml);

}

void EditorWindow::loadPaletteItems() {
    auto register_sprite_tile = [this](uint16_t id, const QString& name, const QPixmap& pixmap,
                                       QColor fallback_color, int layer_idx) {
        QPixmap final_pix;
        if (!pixmap.isNull()) {
            final_pix = pixmap.scaled(32, 32, Qt::IgnoreAspectRatio, Qt::FastTransformation);
        } else {
            final_pix = QPixmap(32, 32);
            final_pix.fill(fallback_color);
        }

        canvas->registerTilePixmap(id, final_pix);

        auto* item = new QListWidgetItem(QIcon(final_pix), name, palette_list);
        item->setData(Qt::UserRole, id);
        item->setData(Qt::UserRole + 1, layer_idx);
    };

    const QString assets_dir = "../assets";

    QPixmap sheet_ground(assets_dir + "ground_01_16x16.png");
    QPixmap grass_pix = sheet_ground.isNull() ? QPixmap() : sheet_ground.copy(16, 80, 16, 16);
    QPixmap dirt_pix  = sheet_ground.isNull() ? QPixmap() : sheet_ground.copy(16, 16, 16, 16);

    register_sprite_tile(TileID::GRASS, "Grass (Ground)", grass_pix, QColor(106, 190, 48), 0);
    register_sprite_tile(TileID::DIRT, "Arable land (Ground)", dirt_pix, QColor(143, 86, 59), 0);

    QPixmap sheet_cabins(assets_dir + "Tilesets_Cabins.png");
    int cabin_w = sheet_cabins.isNull() ? 0 : sheet_cabins.width() / 3;
    int cabin_h = sheet_cabins.isNull() ? 0 : sheet_cabins.height() / 7;
    QPixmap cabin_pix = sheet_cabins.isNull() ? QPixmap() : sheet_cabins.copy(0, 0, cabin_w, cabin_h);

    register_sprite_tile(TileID::CABIN, "Cabin (Required)", cabin_pix, QColor(217, 87, 99), 1);

    palette_list->setCurrentRow(0);
}

void EditorWindow::exportToml() {
    const std::string map_name = input_map_name->text().trimmed().toStdString();
    if (map_name.empty()) {
        QMessageBox::warning(this, "Invalid Map", "The world must have a name.");
        return;
    }
    if (!canvas->hasCabin()) {
        QMessageBox::warning(this, "Invalid Map", "The cabin must be located on the farm.");
        return;
    }
    QString filepath = QFileDialog::getSaveFileName(
        this, "Save Map", QString::fromStdString("maps/" + map_name + ".toml"), "TOML (*.toml)");
    if (filepath.isEmpty()) return;

    if (canvas->saveToml(filepath.toStdString(), map_name)) {
        QMessageBox::information(this, "Save", "Map saved successfully");
    } else {
        QMessageBox::warning(this, "Error", "The file could not be saved");
    }
}

void EditorWindow::importToml() {
    QString filepath = QFileDialog::getOpenFileName(
        this, "Open Map to Edit", "maps/", "TOML (*.toml)");
    if (filepath.isEmpty()) return;

    std::string loaded_name;
    if (canvas->loadFromToml(filepath.toStdString(), loaded_name)) {
        input_map_name->setText(QString::fromStdString(loaded_name));
        spin_cols->setValue(canvas->getCols());
        spin_rows->setValue(canvas->getRows());
    } else {
        QMessageBox::critical(this, "Error", "Invalid or corrupted TOML file");
    };
}
