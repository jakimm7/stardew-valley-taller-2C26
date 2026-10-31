//
// Created by lorenzopuchetta on 27/10/26.
//

#include "editor_window.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

EditorWindow::EditorWindow(QWidget* parent):
        QMainWindow(parent),
        canvas(nullptr),
        palette_list(nullptr),
        input_map_name(nullptr),
        spin_cols(nullptr),
        spin_rows(nullptr),
        combo_slice_size(nullptr),
        combo_layer(nullptr),
        current_tileset_name("default_palette") {
    setupUi();
    loadDefaultPlaceholders();
    setWindowTitle("Stardew Valley - Map Editor");
    resize(1100, 750);
}

void EditorWindow::setupUi() {
    auto central_widget = new QWidget(this);
    setCentralWidget(central_widget);

    auto main_layout = new QHBoxLayout(central_widget);
    main_layout->setContentsMargins(8, 8, 8, 8);
    main_layout->setSpacing(10);

    // ================= PANEL IZQUIERDO (Fijo y ordenado) =================
    auto sidebar = new QWidget(this);
    sidebar->setFixedWidth(290);
    auto sidebar_layout = new QVBoxLayout(sidebar);
    sidebar_layout->setContentsMargins(0, 0, 0, 0);

    // 1. Configuración del Mapa
    auto group_map = new QGroupBox("Propiedades del Mapa", this);
    auto map_layout = new QVBoxLayout(group_map);

    map_layout->addWidget(new QLabel("Nombre del Mapa:"));
    input_map_name = new QLineEdit("Granja Principal", this);
    map_layout->addWidget(input_map_name);

    auto size_layout = new QHBoxLayout();
    spin_cols = new QSpinBox(this);
    spin_cols->setRange(5, 150);
    spin_cols->setValue(20);
    spin_cols->setPrefix("Ancho: ");

    spin_rows = new QSpinBox(this);
    spin_rows->setRange(5, 150);
    spin_rows->setValue(15);
    spin_rows->setPrefix("Alto: ");

    size_layout->addWidget(spin_cols);
    size_layout->addWidget(spin_rows);
    map_layout->addLayout(size_layout);

    auto btn_resize = new QPushButton("Aplicar Tamaño", this);
    map_layout->addWidget(btn_resize);
    sidebar_layout->addWidget(group_map);

    // 2. Selección de Capa
    auto group_layer = new QGroupBox("Capa de Edición", this);
    auto layer_layout = new QVBoxLayout(group_layer);
    combo_layer = new QComboBox(this);
    combo_layer->addItem("Capa 1: Suelo (Base)");
    combo_layer->addItem("Capa 2: Objetos / Decoración");
    combo_layer->addItem("Goma de Borrar (Objetos)");
    layer_layout->addWidget(combo_layer);
    layer_layout->addWidget(new QLabel("Tip: Click derecho borra objetos."));
    sidebar_layout->addWidget(group_layer);

    // 3. Carga de Assets y Paleta Visual
    auto group_assets = new QGroupBox("Assets / Tileset", this);
    auto assets_layout = new QVBoxLayout(group_assets);

    auto slice_layout = new QHBoxLayout();
    slice_layout->addWidget(new QLabel("Recorte PNG:"));
    combo_slice_size = new QComboBox(this);
    combo_slice_size->addItem("16 x 16 px", 16);
    combo_slice_size->addItem("32 x 32 px", 32);
    combo_slice_size->addItem("48 x 48 px", 48);
    slice_layout->addWidget(combo_slice_size);
    assets_layout->addLayout(slice_layout);

    auto btn_load_sheet = new QPushButton("Cargar Tileset (Hoja PNG)...", this);
    auto btn_load_folder = new QPushButton("Cargar Carpeta de Sprites...", this);
    assets_layout->addWidget(btn_load_sheet);
    assets_layout->addWidget(btn_load_folder);

    palette_list = new QListWidget(this);
    palette_list->setViewMode(QListView::IconMode);
    palette_list->setIconSize(QSize(40, 40));
    palette_list->setGridSize(QSize(52, 52));
    palette_list->setResizeMode(QListView::Adjust);
    palette_list->setMovement(QListView::Static);
    assets_layout->addWidget(palette_list);

    sidebar_layout->addWidget(group_assets, 1);  // Se estira verticalmente

    // 4. Botón Guardar TOML
    auto btn_export = new QPushButton("Guardar Mapa (.toml)", this);
    btn_export->setMinimumHeight(40);
    btn_export->setStyleSheet("font-weight: bold; background-color: #2e7d32; color: white;");
    sidebar_layout->addWidget(btn_export);

    // ================= PANEL DERECHO (Lienzo Centrado con Scroll) =================
    auto scroll_area = new QScrollArea(this);
    scroll_area->setAlignment(Qt::AlignCenter);
    scroll_area->setStyleSheet(
            "QScrollArea { background-color: #1e1e2e; border: 1px solid #444; }");

    canvas = new MapCanvas(20, 15, 32, this);
    scroll_area->setWidget(canvas);

    main_layout->addWidget(sidebar);
    main_layout->addWidget(scroll_area, 1);

    // ================= CONEXIONES =================
    connect(btn_resize, &QPushButton::clicked, this,
            [this]() { canvas->resizeMap(spin_cols->value(), spin_rows->value()); });

    connect(combo_layer, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index == 0)
            canvas->setActiveLayer(MapCanvas::EditLayer::Ground);
        else if (index == 1)
            canvas->setActiveLayer(MapCanvas::EditLayer::Objects);
        else
            canvas->setActiveLayer(MapCanvas::EditLayer::Eraser);
    });

    connect(palette_list, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        auto tile_id = static_cast<uint16_t>(item->data(Qt::UserRole).toUInt());
        canvas->setCurrentTile(tile_id);
    });

    connect(btn_load_sheet, &QPushButton::clicked, this, &EditorWindow::loadTilesetSheet);
    connect(btn_load_folder, &QPushButton::clicked, this, &EditorWindow::loadSpritesFolder);
    connect(btn_export, &QPushButton::clicked, this, &EditorWindow::exportToml);
}

void EditorWindow::loadDefaultPlaceholders() {
    palette_list->clear();
    canvas->clearTilePixmaps();

    struct Placeholder {
        uint16_t id;
        QString name;
        QColor color;
    };

    const std::vector<Placeholder> defaults = {
            {1, "Pasto", QColor(76, 175, 80)},    {2, "Tierra", QColor(141, 110, 99)},
            {3, "Agua", QColor(41, 182, 246)},    {4, "Piedra", QColor(158, 158, 158)},
            {5, "Madera", QColor(161, 136, 127)}, {6, "Arbusto", QColor(46, 125, 50)},
            {7, "Flores", QColor(233, 30, 99)},   {8, "Arena", QColor(255, 241, 118)}};

    for (const auto& item_data: defaults) {
        QPixmap pix(32, 32);
        pix.fill(item_data.color);

        canvas->registerTilePixmap(item_data.id, pix);

        auto item = new QListWidgetItem(QIcon(pix), QString::number(item_data.id));
        item->setToolTip(item_data.name);
        item->setData(Qt::UserRole, static_cast<unsigned int>(item_data.id));
        palette_list->addItem(item);
    }
}

void EditorWindow::loadTilesetSheet() {
    QString filepath = QFileDialog::getOpenFileName(this, "Seleccionar Hoja de Tileset", "",
                                                    "Imagenes PNG (*.png *.bmp *.jpg)");
    if (filepath.isEmpty())
        return;

    QPixmap sheet(filepath);
    if (sheet.isNull()) {
        QMessageBox::warning(this, "Error", "No se pudo abrir la imagen seleccionada.");
        return;
    }

    int slice = combo_slice_size->currentData().toInt();
    int sheet_cols = sheet.width() / slice;
    int sheet_rows = sheet.height() / slice;

    if (sheet_cols <= 0 || sheet_rows <= 0) {
        QMessageBox::warning(this, "Error", "La imagen es más chica que el tamaño de recorte.");
        return;
    }

    palette_list->clear();
    canvas->clearTilePixmaps();
    current_tileset_name = QFileInfo(filepath).fileName();

    uint16_t next_id = 1;
    for (int y = 0; y < sheet_rows; ++y) {
        for (int x = 0; x < sheet_cols; ++x) {
            QPixmap tile = sheet.copy(x * slice, y * slice, slice, slice);
            canvas->registerTilePixmap(next_id, tile);

            auto item = new QListWidgetItem(QIcon(tile), QString::number(next_id));
            item->setData(Qt::UserRole, static_cast<unsigned int>(next_id));
            palette_list->addItem(item);

            ++next_id;
        }
    }

    canvas->setCurrentTile(1);
}

void EditorWindow::loadSpritesFolder() {
    QString dirpath = QFileDialog::getExistingDirectory(this, "Seleccionar Carpeta de Sprites");
    if (dirpath.isEmpty())
        return;

    QDir dir(dirpath);
    QStringList files = dir.entryList({"*.png", "*.bmp", "*.jpg"}, QDir::Files, QDir::Name);
    if (files.isEmpty()) {
        QMessageBox::warning(this, "Carpeta vacía", "No se encontraron imágenes en esa carpeta.");
        return;
    }

    palette_list->clear();
    canvas->clearTilePixmaps();
    current_tileset_name = dir.dirName();

    uint16_t next_id = 1;
    for (const QString& filename: files) {
        QPixmap tile(dir.filePath(filename));
        if (tile.isNull())
            continue;

        canvas->registerTilePixmap(next_id, tile);

        auto item = new QListWidgetItem(QIcon(tile), QString::number(next_id));
        item->setToolTip(filename);
        item->setData(Qt::UserRole, static_cast<unsigned int>(next_id));
        palette_list->addItem(item);

        ++next_id;
    }

    canvas->setCurrentTile(1);
}

void EditorWindow::exportToml() {
    QString filepath = QFileDialog::getSaveFileName(this, "Guardar Mapa como TOML",
                                                    "mapa_granja.toml", "Archivos TOML (*.toml)");
    if (filepath.isEmpty())
        return;

    if (!filepath.endsWith(".toml")) {
        filepath += ".toml";
    }

    const std::string map_name = input_map_name->text().trimmed().toStdString();
    const std::string tileset = current_tileset_name.toStdString();

    if (canvas->saveToToml(filepath.toStdString(), map_name.empty() ? "SinNombre" : map_name,
                           tileset)) {
        QMessageBox::information(this, "Mapa Guardado",
                                 "El archivo TOML se generó correctamente en:\n" + filepath);
    } else {
        QMessageBox::critical(this, "Error", "No se pudo escribir el archivo en esa ubicación.");
    }
}
