//
// Created by lorenzopuchetta on 27/10/26.
//

#ifndef STARDEW_VALLEY_MAP_CANVAS_H
#define STARDEW_VALLEY_MAP_CANVAS_H
#include <QWidget>

#include <array>
#include <unordered_map>
#include <vector>

#include "tile_catalog.h"
#include "../common_src/zone.h"

class QPainter;

class MapCanvas : public QWidget{
    Q_OBJECT

public:
    enum class EditLayer {
        Ground = 0,
        Objects = 1,
        Entity = 2,
        Warp = 3,
        Eraser = 4
    };

    explicit MapCanvas(int initial_tile_size, QWidget* parent = nullptr);

    void setZone(Zone* zone);
    Zone* get_zone() const { return active_zone; }

    void setDefaultGround(uint16_t tile_id) { default_ground = tile_id; }
    void setCurrentTile(uint16_t tile_id, TileLayer layer);
    void setCurrentEntity(const EntityDef& def);
    void setActiveLayer(EditLayer layer);

    void registerTilePixmap(uint16_t tile_id, const QPixmap& pixmap);
    void registerEntityPixmap(const QString& type, const QPixmap& pixmap);
    // Piezas del borde de `tile_id` contra el piso `over`: 9 del bloque 3x3 (por filas) y
    // 4 esquinas interiores (arriba-izq, arriba-der, abajo-izq, abajo-der).
    void registerAutotile(uint16_t tile_id, uint16_t over, const std::array<QPixmap, 9>& block,
                          const std::array<QPixmap, 4>& inner);
    QPixmap getTilePixmap(uint16_t tile_id) const { return tile_pixmaps.value(tile_id); }
    QPixmap getEntityPixmap(const QString& type) const { return entity_pixmaps.value(type); }

    void resizeMap(int new_cols, int new_rows);

    int getCols() const { return active_zone ? active_zone->get_cols() : 0; }
    int getRows() const { return active_zone ? active_zone->get_rows() : 0; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    Zone* active_zone = nullptr;
    int tile_size;
    uint16_t default_ground = EMPTY_TILE;
    uint16_t current_selected_tile = EMPTY_TILE;
    TileLayer current_tile_layer = TileLayer::Ground;
    EntityDef current_entity;
    EditLayer activeLayer = EditLayer::Ground;

    int hover_x = -1;
    int hover_y = -1;

    // Espacio libre arriba del mapa para que se vean enteros los sprites que sobresalen
    // de su huella (un edificio colocado en las primeras filas).
    int top_margin = 0;

    QMap<uint16_t, QPixmap> tile_pixmaps;
    QMap<QString, QPixmap> entity_pixmaps;

    struct AutotilePieces {
        uint16_t over;
        std::array<QPixmap, 9> block;
        std::array<QPixmap, 4> inner;
    };
    std::unordered_map<uint16_t, std::vector<AutotilePieces>> autotiles;

    bool cellAt(const QPoint& pos, int& grid_x, int& grid_y) const;
    void applyToolAt(int x_pixels, int y_pixels);
    void eraseAt(int grid_x, int grid_y);
    std::string generateNextEntityId(const std::string& type_prefix) const;
    QRect spriteRect(const EntityPlacement& e) const;
    void drawGround(QPainter& painter, int x, int y, const QRect& rect) const;
    void updateCanvasSize();
};


#endif //STARDEW_VALLEY_MAP_CANVAS_H
