//
// Created by lorenzopuchetta on 27/10/26.
//

#include "map_canvas.h"

#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <fstream>
#include <toml++/toml.hpp>


MapCanvas::MapCanvas(int initial_cols, int initial_rows, int initial_tile_size, QWidget* parent) :
QWidget(parent), cols(initial_cols), rows(initial_rows), tile_size(initial_tile_size), current_selected_tile(1),
activeLayer(EditLayer::Ground), hover_x(-1), hover_y(-1), layer_ground(static_cast<size_t>(initial_cols * initial_rows), 1),
layer_objects(static_cast<size_t>(initial_cols * initial_rows), 0) {

    setFixedSize(cols * tile_size,  rows * tile_size );
    setMouseTracking(true);
}

void MapCanvas::setCurrentTile(uint16_t tile_id) {
    current_selected_tile = tile_id;
}

void MapCanvas::setActiveLayer(EditLayer layer) {
    activeLayer = layer;
}

void MapCanvas::registerTilePixmap(uint16_t tile_id, const QPixmap& pixmap) {
    tile_pixmaps[tile_id] = pixmap;
    update();
}

void MapCanvas::resizeMap(int new_cols, int new_rows) {
    std::vector<uint16_t> new_ground(static_cast<size_t>(new_cols * new_rows), 1);
    std::vector<uint16_t> new_objects(static_cast<size_t>(new_cols * new_rows), 0);

    int copy_cols = std::min(cols, new_cols);
    int copy_rows = std::min(rows, new_rows);

    for (int y = 0; y < copy_rows; y++) {
        for (int x = 0; x < copy_cols; x++) {
            auto old_idx = static_cast<size_t>(y * cols + x);
            auto new_idx = static_cast<size_t>(y * new_cols + x);
            new_ground[new_idx] = layer_ground[old_idx];
            new_objects[new_idx] = layer_objects[old_idx];
        }
    }

    cols = new_cols;
    rows = new_rows;
    layer_ground = std::move(new_ground);
    layer_objects = std::move(new_objects);

    setFixedSize(cols * tile_size,  rows * tile_size);
    update();
}

void MapCanvas::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            auto idx = static_cast<size_t>(y * cols + x);
            QRect rect(x * tile_size, y * tile_size, tile_size, tile_size);

            uint16_t ground_id = layer_ground[idx];
            if (tile_pixmaps.contains(ground_id)) {
                painter.drawPixmap(rect, tile_pixmaps[ground_id]);
            } else {
                painter.fillRect(rect, QColor(45, 55, 65));
            }

            uint16_t obj_id = layer_objects[idx];
            if (obj_id != 0 && tile_pixmaps.contains(obj_id)) {
                painter.drawPixmap(rect, tile_pixmaps[obj_id]);
            }

            painter.setPen(QPen(QColor(0,0,0,70), 1, Qt::SolidLine));
            painter.drawRect(rect);
        }
    }

    if (hover_x >= 0 && hover_x < cols && hover_y >= 0 && hover_y < rows) {
        QRect hover_rect(hover_x * tile_size, hover_y *tile_size, tile_size, tile_size);
        painter.fillRect(hover_rect, QColor(255,255,255,55));
        painter.setPen(QPen(Qt::white, 2));
        painter.drawRect(hover_rect);
    }
}

void MapCanvas::applyToolAt(int x_pixels, int y_pixels) {
    int grid_x = x_pixels / tile_size;
    int grid_y = y_pixels / tile_size;

    if (grid_x >= 0 && grid_x < cols && grid_y >= 0 && grid_y < rows) {
        auto idx = static_cast<size_t>(grid_y * cols + grid_x);
        if (activeLayer == EditLayer::Ground) {
            layer_ground[idx] = current_selected_tile;
        } else if (activeLayer == EditLayer::Objects) {
            if (current_selected_tile == CABIN) {
                std::replace(layer_objects.begin(), layer_objects.end(),
                    static_cast<uint16_t>(CABIN), static_cast<uint16_t>(EMPTY));
            }
            layer_objects[idx] = current_selected_tile;
        } else if (activeLayer == EditLayer::Eraser) {
            layer_objects[idx] = EMPTY;
        }
        update();
    }
}

void MapCanvas::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        applyToolAt(event->pos().x(), event->pos().y());
    } else if (event->button() == Qt::RightButton) {
        int grid_x = event->pos().x() / tile_size;
        int grid_y = event->pos().y() / tile_size;
        if (grid_x >= 0 && grid_x < cols && grid_y >= 0 && grid_y < rows) {
            layer_objects[static_cast<size_t>(grid_y * cols + grid_x)] = 0;
            update();
        }
    }
}

void MapCanvas::mouseMoveEvent(QMouseEvent* event) {
    hover_x = event->pos().x() / tile_size;
    hover_y = event->pos().y() / tile_size;

    if (event->buttons() & Qt::LeftButton) {
        applyToolAt(event->pos().x(), event->pos().y());
    }else {
        update();
    }
}

void MapCanvas::leaveEvent(QEvent* /*event*/) {
    hover_x = -1;
    hover_y = -1;
    update();
}

bool MapCanvas::hasCabin() const {
    return std::find(layer_objects.begin(), layer_objects.end(), CABIN) != layer_objects.end();
}

bool MapCanvas::saveToml(const std::string& filepath, const std::string& map_name) const {
    if (!hasCabin()) {
        return false;
    }
    int cabin_x = -1;
    int cabin_y = -1;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (layer_objects[static_cast<size_t>(r * cols + c)] == CABIN) {
                cabin_x = c;
                cabin_y = r;
                break;
            }
        }
    }

    toml::array ground_arr;
    for (uint16_t val : layer_ground) {
        ground_arr.push_back(static_cast<int64_t>(val));
    }

    toml::array objects_arr;
    for (uint16_t val : layer_objects) {
        objects_arr.push_back(static_cast<int64_t>(val));
    }

    toml::table root;
    root.insert("name", map_name);
    root.insert("cols", cols);
    root.insert("rows", rows);

    toml::table cabin_tbl;
    cabin_tbl.insert("x", cabin_x);
    cabin_tbl.insert("y", cabin_y);
    root.insert("cabin", cabin_tbl);

    toml::table layers_tbl;
    layers_tbl.insert("ground", ground_arr);
    layers_tbl.insert("objects", objects_arr);
    root.insert("layers", layers_tbl);

    std::ofstream file(filepath);
    if (!file.is_open()) {
        return false;
    }

    file << root << "\n";
    return file.good();
}

bool MapCanvas::loadFromToml(const std::string& filepath, std::string& out_map_name) {
    try {
        toml::table data = toml::parse_file(filepath);

        out_map_name = data["name"].value_or(std::string(""));
        int new_cols = data["cols"].value_or(0);
        int new_rows = data["rows"].value_or(0);
        if (new_cols <= 0 || new_rows <= 0) return false;

        const toml::array* ground_arr = data["layers"]["ground"].as_array();
        const toml::array* objects_arr = data["layers"]["objects"].as_array();
        size_t total_cells = static_cast<size_t>(new_cols * new_rows);

        if (!ground_arr || !objects_arr || ground_arr->size() != total_cells || objects_arr->size() != total_cells ) {
            return false;
        }

        std::vector<uint16_t> new_ground;
        new_ground.reserve(total_cells);
        for (const auto& elem : *ground_arr) {
            new_ground.push_back(static_cast<uint16_t>(elem.value_or(0)));
        }

        std::vector<uint16_t> new_objects;
        new_objects.reserve(total_cells);
        for (const auto& elem : *objects_arr) {
            new_objects.push_back(static_cast<uint16_t>(elem.value_or(0)));
        }

        cols = new_cols;
        rows = new_rows;
        layer_ground = std::move(new_ground);
        layer_objects = std::move(new_objects);

        setFixedSize(cols * tile_size, rows * tile_size);
        update();
        return true;
    } catch (std::exception&) {
        return false;
    }
}
