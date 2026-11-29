//
// Created by lorenzopuchetta on 27/10/26.
//

#ifndef STARDEW_VALLEY_MAP_CANVAS_H
#define STARDEW_VALLEY_MAP_CANVAS_H
#include <QMap>
#include <QPixmap>
#include <QWidget>
#include <array>
#include <unordered_map>
#include <vector>

#include "../common_src/fence_pieces.h"
#include "../common_src/tile_catalog.h"
#include "../common_src/zone.h"

class QPainter;

class MapCanvas: public QWidget {
    Q_OBJECT

public:
    enum class Tool { Ground, Objects, Entity, Spawn, Eraser };

    static constexpr int TILE_PX = 32;
    static constexpr int SOURCE_TILE_PX = 16;

    explicit MapCanvas(QWidget* parent = nullptr);

    void setZone(Zone* zone);

    void setDefaultGround(uint16_t tile_id) { default_ground = tile_id; }
    void setCurrentTile(uint16_t tile_id, TileLayer layer);
    void setCurrentEntity(const EntityDef& def);
    void setTool(Tool tool);

    void registerTilePixmap(uint16_t tile_id, const QPixmap& pixmap);
    void registerFencePieces(const std::array<QPixmap, FENCE_PIECE_COUNT>& pieces);
    void registerEntityPixmap(const QString& type, const QPixmap& pixmap);
    void registerAutotile(uint16_t tile_id, uint16_t over, const std::array<QPixmap, 9>& block,
                          const std::array<QPixmap, 4>& inner);
    QPixmap getTilePixmap(uint16_t tile_id) const { return tile_pixmaps.value(tile_id); }
    QPixmap getEntityPixmap(const QString& type) const { return entity_pixmaps.value(type); }

    void resizeMap(int new_cols, int new_rows);

    void setCatalog(const TileCatalog* new_catalog) { catalog = new_catalog; }
    void setShowCollision(bool show) {
        show_collision = show;
        update();
    }


    bool show_spawn = true;

    void setShowSpawn(bool show) {
        show_spawn = show;
        update();
    }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    Zone* active_zone = nullptr;
    uint16_t default_ground = EMPTY_TILE;
    uint16_t current_selected_tile = EMPTY_TILE;
    TileLayer current_tile_layer = TileLayer::Ground;
    EntityDef current_entity;
    Tool active_tool = Tool::Ground;
    const TileCatalog* catalog = nullptr;
    bool show_collision = false;

    int hover_x = -1;
    int hover_y = -1;

    int top_margin = 0;

    QMap<uint16_t, QPixmap> tile_pixmaps;
    std::array<QPixmap, FENCE_PIECE_COUNT> fence_pieces;  // vacio si no se registraron
    QMap<QString, QPixmap> entity_pixmaps;
    QMap<QString, QPixmap> backdrop_pixmaps;  // fondos de zona, se cargan al primer uso

    struct AutotilePieces {
        uint16_t over;
        std::array<QPixmap, 9> block;
        std::array<QPixmap, 4> inner;
    };
    std::unordered_map<uint16_t, std::vector<AutotilePieces>> autotiles;

    bool cellAt(const QPoint& pos, int& grid_x, int& grid_y) const;
    void drawBackdrop(QPainter& painter, int cols, int rows);
    void applyToolAt(int x_pixels, int y_pixels);
    void eraseAt(int grid_x, int grid_y);
    // Borra con el click derecho, una sola vez por celda en cada arrastre: si no, al pasar varias
    // veces sobre la misma celda se borraria el objeto y despues tambien el suelo.
    void eraseDragAt(const QPoint& pos);
    int last_erased_x = -1;
    int last_erased_y = -1;
    std::string generateNextEntityId(const std::string& type_prefix) const;
    QRect spriteRect(const EntityPlacement& e) const;
    void drawGround(QPainter& painter, int x, int y, const QRect& rect) const;
    void updateCanvasSize();
};


#endif  // STARDEW_VALLEY_MAP_CANVAS_H
