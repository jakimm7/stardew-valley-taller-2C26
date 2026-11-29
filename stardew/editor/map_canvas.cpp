//
// Created by lorenzopuchetta on 27/10/26.
//

#include "map_canvas.h"

#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <optional>
#include <vector>

#include "../common_src/collision_calculator.h"

MapCanvas::MapCanvas(QWidget* parent): QWidget(parent) { setMouseTracking(true); }

void MapCanvas::setZone(Zone* zone) {
    active_zone = zone;
    updateCanvasSize();
    update();
}

void MapCanvas::setCurrentTile(uint16_t tile_id, TileLayer layer) {
    current_selected_tile = tile_id;
    current_tile_layer = layer;
}

void MapCanvas::setCurrentEntity(const EntityDef& def) { current_entity = def; }

void MapCanvas::setTool(Tool tool) { active_tool = tool; }

void MapCanvas::registerFencePieces(const std::array<QPixmap, FENCE_PIECE_COUNT>& pieces) {
    fence_pieces = pieces;
}

void MapCanvas::registerTilePixmap(uint16_t tile_id, const QPixmap& pixmap) {
    tile_pixmaps[tile_id] = pixmap;
    update();
}

void MapCanvas::registerAutotile(uint16_t tile_id, uint16_t over,
                                 const std::array<QPixmap, 9>& block,
                                 const std::array<QPixmap, 4>& inner) {
    autotiles[tile_id].push_back(AutotilePieces{over, block, inner});
    update();
}

void MapCanvas::drawGround(QPainter& painter, int x, int y, const QRect& rect) const {
    const uint16_t id = active_zone->ground_at(x, y);
    auto base = tile_pixmaps.constFind(id);
    const QPixmap* flat = base != tile_pixmaps.constEnd() ? &base.value() : nullptr;

    auto defs = autotiles.find(id);
    if (defs == autotiles.end()) {
        if (flat)
            painter.drawPixmap(rect, *flat);
        else
            painter.fillRect(rect, QColor(45, 55, 65));
        return;
    }

    auto neighbor = [&](int dx, int dy) -> uint16_t {
        const int nx = x + dx;
        const int ny = y + dy;
        return active_zone->in_bounds(nx, ny) ? active_zone->ground_at(nx, ny) : id;
    };
    auto pieces_against = [&](uint16_t other) -> const AutotilePieces* {
        for (const AutotilePieces& pieces: defs->second) {
            if (pieces.over == other)
                return &pieces;
        }
        return nullptr;
    };

    const int half_w = rect.width() / 2;
    const int half_h = rect.height() / 2;
    for (int qy: {-1, 1}) {      // -1: mitad de arriba, 1: mitad de abajo
        for (int qx: {-1, 1}) {  // -1: mitad izquierda, 1: mitad derecha
            const uint16_t vertical = neighbor(0, qy);
            const uint16_t horizontal = neighbor(qx, 0);
            const uint16_t diagonal = neighbor(qx, qy);

            // El borde de este cuarto: contra el primer piso vecino que tenga uno definido
            const AutotilePieces* pieces = nullptr;
            for (uint16_t other: {vertical, horizontal, diagonal}) {
                if (other != id && (pieces = pieces_against(other)))
                    break;
            }

            const QPixmap* source = flat;
            if (pieces) {
                const bool v = vertical == pieces->over;
                const bool h = horizontal == pieces->over;
                const int row = v ? (qy < 0 ? 0 : 2) : 1;
                const int col = h ? (qx < 0 ? 0 : 2) : 1;
                if (row != 1 || col != 1)
                    source = &pieces->block[row * 3 + col];
                else if (diagonal == pieces->over)
                    source = &pieces->inner[(qy < 0 ? 0 : 2) + (qx < 0 ? 0 : 1)];
                else
                    source = &pieces->block[4];
            }

            const QRect target(rect.x() + (qx < 0 ? 0 : half_w), rect.y() + (qy < 0 ? 0 : half_h),
                               half_w, half_h);
            if (!source) {
                painter.fillRect(target, QColor(45, 55, 65));
                continue;
            }
            const int src_w = source->width() / 2;
            const int src_h = source->height() / 2;
            const QRect from(qx < 0 ? 0 : src_w, qy < 0 ? 0 : src_h, src_w, src_h);
            painter.drawPixmap(target, *source, from);
        }
    }
}

void MapCanvas::drawBackdrop(QPainter& painter, int cols, int rows) {
    if (active_zone->get_backdrop().empty())
        return;
    const QString path = QString::fromStdString(active_zone->get_backdrop());
    if (!backdrop_pixmaps.contains(path))
        backdrop_pixmaps[path] = QPixmap(QStringLiteral(ASSETS_DIR) + "/" + path);
    const QPixmap& backdrop = backdrop_pixmaps[path];
    if (!backdrop.isNull())
        painter.drawPixmap(QRect(0, 0, cols * TILE_PX, rows * TILE_PX), backdrop);
}

void MapCanvas::registerEntityPixmap(const QString& type, const QPixmap& pixmap) {
    entity_pixmaps[type] = pixmap;
    updateCanvasSize();
    update();
}
void MapCanvas::resizeMap(int new_cols, int new_rows) {
    if (!active_zone || new_cols <= 0 || new_rows <= 0)
        return;
    active_zone->resize(new_cols, new_rows, default_ground);
    updateCanvasSize();
    update();
}

QRect MapCanvas::spriteRect(const EntityPlacement& e) const {
    QRect foot_rect(e.x * TILE_PX, e.y * TILE_PX, e.w * TILE_PX, e.h * TILE_PX);
    const QString qtype = QString::fromStdString(e.type);
    if (!entity_pixmaps.contains(qtype) || entity_pixmaps[qtype].isNull())
        return foot_rect;
    const QPixmap& pix = entity_pixmaps[qtype];
    const int sprite_w = std::max(foot_rect.width(), (pix.width() * TILE_PX) / SOURCE_TILE_PX);
    const int sprite_h = std::max(foot_rect.height(), (pix.height() * TILE_PX) / SOURCE_TILE_PX);
    const int sx = foot_rect.x() + (foot_rect.width() - sprite_w) / 2;
    const int sy = foot_rect.y() + foot_rect.height() - sprite_h;
    return QRect(sx, sy, sprite_w, sprite_h);
}

void MapCanvas::updateCanvasSize() {
    if (!active_zone)
        return;
    int highest = 0;
    for (const auto& e: active_zone->get_entities())
        highest = std::min(highest, spriteRect(e).top());
    top_margin = -highest;
    setFixedSize(active_zone->get_cols() * TILE_PX, active_zone->get_rows() * TILE_PX + top_margin);
}

void MapCanvas::paintEvent(QPaintEvent* /*event*/) {
    if (!active_zone)
        return;
    QPainter painter(this);
    painter.fillRect(rect(), QColor(30, 34, 40));
    painter.translate(0, top_margin);  // desde aca se dibuja en coordenadas del mapa

    int cols = active_zone->get_cols();
    int rows = active_zone->get_rows();

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++)
            drawGround(painter, x, y, QRect(x * TILE_PX, y * TILE_PX, TILE_PX, TILE_PX));
    }
    drawBackdrop(painter, cols, rows);

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            QRect rect(x * TILE_PX, y * TILE_PX, TILE_PX, TILE_PX);

            const uint16_t obj_id = active_zone->object_at(x, y);
            const bool fence = obj_id == FENCE_TILE_ID && !fence_pieces[0].isNull();
            if (fence) {
                painter.drawPixmap(
                        rect, fence_pieces[static_cast<size_t>(fence_piece(*active_zone, x, y))]);
            } else if (obj_id != EMPTY_TILE && tile_pixmaps.contains(obj_id)) {
                painter.drawPixmap(rect, tile_pixmaps[obj_id]);
            }
            painter.setPen(QPen(QColor(0, 0, 0, 22), 1, Qt::SolidLine));
            painter.drawRect(rect);
        }
    }

    std::vector<const EntityPlacement*> ordered;
    ordered.reserve(active_zone->get_entities().size());
    for (const auto& e: active_zone->get_entities()) {
        ordered.push_back(&e);
    }
    std::stable_sort(ordered.begin(), ordered.end(),
                     [](const EntityPlacement* a, const EntityPlacement* b) {
                         return a->y + a->h < b->y + b->h;
                     });

    for (const EntityPlacement* ep: ordered) {
        const EntityPlacement& e = *ep;
        QRect foot_rect(e.x * TILE_PX, e.y * TILE_PX, e.w * TILE_PX, e.h * TILE_PX);
        QString qtype = QString::fromStdString(e.type);

        if (entity_pixmaps.contains(qtype) && !entity_pixmaps[qtype].isNull()) {
            painter.drawPixmap(spriteRect(e), entity_pixmaps[qtype]);
        } else {
            painter.fillRect(foot_rect, QColor(217, 87, 99, 180));
            painter.setPen(Qt::white);
            painter.drawText(foot_rect, Qt::AlignCenter, qtype);
        }
        painter.setPen(QPen(QColor(255, 215, 0, 180), 2));
        painter.drawRect(foot_rect);
    }

    if (show_collision && catalog) {
        const auto collision = CollisionCalculator(*catalog).compute(*active_zone);
        for (int y = 0; y < rows; ++y) {
            for (int x = 0; x < cols; ++x) {
                if (collision[static_cast<size_t>(y) * cols + x]) {
                    painter.fillRect(QRect(x * TILE_PX, y * TILE_PX, TILE_PX, TILE_PX),
                                     QColor(220, 40, 40, 90));
                }
            }
        }
    }

    for (const auto& w: active_zone->get_warps()) {
        QRect w_rect(w.x * TILE_PX, w.y * TILE_PX, TILE_PX, TILE_PX);
        painter.fillRect(w_rect, QColor(138, 43, 226, 160));
        painter.setPen(Qt::white);
        painter.drawText(w_rect, Qt::AlignCenter, "W");
    }

    if (show_spawn) {
        const QRect s_rect(active_zone->get_spawn_x() * TILE_PX, active_zone->get_spawn_y() * TILE_PX,
                       TILE_PX, TILE_PX);
        painter.setBrush(QColor(255, 215, 0, 200));
        painter.setPen(QPen(Qt::black, 1));
        painter.drawEllipse(s_rect.adjusted(4, 4, -4, -4));
        painter.setBrush(Qt::NoBrush);
        painter.drawText(s_rect, Qt::AlignCenter, "S");
    }
    if (active_zone->in_bounds(hover_x, hover_y)) {
        const int hw = (active_tool == Tool::Entity) ? current_entity.foot_w : 1;
        const int hh = (active_tool == Tool::Entity) ? current_entity.foot_h : 1;
        QRect hover_rect(hover_x * TILE_PX, hover_y * TILE_PX, hw * TILE_PX, hh * TILE_PX);
        painter.fillRect(hover_rect, QColor(255, 255, 255, 55));
        painter.setPen(QPen(Qt::white, 2));
        painter.drawRect(hover_rect);
    }
}

void MapCanvas::eraseAt(int grid_x, int grid_y) {
    if (!active_zone || !active_zone->in_bounds(grid_x, grid_y))
        return;
    const auto& ents = active_zone->get_entities();
    const bool had_something = active_zone->object_at(grid_x, grid_y) != EMPTY_TILE ||
                               std::any_of(ents.begin(), ents.end(), [&](const EntityPlacement& e) {
                                   return e.covers(grid_x, grid_y);
                               });

    active_zone->clear_cell(grid_x, grid_y);
    if (!had_something && default_ground != EMPTY_TILE) {
        active_zone->set_ground(grid_x, grid_y, default_ground);
    }
}

bool MapCanvas::cellAt(const QPoint& pos, int& grid_x, int& grid_y) const {
    const int map_y = pos.y() - top_margin;
    if (pos.x() < 0 || map_y < 0)
        return false;
    grid_x = pos.x() / TILE_PX;
    grid_y = map_y / TILE_PX;
    return active_zone && active_zone->in_bounds(grid_x, grid_y);
}

std::string MapCanvas::generateNextEntityId(const std::string& type_prefix) const {
    if (!active_zone)
        return type_prefix + "_1";
    const auto& ents = active_zone->get_entities();
    for (int i = 1;; i++) {
        std::string candidate = type_prefix + "_" + std::to_string(i);
        bool exists = std::any_of(ents.begin(), ents.end(), [&candidate](const EntityPlacement& e) {
            return e.id == candidate;
        });
        if (!exists)
            return candidate;
    }
}

void MapCanvas::applyToolAt(int x_pixels, int y_pixels) {
    int grid_x = 0;
    int grid_y = 0;
    if (!cellAt(QPoint(x_pixels, y_pixels), grid_x, grid_y))
        return;

    if (active_tool == Tool::Ground) {
        if (current_selected_tile != EMPTY_TILE && current_tile_layer == TileLayer::Ground) {
            active_zone->set_ground(grid_x, grid_y, current_selected_tile);
        }
    } else if (active_tool == Tool::Objects) {
        if (current_selected_tile != EMPTY_TILE && current_tile_layer == TileLayer::Objects) {
            active_zone->set_object(grid_x, grid_y, current_selected_tile);
        }
    } else if (active_tool == Tool::Entity) {
        if (current_entity.type.empty())
            return;

        EntityPlacement placed;
        placed.type = current_entity.type;
        placed.id = current_entity.unique ? current_entity.type :
                                            generateNextEntityId(current_entity.type);
        placed.x = grid_x;
        placed.y = grid_y;
        placed.w = current_entity.foot_w;
        placed.h = current_entity.foot_h;

        std::optional<EntityPlacement> backup;
        if (current_entity.unique) {
            for (const auto& e: active_zone->get_entities()) {
                if (e.id == placed.id) {
                    backup = e;
                    break;
                }
            }
            active_zone->remove_entities_by_id(placed.id);
        }

        try {
            active_zone->place_entity(placed);
            if (placed.type == CABIN) {  // la granja arranca delante de la puerta
                const int sx = std::clamp(grid_x + current_entity.door_column(), 0,
                                          active_zone->get_cols() - 1);
                const int sy = std::clamp(grid_y + placed.h, 0, active_zone->get_rows() - 1);
                active_zone->set_spawn(sx, sy);
            }
        } catch (const std::exception&) {
            if (backup.has_value()) {
                active_zone->place_entity(*backup);
            }
        }
    } else if (active_tool == Tool::Spawn && show_spawn) {
        active_zone->set_spawn(grid_x, grid_y);
    } else if (active_tool == Tool::Eraser) {
        eraseAt(grid_x, grid_y);
    }
    updateCanvasSize();
    update();
}

void MapCanvas::mousePressEvent(QMouseEvent* event) {
    if (!active_zone)
        return;
    if (event->button() == Qt::LeftButton) {
        applyToolAt(event->pos().x(), event->pos().y());
    } else if (event->button() == Qt::RightButton) {
        last_erased_x = -1;
        last_erased_y = -1;
        eraseDragAt(event->pos());
    }
}

void MapCanvas::eraseDragAt(const QPoint& pos) {
    int gx = 0;
    int gy = 0;
    if (!cellAt(pos, gx, gy) || (gx == last_erased_x && gy == last_erased_y))
        return;
    last_erased_x = gx;
    last_erased_y = gy;
    eraseAt(gx, gy);
    updateCanvasSize();
    update();
}

void MapCanvas::mouseMoveEvent(QMouseEvent* event) {
    if (!cellAt(event->pos(), hover_x, hover_y)) {
        hover_x = -1;
        hover_y = -1;
        update();
        return;
    }

    if (event->buttons() & Qt::LeftButton && active_tool != Tool::Entity) {
        applyToolAt(event->pos().x(), event->pos().y());
    } else if (event->buttons() & Qt::RightButton) {
        eraseDragAt(event->pos());
    } else {
        update();
    }
}

void MapCanvas::leaveEvent(QEvent* /*event*/) {
    hover_x = -1;
    hover_y = -1;
    update();
}
