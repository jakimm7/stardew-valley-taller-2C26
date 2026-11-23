//
// Created by lorenzopuchetta on 27/10/26.
//

#include "editor_window.h"

#include <QCheckBox>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <array>
#include <utility>

#include "../common_src/collision_calculator.h"
#include "../common_src/map_validator.h"
#include "../common_src/world_map_io.h"

#include "footprint_sync.h"
#include "warp_generator.h"
#include "world_template.h"

namespace {

// Que guarda cada item de la paleta: si es un tile o una entidad, y su id / type.
constexpr int ROLE_ITEM_KIND = Qt::UserRole;
constexpr int ROLE_ITEM_KEY = Qt::UserRole + 1;
constexpr int ITEM_TILE = 0;
constexpr int ITEM_ENTITY = 1;

QPixmap to_cell(const QPixmap& pixmap) {
    return pixmap.scaled(MapCanvas::TILE_PX, MapCanvas::TILE_PX, Qt::IgnoreAspectRatio,
                         Qt::FastTransformation);
}

}  // namespace

EditorWindow::EditorWindow(TileCatalog loaded_catalog, QWidget* parent):
        QMainWindow(parent),
        catalog(std::move(loaded_catalog)),
        world(WorldTemplate(catalog).build()) {
    setupUi();
    canvas->setCatalog(&catalog);
    buildPixmaps();
    rebuildZoneList();
    activateZone(0);
}

void EditorWindow::setupUi() {
    auto* central = new QWidget(this);
    auto* main_layout = new QHBoxLayout(central);

    auto* side_panel = new QWidget();
    side_panel->setFixedWidth(240);
    auto* side_layout = new QVBoxLayout(side_panel);

    auto* btn_new_world = new QPushButton("Nuevo mundo");

    input_map_name = new QLineEdit();
    input_map_name->setPlaceholderText("Ej: Granja del sur");

    zone_list = new QListWidget();
    zone_list->setFixedHeight(180);

    auto* zone_btns_layout = new QHBoxLayout();
    auto* btn_add_interior = new QPushButton("+ Interior");
    auto* btn_del_zone = new QPushButton("Borrar zona");
    zone_btns_layout->addWidget(btn_add_interior);
    zone_btns_layout->addWidget(btn_del_zone);

    label_level = new QLabel("Nivel: -");

    input_music = new QLineEdit();
    input_music->setPlaceholderText("Ej: town_theme.ogg");

    spin_darkness = new QSpinBox();
    spin_darkness->setRange(0, MAX_DARKNESS);

    spin_cols = new QSpinBox();
    spin_cols->setRange(5, 100);
    spin_rows = new QSpinBox();
    spin_rows->setRange(5, 100);
    auto* dims_layout = new QHBoxLayout();
    dims_layout->addWidget(spin_cols);
    dims_layout->addWidget(spin_rows);
    auto* btn_resize = new QPushButton("Cambiar tamaño");

    combo_tool = new QComboBox();
    combo_tool->addItem("Capa: suelo", static_cast<int>(MapCanvas::Tool::Ground));
    combo_tool->addItem("Capa: objetos", static_cast<int>(MapCanvas::Tool::Objects));
    combo_tool->addItem("Herramienta: entidad", static_cast<int>(MapCanvas::Tool::Entity));
    combo_tool->addItem("Herramienta: spawn", static_cast<int>(MapCanvas::Tool::Spawn));
    combo_tool->addItem("Herramienta: borrar", static_cast<int>(MapCanvas::Tool::Eraser));

    auto* chk_collision = new QCheckBox("Ver colisión");

    palette_list = new QListWidget();

    auto* io_btns_layout = new QHBoxLayout();
    auto* btn_load = new QPushButton("Abrir (.toml)");
    auto* btn_save = new QPushButton("Guardar (.toml)");
    io_btns_layout->addWidget(btn_load);
    io_btns_layout->addWidget(btn_save);

    side_layout->addWidget(btn_new_world);
    side_layout->addWidget(new QLabel("Nombre del mundo:"));
    side_layout->addWidget(input_map_name);
    side_layout->addWidget(new QLabel("Zonas:"));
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
    side_layout->addWidget(combo_tool);
    side_layout->addWidget(chk_collision);
    side_layout->addWidget(new QLabel("Elementos:"));
    side_layout->addWidget(palette_list);
    side_layout->addLayout(io_btns_layout);

    canvas = new MapCanvas(this);
    auto* scroll_area = new QScrollArea();
    scroll_area->setWidget(canvas);

    main_layout->addWidget(side_panel);
    main_layout->addWidget(scroll_area, 1);
    setCentralWidget(central);

    connect(btn_new_world, &QPushButton::clicked, this, &EditorWindow::newWorld);
    connect(btn_add_interior, &QPushButton::clicked, this, &EditorWindow::addInteriorZone);
    connect(btn_del_zone, &QPushButton::clicked, this, &EditorWindow::deleteCurrentZone);
    connect(btn_save, &QPushButton::clicked, this, &EditorWindow::exportToml);
    connect(btn_load, &QPushButton::clicked, this, &EditorWindow::importToml);
    connect(chk_collision, &QCheckBox::toggled, canvas, &MapCanvas::setShowCollision);

    connect(zone_list, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row >= 0)
            activateZone(static_cast<size_t>(row));
    });

    connect(input_music, &QLineEdit::editingFinished, this, [this] {
        world.get_zone(current_zone).set_music(input_music->text().trimmed().toStdString());
    });

    connect(spin_darkness, QOverload<int>::of(&QSpinBox::valueChanged), this,
            [this](int value) { world.get_zone(current_zone).set_darkness(value); });

    connect(btn_resize, &QPushButton::clicked, this,
            [this] { canvas->resizeMap(spin_cols->value(), spin_rows->value()); });

    connect(combo_tool, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        canvas->setTool(static_cast<MapCanvas::Tool>(combo_tool->itemData(idx).toInt()));
    });

    connect(palette_list, &QListWidget::currentItemChanged, this,
            [this](const QListWidgetItem* current, const QListWidgetItem* /*previous*/) {
                onPaletteItem(current);
            });
}

// sprites

void EditorWindow::buildPixmaps() {
    SpriteLoader loader(QStringLiteral(ASSETS_DIR));

    for (const TileDef& def: catalog.tiles()) {
        canvas->registerTilePixmap(
                def.id, to_cell(loader.crop_at(def.sprite, def.sprite.x, def.sprite.y, def.color,
                                               def.recolor)));
        registerAutotiles(loader, def);
    }
    if (const TileDef* fence = catalog.find_tile(FENCE_TILE_ID)) {
        std::array<QPixmap, FENCE_PIECE_COUNT> pieces;
        for (int i = 0; i < FENCE_PIECE_COUNT; i++) {
            const SheetPoint origin = fence_piece_origin(static_cast<FencePiece>(i));
            pieces[i] =
                    to_cell(loader.crop_at(fence->sprite, origin.x, origin.y, fence->color, {}));
        }
        canvas->registerFencePieces(pieces);
    }
    for (const EntityDef& def: catalog.entities()) {
        canvas->registerEntityPixmap(QString::fromStdString(def.type),
                                     loader.crop(def.sprite, def.color));
    }
}

void EditorWindow::registerAutotiles(SpriteLoader& loader, const TileDef& def) {
    const int w = def.sprite.w;
    const int h = def.sprite.h;
    for (const AutotileDef& autotile: def.autotiles) {
        auto piece = [&](int x, int y) {
            return to_cell(loader.crop_at(def.sprite, x, y, def.color, autotile.recolor));
        };
        std::array<QPixmap, 9> block;
        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 3; col++) {
                block[row * 3 + col] =
                        piece(autotile.block_x + col * w, autotile.block_y + row * h);
            }
        }
        const std::array<QPixmap, 4> inner = {piece(autotile.inner_x, autotile.inner_y),
                                              piece(autotile.inner_x + w, autotile.inner_y),
                                              piece(autotile.inner_x, autotile.inner_y + h),
                                              piece(autotile.inner_x + w, autotile.inner_y + h)};
        canvas->registerAutotile(def.id, autotile.over, block, inner);
    }
}

// zonas y paleta

void EditorWindow::rebuildZoneList() {
    const QSignalBlocker block(zone_list);
    zone_list->clear();
    for (const Zone& z: world.get_zones()) {
        const std::string label = z.get_id() + " (" + ZoneKindNames::to_string(z.get_kind()) + ")";
        zone_list->addItem(QString::fromStdString(label));
    }
    zone_list->setCurrentRow(static_cast<int>(current_zone));
}

void EditorWindow::activateZone(size_t index) {
    if (index >= world.zone_count())
        return;
    current_zone = index;
    Zone& z = world.get_zone(current_zone);
    const bool is_mine = z.get_kind() == ZoneKind::Mine;

    {
        const QSignalBlocker b1(zone_list);
        const QSignalBlocker b2(input_music);
        const QSignalBlocker b3(spin_darkness);
        const QSignalBlocker b4(spin_cols);
        const QSignalBlocker b5(spin_rows);
        zone_list->setCurrentRow(static_cast<int>(current_zone));
        input_music->setText(QString::fromStdString(z.get_music()));
        spin_darkness->setValue(z.get_darkness());
        spin_darkness->setEnabled(is_mine);
        spin_cols->setValue(z.get_cols());
        spin_rows->setValue(z.get_rows());
    }
    label_level->setText(is_mine ? QString("Nivel: %1").arg(z.get_level()) : QString("Nivel: -"));

    canvas->setDefaultGround(catalog.default_ground_for(z.get_kind()));
    canvas->setZone(&z);
    refreshPalette(z.get_kind());
}

// La paleta muestra solo lo que el catalogo permite en este tipo de zona: suelos, objetos y
// entidades.
void EditorWindow::refreshPalette(ZoneKind kind) {
    palette_list->clear();

    for (TileLayer layer: {TileLayer::Ground, TileLayer::Objects}) {
        for (const TileDef& def: catalog.tiles()) {
            if (def.layer != layer || !def.allowed_in(kind))
                continue;
            auto* item = new QListWidgetItem(QIcon(canvas->getTilePixmap(def.id)),
                                             QString::fromStdString(def.name), palette_list);
            item->setData(ROLE_ITEM_KIND, ITEM_TILE);
            item->setData(ROLE_ITEM_KEY, def.id);
        }
    }

    for (const EntityDef& def: catalog.entities()) {
        if (!def.allowed_in(kind))
            continue;
        const QString type = QString::fromStdString(def.type);
        const QPixmap icon =
                canvas->getEntityPixmap(type).scaled(MapCanvas::TILE_PX, MapCanvas::TILE_PX,
                                                     Qt::KeepAspectRatio, Qt::SmoothTransformation);
        auto* item =
                new QListWidgetItem(QIcon(icon), QString::fromStdString(def.name), palette_list);
        item->setData(ROLE_ITEM_KIND, ITEM_ENTITY);
        item->setData(ROLE_ITEM_KEY, type);
    }

    if (palette_list->count() > 0) {
        palette_list->setCurrentRow(0);
    }
}

void EditorWindow::selectTool(MapCanvas::Tool tool) {
    const int idx = combo_tool->findData(static_cast<int>(tool));
    if (idx != -1)
        combo_tool->setCurrentIndex(idx);
}

// Elegir un item de la paleta lo deja listo para pintar y cambia a la herramienta que corresponde.
void EditorWindow::onPaletteItem(const QListWidgetItem* item) {
    if (!item)
        return;

    if (item->data(ROLE_ITEM_KIND).toInt() == ITEM_TILE) {
        const auto tile_id = static_cast<uint16_t>(item->data(ROLE_ITEM_KEY).toUInt());
        if (const TileDef* def = catalog.find_tile(tile_id)) {
            canvas->setCurrentTile(tile_id, def->layer);
            selectTool(def->layer == TileLayer::Objects ? MapCanvas::Tool::Objects :
                                                          MapCanvas::Tool::Ground);
        }
    } else {
        const std::string type = item->data(ROLE_ITEM_KEY).toString().toStdString();
        if (const EntityDef* def = catalog.find_entity(type)) {
            canvas->setCurrentEntity(*def);
            selectTool(MapCanvas::Tool::Entity);
        }
    }
}

void EditorWindow::showErrors(const QString& title, const QString& intro,
                              const std::vector<std::string>& errors) {
    QStringList lines;
    for (const std::string& err: errors) {
        lines.append(QString::fromStdString("• " + err));
    }
    QMessageBox::warning(this, title, intro + lines.join("\n"));
}

// acciones

void EditorWindow::newWorld() {
    const auto reply = QMessageBox::question(this, "Nuevo mundo", "¿Descartar el mapa actual?",
                                             QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes)
        return;

    world = WorldTemplate(catalog).build();
    input_map_name->clear();
    current_zone = 0;
    rebuildZoneList();
    activateZone(0);
}

void EditorWindow::addInteriorZone() {
    bool ok = false;
    const QString text = QInputDialog::getText(
            this, "Nuevo interior", "Id de la zona (ej: house_1):", QLineEdit::Normal, "", &ok);
    const std::string id = text.trimmed().toStdString();
    if (!ok || id.empty())
        return;

    try {
        world.add_zone(WorldTemplate(catalog).make_interior(id));
        rebuildZoneList();
        activateZone(world.zone_count() - 1);
    } catch (const std::exception& e) {
        canvas->setZone(&world.get_zone(current_zone));
        QMessageBox::warning(this, "No se pudo crear la zona", e.what());
    }
}

void EditorWindow::deleteCurrentZone() {
    const Zone& z = world.get_zone(current_zone);
    const std::string id = z.get_id();
    const bool required = z.get_kind() != ZoneKind::Interior || id == HOME_ZONE_ID ||
                          id == MARKET_ZONE_ID || id == COMMUNITY_CENTER_ZONE_ID;
    if (required) {
        QMessageBox::information(this, "Borrar zona",
                                 "Esta zona es obligatoria y no se puede borrar.");
        return;
    }

    const auto reply = QMessageBox::question(
            this, "Borrar zona", QString("¿Borrar la zona '%1'?").arg(QString::fromStdString(id)),
            QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes)
        return;

    world.remove_zone(id);
    current_zone = 0;
    rebuildZoneList();
    activateZone(0);
}

// Guardar: reglas -> colision -> warps -> colision -> validacion completa -> archivo.
void EditorWindow::exportToml() {
    const std::string map_name = input_map_name->text().trimmed().toStdString();
    if (map_name.empty()) {
        QMessageBox::warning(this, "Mapa inválido", "El mundo tiene que tener nombre.");
        return;
    }
    world.set_name(map_name);

    std::vector<std::string> errors = MapValidator(world).validate_rules();
    if (errors.empty()) {
        const CollisionCalculator collisions(catalog);
        auto compute_collisions = [&]() {
            for (size_t i = 0; i < world.zone_count(); i++) {
                Zone& zone = world.get_zone(i);
                zone.set_collision(collisions.compute(zone));
            }
        };
        compute_collisions();
        WarpGenerator(world, catalog).generate();
        compute_collisions();
        errors = MapValidator(world).validate_with_catalog(catalog);
    }
    canvas->update();
    if (!errors.empty()) {
        showErrors("Mapa inválido", "No se guardó. Hay que corregir:\n\n", errors);
        return;
    }

    const QString maps_dir = QStringLiteral(MAPS_DIR);
    QDir().mkpath(maps_dir);
    const QString default_path = maps_dir + "/" + QString::fromStdString(map_name) + ".toml";
    const QString filepath =
            QFileDialog::getSaveFileName(this, "Guardar mapa", default_path, "TOML (*.toml)");
    if (filepath.isEmpty())
        return;

    try {
        WorldMapIO::save(filepath.toStdString(), world);
        QMessageBox::information(this, "Guardar", "Mapa guardado.");
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Error", QString("No se pudo guardar: ") + e.what());
    }
}

// Abrir: un mapa que no cumple las reglas igual se abre (con aviso), para poder arreglarlo.
void EditorWindow::importToml() {
    const QString filepath = QFileDialog::getOpenFileName(
            this, "Abrir mapa", QStringLiteral(MAPS_DIR), "TOML (*.toml)");
    if (filepath.isEmpty())
        return;

    try {
        WorldMap loaded = WorldMapIO::load(filepath.toStdString());
        // El catalogo define el tamaño de cada entidad: al abrir, las del mapa se ajustan a el
        std::vector<std::string> errors = FootprintSync(catalog).apply(loaded);
        const std::vector<std::string> invalid =
                MapValidator(loaded).validate_with_catalog(catalog);
        errors.insert(errors.end(), invalid.begin(), invalid.end());
        if (!errors.empty()) {
            showErrors(
                    "Mapa con problemas",
                    "El mapa se abre para que puedas arreglarlo, pero tiene estos problemas:\n\n",
                    errors);
        }

        world = std::move(loaded);
        input_map_name->setText(QString::fromStdString(world.get_name()));
        current_zone = static_cast<size_t>(world.zone_index(world.get_start_zone()));
        rebuildZoneList();
        activateZone(current_zone);
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "No se pudo abrir",
                              QString("Archivo TOML inválido: ") + e.what());
    }
}
