//
// Created by lorenzopuchetta on 27/10/26.
//

#include "editor_window.h"

#include <array>

#include <QDebug>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImage>
#include <QInputDialog>
#include <QLabel>
#include <QMap>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>

#include "world_template.h"
#include "../common_src/tile_catalog.h"
#include "../common_src/world_map_io.h"

namespace {
    constexpr int ROLE_ITEM_KIND = Qt::UserRole;
    constexpr int ROLE_ITEM_KEY = Qt::UserRole + 1;

    constexpr int ITEM_TILE = 0;
    constexpr int ITEM_ENTITY = 1;
}

EditorWindow::EditorWindow(QWidget* parent) : QMainWindow(parent) {
    try {
        catalog = TileCatalog::load(TILES_TOML_PATH);
    } catch (const std::exception& e) {
            QMessageBox::critical(this, "Error cargando catálogo", e.what());
    }

    world = make_default_world(catalog);

    setupUi();
    buildPixmaps();
    rebuildZoneList();
    activateZone(0);
}

void EditorWindow::activateZone(size_t index) {
    if (index >= world.zone_count()) return;
    current_zone = index;

    Zone& z = world.get_zone(current_zone);

    zone_list->blockSignals(true);
    zone_list->setCurrentRow(static_cast<int>(current_zone));
    zone_list->blockSignals(false);

    input_music->blockSignals(true);
    input_music->setText(QString::fromStdString(z.get_music()));
    input_music->blockSignals(false);

    spin_darkness->blockSignals(true);
    spin_darkness->setValue(z.get_darkness());
    spin_darkness->setEnabled(z.get_kind() == ZoneKind::Mine);
    spin_darkness->blockSignals(false);

    if (z.get_kind() == ZoneKind::Mine) {
        label_level->setText(QString("Level: %1").arg(z.get_level()));
    } else {
        label_level->setText("Level: -");
    }

    spin_cols->blockSignals(true);
    spin_rows->blockSignals(true);
    spin_cols->setValue(z.get_cols());
    spin_rows->setValue(z.get_rows());
    spin_cols->blockSignals(false);
    spin_rows->blockSignals(false);

    canvas->setDefaultGround(catalog.default_ground_for(z.get_kind()));
    canvas->setZone(&z);
    refreshPalette(z.get_kind());
}

size_t EditorWindow::countUnknownTiles() const {
    size_t unknown = 0;
    for (const auto& z : world.get_zones()) {
        for (uint16_t id : z.get_ground()) {
            if (id != EMPTY_TILE && !catalog.find_tile(id)) unknown++;
        }
        for (uint16_t id : z.get_objects()) {
            if (id != EMPTY_TILE && !catalog.find_tile(id)) unknown++;
        }
    }
    return unknown;
}

void EditorWindow::setupUi() {
    auto* central = new QWidget(this);
    auto* main_layout = new QHBoxLayout(central);

    auto* side_panel = new QWidget();
    side_panel->setFixedWidth(240);
    auto* side_layout = new QVBoxLayout(side_panel);

    auto* btn_new_world = new QPushButton("New World");

    input_map_name = new QLineEdit();
    input_map_name->setPlaceholderText("Ej: South Farm");


    zone_list = new QListWidget();
    zone_list->setFixedHeight(180);

    auto* zone_btns_layout = new QHBoxLayout();
    auto* btn_add_interior = new QPushButton("+ Interior");
    auto* btn_del_zone = new QPushButton("Delete Zone");
    zone_btns_layout->addWidget(btn_add_interior);
    zone_btns_layout->addWidget(btn_del_zone);

    label_level = new QLabel("Level: -");

    input_music = new QLineEdit();
    input_music->setPlaceholderText("Ej: town_theme.ogg");

    spin_darkness = new QSpinBox();
    spin_darkness->setRange(0, MAX_DARKNESS);

    spin_cols = new QSpinBox();
    spin_cols->setRange(5, 100);
    spin_cols->setValue(40);

    spin_rows = new QSpinBox();
    spin_rows->setRange(5, 100);
    spin_rows->setValue(30);

    auto* dims_layout = new QHBoxLayout();
    dims_layout->addWidget(spin_cols);
    dims_layout->addWidget(spin_rows);


    auto* btn_resize = new QPushButton("Resize Grid");

    combo_layer = new QComboBox();
    combo_layer->addItem("Layer: Ground", static_cast<int>(MapCanvas::EditLayer::Ground));
    combo_layer->addItem("Layer: Objects", static_cast<int>(MapCanvas::EditLayer::Objects));
    combo_layer->addItem("Tool: Entity", static_cast<int>(MapCanvas::EditLayer::Entity));
    combo_layer->addItem("Tool: Eraser", static_cast<int>(MapCanvas::EditLayer::Eraser));

    palette_list = new QListWidget();

    auto* io_btns_layout = new QHBoxLayout();
    auto* btn_load = new QPushButton("Load Map (.toml)");
    auto* btn_save = new QPushButton("Save Map (.toml)");
    io_btns_layout->addWidget(btn_load);
    io_btns_layout->addWidget(btn_save);

    side_layout->addWidget(btn_new_world);
    side_layout->addWidget(new QLabel("Nombre del mundo:"));
    side_layout->addWidget(input_map_name);
    side_layout->addWidget(new QLabel("Zones:"));
    side_layout->addWidget(zone_list);
    side_layout->addLayout(zone_btns_layout);
    side_layout->addWidget(label_level);
    side_layout->addWidget(new QLabel("Música / Oscuridad:"));
    side_layout->addWidget(input_music);
    side_layout->addWidget(spin_darkness);
    side_layout->addWidget(new QLabel("Columnas / Filas:"));
    side_layout->addLayout(dims_layout);
    side_layout->addWidget(btn_resize);
    side_layout->addWidget(new QLabel("Modo de edición:"));
    side_layout->addWidget(combo_layer);
    side_layout->addWidget(new QLabel("Elementos:"));
    side_layout->addWidget(palette_list);
    side_layout->addLayout(io_btns_layout);

    canvas = new MapCanvas(32, this);
    auto* scroll_area = new QScrollArea();
    scroll_area->setWidget(canvas);

    main_layout->addWidget(side_panel);
    main_layout->addWidget(scroll_area, 1);
    setCentralWidget(central);

    connect(btn_new_world, &QPushButton::clicked, this, &EditorWindow::newWorld);
    connect(btn_add_interior, &QPushButton::clicked, this, &EditorWindow::addInteriorZone);
    connect(btn_del_zone, &QPushButton::clicked, this, &EditorWindow::deleteCurrentZone);

    connect(zone_list, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row >= 0) {
            activateZone(static_cast<size_t>(row));
        }
    });

    connect(input_music, &QLineEdit::editingFinished, this, [this] {
        if (current_zone >= world.zone_count()) return;
        try {
            world.get_zone(current_zone).set_music(input_music->text().trimmed().toStdString());
        } catch (const std::exception&) {
        }
    });

    connect(spin_darkness, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        if (current_zone >= world.zone_count()) return;
        try {
            world.get_zone(current_zone).set_darkness(v);
        } catch (const std::exception&) {
        }
    });

    connect(btn_resize, &QPushButton::clicked, this, [this] {
        if (current_zone >= world.zone_count()) return;
        Zone& z = world.get_zone(current_zone);
        canvas->setDefaultGround(catalog.default_ground_for(z.get_kind()));
        canvas->resizeMap(spin_cols->value(), spin_rows->value());
    });

    connect(combo_layer, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        auto layer = static_cast<MapCanvas::EditLayer>(combo_layer->itemData(idx).toInt());
        canvas->setActiveLayer(layer);
    });

    connect(palette_list, &QListWidget::currentItemChanged, this,
            [this](QListWidgetItem* current, QListWidgetItem* /*previous*/) {
        if (!current) return;
        const int item_kind = current->data(ROLE_ITEM_KIND).toInt();

        if (item_kind == ITEM_TILE) {
            const uint16_t tile_id = static_cast<uint16_t>(current->data(ROLE_ITEM_KEY).toUInt());
            const TileDef* def = catalog.find_tile(tile_id);
            if (!def) return;

            canvas->setCurrentTile(tile_id, def->layer);
            const auto target_layer = (def->layer == TileLayer::Objects)
                                          ? MapCanvas::EditLayer::Objects
                                          : MapCanvas::EditLayer::Ground;
            const int combo_idx = combo_layer->findData(static_cast<int>(target_layer));
            if (combo_idx != -1) {
                combo_layer->setCurrentIndex(combo_idx);
            }
        } else if (item_kind == ITEM_ENTITY) {
            const std::string type = current->data(ROLE_ITEM_KEY).toString().toStdString();
            const EntityDef* def = catalog.find_entity(type);
            if (!def) return;

            canvas->setCurrentEntity(*def);
            const int combo_idx = combo_layer->findData(static_cast<int>(MapCanvas::EditLayer::Entity));
            if (combo_idx != -1) {
                combo_layer->setCurrentIndex(combo_idx);
            }
        }
    });

    connect(btn_save, &QPushButton::clicked, this, &EditorWindow::exportToml);
    connect(btn_load, &QPushButton::clicked, this, &EditorWindow::importToml);
}

void EditorWindow::buildPixmaps() {
    const QString assets_dir = QStringLiteral(ASSETS_DIR);
    QMap<QString, QPixmap> sheet_cache;

    auto crop_sprite = [&](const SpriteRef& sp, const Rgb& color) -> QPixmap {
        QPixmap cropped;
        if (!sp.sheet.empty()) {
            const QString full_path = assets_dir + "/" + QString::fromStdString(sp.sheet);
            if (!sheet_cache.contains(full_path)) {
                QPixmap loaded(full_path);
                if (loaded.isNull()) {
                    qWarning() << "No se pudo cargar sprite:" << full_path;
                }
                sheet_cache.insert(full_path, loaded);
            }
            const QPixmap& sheet = sheet_cache[full_path];
            if (!sheet.isNull() && sp.w > 0 && sp.h > 0) {
                cropped = sheet.copy(sp.x, sp.y, sp.w, sp.h);
            }
        }
        if (cropped.isNull()) {
            cropped = QPixmap(std::max(16, sp.w), std::max(16, sp.h));
            cropped.fill(QColor(color.r, color.g, color.b));
        }
        return cropped;
    };

    for (const auto& def : catalog.tiles()) {
        QPixmap cropped = crop_sprite(def.sprite, def.color);
        QPixmap scaled = cropped.scaled(32, 32, Qt::IgnoreAspectRatio, Qt::FastTransformation);
        canvas->registerTilePixmap(def.id, scaled);

        // Piezas de borde: misma hoja y mismo tamano que el piso
        for (const AutotileDef& autotile : def.autotiles) {
            auto piece = [&](int px, int py) {
                SpriteRef ref = def.sprite;
                ref.x = px;
                ref.y = py;
                QImage image = crop_sprite(ref, def.color).toImage();
                for (const ColorSwap& swap : autotile.recolor) {
                    const QRgb from = qRgb(swap.from.r, swap.from.g, swap.from.b);
                    const QRgb to = qRgb(swap.to.r, swap.to.g, swap.to.b);
                    for (int iy = 0; iy < image.height(); iy++) {
                        for (int ix = 0; ix < image.width(); ix++) {
                            const QRgb pixel = image.pixel(ix, iy);
                            if (qAlpha(pixel) > 0 && (pixel & 0xFFFFFF) == (from & 0xFFFFFF))
                                image.setPixel(ix, iy, (pixel & 0xFF000000) | (to & 0xFFFFFF));
                        }
                    }
                }
                return QPixmap::fromImage(image).scaled(32, 32, Qt::IgnoreAspectRatio,
                                                        Qt::FastTransformation);
            };
            std::array<QPixmap, 9> block;
            for (int row = 0; row < 3; row++) {
                for (int col = 0; col < 3; col++) {
                    block[row * 3 + col] = piece(autotile.block_x + col * def.sprite.w,
                                                 autotile.block_y + row * def.sprite.h);
                }
            }
            std::array<QPixmap, 4> inner = {
                    piece(autotile.inner_x, autotile.inner_y),
                    piece(autotile.inner_x + def.sprite.w, autotile.inner_y),
                    piece(autotile.inner_x, autotile.inner_y + def.sprite.h),
                    piece(autotile.inner_x + def.sprite.w, autotile.inner_y + def.sprite.h)};
            canvas->registerAutotile(def.id, autotile.over, block, inner);
        }
    }

    for (const auto& def : catalog.entities()) {
        QPixmap cropped = crop_sprite(def.sprite, def.color);
        canvas->registerEntityPixmap(QString::fromStdString(def.type), cropped);
    }
}

void EditorWindow::rebuildZoneList() {
    zone_list->blockSignals(true);
    zone_list->clear();

    for (const auto& z : world.get_zones()) {
        const std::string label = z.get_id() + " (" + zone_kind_to_string(z.get_kind()) + ")";
        zone_list->addItem(QString::fromStdString(label));
    }

    if (current_zone < world.zone_count()) {
        zone_list->setCurrentRow(static_cast<int>(current_zone));
    }
    zone_list->blockSignals(false);
}

void EditorWindow::refreshPalette(ZoneKind kind) {
    palette_list->clear();

    for (const auto& def : catalog.tiles()) {
        if (def.layer != TileLayer::Ground || !def.allowed_in(kind)) continue;
        auto* item = new QListWidgetItem(QIcon(canvas->getTilePixmap(def.id)), QString::fromStdString(def.name), palette_list);
        item->setData(ROLE_ITEM_KIND, ITEM_TILE);
        item->setData(ROLE_ITEM_KEY, def.id);
    }

    for (const auto& def : catalog.tiles()) {
        if (def.layer != TileLayer::Objects || !def.allowed_in(kind)) continue;
        auto* item = new QListWidgetItem(QIcon(canvas->getTilePixmap(def.id)),
                                         QString::fromStdString(def.name), palette_list);
        item->setData(ROLE_ITEM_KIND, ITEM_TILE);
        item->setData(ROLE_ITEM_KEY, def.id);
    }

    for (const auto& def : catalog.entities()) {
        if (!def.allowed_in(kind)) continue;
        QString qtype = QString::fromStdString(def.type);
        QPixmap icon_pix = canvas->getEntityPixmap(qtype).scaled(
            32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        auto* item = new QListWidgetItem(QIcon(icon_pix),
                                         QString::fromStdString(def.name), palette_list);
        item->setData(ROLE_ITEM_KIND, ITEM_ENTITY);
        item->setData(ROLE_ITEM_KEY, qtype);
    }

    if (palette_list->count() > 0) {
        palette_list->setCurrentRow(0);
    }
}

void EditorWindow::newWorld() {
    const auto reply = QMessageBox::question(
        this, "New World", "¿Descartar el mapa actual?",
        QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    world = make_default_world(catalog);
    input_map_name->clear();
    current_zone = 0;
    rebuildZoneList();
    activateZone(0);
}

void EditorWindow::addInteriorZone() {
    bool ok = false;
    const QString text = QInputDialog::getText(
        this, "New Interior Zone", "ID de la zona (ej: house_1):",
        QLineEdit::Normal, "", &ok);
    const std::string id = text.trimmed().toStdString();
    if (!ok || id.empty()) return;

    try {
        Zone interior(id, ZoneKind::Interior, 12, 10,
                      catalog.default_ground_for(ZoneKind::Interior));
        world.add_zone(std::move(interior));
        rebuildZoneList();
        activateZone(world.zone_count() - 1);
    } catch (const std::exception& e) {
        if (current_zone < world.zone_count()) {
            canvas->setZone(&world.get_zone(current_zone));
        }
        QMessageBox::warning(this, "Error al crear zona", e.what());
    }
}

void EditorWindow::deleteCurrentZone() {
    if (current_zone >= world.zone_count()) return;
    const Zone& z = world.get_zone(current_zone);

    if (z.get_kind() != ZoneKind::Interior) {
        QMessageBox::information(
            this, "Delete Zone",
            "La granja, el pueblo y las minas son obligatorios.");
        return;
    }

    const auto reply = QMessageBox::question(
        this, "Delete Zone",
        QString("¿Eliminar la zona '%1'?").arg(QString::fromStdString(z.get_id())),
        QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) return;

    try {
        const std::string zone_id = z.get_id();
        world.remove_zone(zone_id);
        current_zone = 0;
        rebuildZoneList();
        activateZone(0);
    } catch (const std::exception& e) {
        if (current_zone < world.zone_count()) {
            canvas->setZone(&world.get_zone(current_zone));
        }
        QMessageBox::warning(this, "Error al eliminar zona", e.what());
    }
}

void EditorWindow::exportToml() {
    const std::string map_name = input_map_name->text().trimmed().toStdString();
    if (map_name.empty()) {
        QMessageBox::warning(this, "Invalid Map", "The world must have a name.");
        return;
    }
    const Zone* farm = world.find_zone("farm");
    const bool has_cabin = farm && std::any_of(farm->get_entities().begin(), farm->get_entities().end(),
        [](const EntityPlacement& e) { return e.type == "cabin"; });

    if (!has_cabin) {
        QMessageBox::warning(this, "Invalid Map", "The cabin must be located on the farm.");
        return;
    }

    const QString maps_dir = QStringLiteral(MAPS_DIR);
    QDir().mkpath(maps_dir);

    QString default_path = maps_dir + "/" + QString::fromStdString(map_name) + ".toml";
    QString filepath = QFileDialog::getSaveFileName(
        this, "Save Map", default_path, "TOML (*.toml)");
    if (filepath.isEmpty()) return;

    try {
        world.set_name(map_name);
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
        const size_t unknown_cells = countUnknownTiles();
        input_map_name->setText(QString::fromStdString(world.get_name()));

        int start_idx = world.zone_index(world.get_start_zone());
        if (start_idx == -1 && world.zone_count() > 0) {
            start_idx = 0;
        }

        current_zone = (start_idx != -1) ? static_cast<size_t>(start_idx) : 0;
        rebuildZoneList();
        if (world.zone_count() > 0) {
            activateZone(current_zone);
        } else {
            canvas->setZone(nullptr);
        }

        if (unknown_cells > 0) {
            QMessageBox::warning(
                this, "Unknown Tiles",
                QString("El mapa contiene %1 celdas con IDs de tile que no figuran en el catálogo.")
                    .arg(unknown_cells));
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Error", QString("Invalid or corrupted TOML file: ") + e.what());
    }
}
