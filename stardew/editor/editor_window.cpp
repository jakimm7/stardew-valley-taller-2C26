//
// Created by lorenzopuchetta on 27/10/26.
//

#include "editor_window.h"

#include <QDebug>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMap>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <utility>
#include "../common_src/tile_catalog.h"
#include "../common_src/world_map_io.h"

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
    combo_layer->addItem("Tool: Entity", static_cast<int>(MapCanvas::EditLayer::Entity));
    combo_layer->addItem("Tool: Eraser", static_cast<int>(MapCanvas::EditLayer::Eraser));

    palette_list = new QListWidget();

    auto* btn_load = new QPushButton("Load Map (.toml)");
    auto* btn_save = new QPushButton("Save Map (.toml)");

    side_layout->addWidget(new QLabel("Name World:"));
    side_layout->addWidget(input_map_name);
    side_layout->addWidget(new QLabel("Cols/Rows:"));
    side_layout->addWidget(spin_cols);
    side_layout->addWidget(spin_rows);
    side_layout->addWidget(btn_resize);
    side_layout->addWidget(new QLabel("Edit mode:"));
    side_layout->addWidget(combo_layer);
    side_layout->addWidget(new QLabel("Elements:"));
    side_layout->addWidget(palette_list);
    side_layout->addWidget(btn_load);
    side_layout->addWidget(btn_save);

   constexpr uint16_t deafult_ground_fill = 1;
    world.set_name("My world");
    world.set_start_zone("farm");
    Zone initial_farm("farm", ZoneKind::Farm, 20, 15, deafult_ground_fill);
    world.add_zone(std::move(initial_farm));

    canvas = new MapCanvas(32, this);
    canvas->setZone(&world.get_zone(0));

    auto* scroll_area = new QScrollArea();
    scroll_area->setWidget(canvas);


    main_layout->addWidget(side_panel);
    main_layout->addWidget(scroll_area, 1);
    setCentralWidget(central);

    connect(btn_resize, &QPushButton::clicked, this, [this] {
            // TODO: usar catalog.default_ground_for(active_zone->get_kind())
            constexpr uint16_t fill = 1;
            canvas->resizeMap(spin_cols->value(), spin_rows->value(), fill);
        });

    connect(combo_layer, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
            auto layer = static_cast<MapCanvas::EditLayer>(combo_layer->itemData(idx).toInt());
            canvas->setActiveLayer(layer);
        });

    connect(palette_list, &QListWidget::currentItemChanged, this,
                [this](QListWidgetItem* current, QListWidgetItem* /*previous*/) {
            if (!current) return;
            int target_layer = current->data(Qt::UserRole + 1).toInt();

            if (target_layer == static_cast<int>(MapCanvas::EditLayer::Entity)) {
                canvas->setCurrentEntity("cabin", "player_cabin", 5, 6);
            } else {
                uint16_t tile_id = static_cast<uint16_t>(current->data(Qt::UserRole).toUInt());
                canvas->setCurrentTile(tile_id);
            }

            int combo_idx = combo_layer->findData(target_layer);
            if (combo_idx != -1) {
                combo_layer->setCurrentIndex(combo_idx);
            }
        });


    connect(btn_save, &QPushButton::clicked, this, &EditorWindow::exportToml);
    connect(btn_load, &QPushButton::clicked, this, &EditorWindow::importToml);

}

void EditorWindow::loadPaletteItems() {
    palette_list->clear();
    const QString assets_dir = QStringLiteral(ASSETS_DIR);
    QMap<QString, QPixmap> sheet_cache;

    TilesCatalog catalog;
    try {
        catalog = TilesCatalog::load(TILES_TOML_PATH);
    } catch (const std::exception& e) {
        qWarning() << "Error leyendo tiles.toml:" << e.what();
        return;
    }

    for (const auto& def : catalog.all()) {
        QString full_path = assets_dir + "/" + QString::fromStdString(def.sheet);
        if (!sheet_cache.contains(full_path)) {
            QPixmap loaded(full_path);
            if (loaded.isNull()) {
                qWarning() << "No se pudo cargar sprite:" << full_path;
            }
            sheet_cache.insert(full_path, loaded);
        }

        const QPixmap& sheet = sheet_cache[full_path];
        QPixmap cropped = (!sheet.isNull() && def.w > 0 && def.h > 0)
                          ? sheet.copy(def.x, def.y, def.w, def.h)
                          : sheet;

        QPixmap final_pix(32, 32);
        if (!cropped.isNull()) {
            final_pix = cropped.scaled(32, 32, Qt::IgnoreAspectRatio, Qt::FastTransformation);
        } else {
            final_pix.fill(QColor(def.r, def.g, def.b));
        }

        canvas->registerTilePixmap(def.id, final_pix);

        int layer_val = (def.layer == "objects")
                        ? static_cast<int>(MapCanvas::EditLayer::Objects)
                        : static_cast<int>(MapCanvas::EditLayer::Ground);

        auto* item = new QListWidgetItem(QIcon(final_pix), QString::fromStdString(def.name), palette_list);
        item->setData(Qt::UserRole, def.id);
        item->setData(Qt::UserRole + 1, layer_val);
    }
    QPixmap house_sheet(assets_dir + "/Farm/Environment/House.png");
    QPixmap cabin_sprite;
    if (!house_sheet.isNull()) {
        // House.png trae dos casas: la de la derecha (x=144) es la vista frontal.
        // TODO (paso B): mover sheet/crop/footprint a [[entities]] en tiles.toml.
        cabin_sprite = house_sheet.copy(144, 0, 80, 112);
    } else {
        qWarning() << "No se pudo cargar House.png desde" << assets_dir + "/Farm/Environment/House.png";
        cabin_sprite = QPixmap(80, 112);
        cabin_sprite.fill(QColor(217, 87, 99));
    }
    canvas->registerEntityPixmap("cabin", cabin_sprite);

    QPixmap cabin_icon = cabin_sprite.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    auto* cabin_item = new QListWidgetItem(QIcon(cabin_icon), "Cabin (Entity 5x6)", palette_list);
    cabin_item->setData(Qt::UserRole, 0);
    cabin_item->setData(Qt::UserRole + 1, static_cast<int>(MapCanvas::EditLayer::Entity));

    if (palette_list->count() > 0) {
        palette_list->setCurrentRow(0);
    }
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

    world.set_name(map_name);

    const QString maps_dir = QStringLiteral(MAPS_DIR);
    QDir().mkpath(maps_dir);

    QString default_path = maps_dir + "/" + QString::fromStdString(map_name) + ".toml";
    QString filepath = QFileDialog::getSaveFileName(
        this, "Save Map", default_path, "TOML (*.toml)");
    if (filepath.isEmpty()) return;

    try {
        WorldMapIO::save(filepath.toStdString(), world);
        QMessageBox::information(this, "Save", "Map saved successfully");
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Error", QString("The file could not be saved: ") + e.what());
    }
}

void EditorWindow::importToml() {
    const QString maps_dir = QStringLiteral(MAPS_DIR);

    QString filepath = QFileDialog::getOpenFileName(
        this, "Open Map to Edit", maps_dir, "TOML (*.toml)");
    if (filepath.isEmpty()) return;

    try {
        world = WorldMapIO::load(filepath.toStdString());
        input_map_name->setText(QString::fromStdString(world.get_name()));

        Zone* start = world.find_zone(world.get_start_zone());
        if (!start && world.zone_count() > 0) {
            start = &world.get_zone(0);
        }
        canvas->setZone(start);
        if (start) {
            spin_cols->setValue(start->get_cols());
            spin_rows->setValue(start->get_rows());
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Error", QString("Invalid or corrupted TOML file: ") + e.what());
    }
}
