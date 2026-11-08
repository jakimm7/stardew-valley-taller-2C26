//
// Created by lorenzopuchetta on 27/10/26.
//

#include "map_canvas.h"

#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <optional>

MapCanvas::MapCanvas(int initial_tile_size, QWidget* parent) : QWidget(parent), tile_size(initial_tile_size) {
    setMouseTracking(true);
}

void MapCanvas::setZone(Zone* zone) {
    active_zone = zone;
    if (active_zone) {
        setFixedSize(active_zone->get_cols() * tile_size, active_zone->get_rows() * tile_size);
    }
    update();
}

void MapCanvas::setCurrentTile(uint16_t tile_id) {
    current_selected_tile = tile_id;
}

void MapCanvas::setCurrentEntity(const std::string& type, const std::string& id, int w, int h) {
    current_entity.type = type;
    current_entity.id = id;
    current_entity.w = w;
    current_entity.h = h;
}


void MapCanvas::setActiveLayer(EditLayer layer) {
    activeLayer = layer;
}

void MapCanvas::registerTilePixmap(uint16_t tile_id, const QPixmap& pixmap) {
    tile_pixmaps[tile_id] = pixmap;
    update();
}

void MapCanvas::registerEntityPixmap(const QString& type, const QPixmap& pixmap) {
    entity_pixmaps[type] = pixmap;
    update();
}
void MapCanvas::resizeMap(int new_cols, int new_rows, uint16_t fill) {
    if (!active_zone || new_cols <= 0 || new_rows <= 0) return;

    try {
        active_zone->resize(new_cols, new_rows, fill);
        setFixedSize(active_zone->get_cols() * tile_size, active_zone->get_rows() * tile_size);
        update();
    } catch (const std::exception&) {

    }
}



void MapCanvas::paintEvent(QPaintEvent* /*event*/) {
    if (!active_zone) return;
    QPainter painter(this);

    int cols = active_zone->get_cols();
    int rows = active_zone->get_rows();

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            QRect rect(x * tile_size, y * tile_size, tile_size, tile_size);

            const uint16_t ground_id = active_zone->ground_at(x, y);
            if (tile_pixmaps.contains(ground_id)) {
                painter.drawPixmap(rect, tile_pixmaps[ground_id]);
            } else {
                painter.fillRect(rect, QColor(45, 55, 65));
            }

            const uint16_t obj_id = active_zone->object_at(x, y);
            if (obj_id != EMPTY_TILE && tile_pixmaps.contains(obj_id)) {
                painter.drawPixmap(rect, tile_pixmaps[obj_id]);
            }

            painter.setPen(QPen(QColor(0, 0, 0 ,70), 1, Qt::SolidLine));
            painter.drawRect(rect);
        }
    }

    for (const auto& e : active_zone->get_entities()) {
        QRect ent_rect(e.x * tile_size, e.y * tile_size, e.w * tile_size, e.h * tile_size);
        QString qtype = QString::fromStdString(e.type);
        if (entity_pixmaps.contains(qtype) && !entity_pixmaps[qtype].isNull()) {
            // Sprite != footprint: se dibuja en su proporción, apoyado sobre la
            // fila inferior del footprint (el techo puede sobresalir hacia arriba).
            const QPixmap& pix = entity_pixmaps[qtype];
            const int draw_w = e.w * tile_size;
            const int draw_h = pix.height() * draw_w / pix.width();
            QRect sprite_rect(e.x * tile_size, (e.y + e.h) * tile_size - draw_h, draw_w, draw_h);
            painter.drawPixmap(sprite_rect, pix);
        } else {
            painter.fillRect(ent_rect, QColor(217, 87, 99, 180));
            painter.setPen(Qt::white);
            painter.drawText(ent_rect, Qt::AlignCenter, qtype);
        }
        painter.setPen(QPen(QColor(255, 215, 0, 180), 2));
        painter.drawRect(ent_rect);
    }

    for (const auto& w : active_zone->get_warps()) {
        QRect w_rect(w.x * tile_size, w.y * tile_size, tile_size, tile_size);
        painter.fillRect(w_rect, QColor(138, 43, 226, 160));
        painter.setPen(Qt::white);
        painter.drawText(w_rect, Qt::AlignCenter, "W");
    }

    if (active_zone->in_bounds(hover_x, hover_y)){
        const int hw = (activeLayer == EditLayer::Entity) ? current_entity.w : 1;
        const int hh = (activeLayer == EditLayer::Entity) ? current_entity.h : 1;
        QRect hover_rect(hover_x * tile_size, hover_y * tile_size, hw * tile_size, hh * tile_size);
        painter.fillRect(hover_rect, QColor(255, 255, 255, 55));
        painter.setPen(QPen(Qt::white, 2));
        painter.drawRect(hover_rect);
    }
}

void MapCanvas::eraseAt(int grid_x, int grid_y) {
    if (!active_zone || !active_zone->in_bounds(grid_x, grid_y)) return;

    // Primer click: limpia lo que haya encima (objeto, entidad, warp).
    // Si no había nada encima, resetea el suelo al relleno por defecto.
    const auto& ents = active_zone->get_entities();
    const auto& warps = active_zone->get_warps();
    const bool had_something =
            active_zone->object_at(grid_x, grid_y) != EMPTY_TILE ||
            std::any_of(ents.begin(), ents.end(),
                        [&](const EntityPlacement& e) { return covers(e, grid_x, grid_y); }) ||
            std::any_of(warps.begin(), warps.end(),
                        [&](const Warp& w) { return w.x == grid_x && w.y == grid_y; });

    active_zone->clear_cell(grid_x, grid_y);
    if (!had_something) {
        active_zone->set_ground(grid_x, grid_y, default_ground);
    }
}

void MapCanvas::applyToolAt(int x_pixels, int y_pixels) {
    if (!active_zone) return;
    const int  grid_x = x_pixels / tile_size;
    const int  grid_y = y_pixels / tile_size;

    if (!active_zone->in_bounds(grid_x, grid_y)) return;

    if (activeLayer == EditLayer::Ground) {
        active_zone->set_ground(grid_x, grid_y, current_selected_tile);
    } else if (activeLayer == EditLayer::Objects){
        active_zone->set_object(grid_x, grid_y, current_selected_tile);
    } else if (activeLayer == EditLayer::Entity) {
        EntityPlacement placed = current_entity;
        placed.x = grid_x;
        placed.y = grid_y;

        std::optional<EntityPlacement> backup;
        if (placed.type == "cabin") {
            for (const auto& e : active_zone->get_entities()) {
                if (e.id == placed.id) {
                    backup = e;
                    break;
                }
            }
            active_zone->remove_entities_by_id(placed.id);
        }

        try {
            active_zone->place_entity(placed);
            if (placed.type == "cabin") {
                const int sx = std::clamp(grid_x + placed.w / 2, 0, active_zone->get_cols() - 1);
                const int sy = std::clamp(grid_y + placed.h , 0, active_zone->get_rows() - 1);
                active_zone->set_spawn(sx, sy);
            }
        } catch (const std::exception&) {
            if (backup.has_value()) {
                active_zone->place_entity(*backup);
            }
        }
    } else if (activeLayer == EditLayer::Eraser) {
        eraseAt(grid_x, grid_y);
    }
    update();
}

void MapCanvas::mousePressEvent(QMouseEvent* event) {
    if (!active_zone) return;
    if (event->button() == Qt::LeftButton) {
        applyToolAt(event->pos().x(), event->pos().y());
    } else if (event->button() == Qt::RightButton) {
        eraseAt(event->pos().x() / tile_size, event->pos().y() / tile_size);
        update();
    }
}

void MapCanvas::mouseMoveEvent(QMouseEvent* event) {
    hover_x = event->pos().x() / tile_size;
    hover_y = event->pos().y() / tile_size;

    if (event->buttons() & Qt::LeftButton && activeLayer != EditLayer::Entity) {
        applyToolAt(event->pos().x(), event->pos().y());
    } else {
        update();
    }
}

void MapCanvas::leaveEvent(QEvent* /*event*/) {
    hover_x = -1;
    hover_y = -1;
    update();
}

bool MapCanvas::hasCabin() const {
    if (!active_zone) return false;
    const auto& ents = active_zone->get_entities();
    return std::any_of(ents.begin(), ents.end(),
                       [](const EntityPlacement& e) { return e.type == "cabin"; });
}

