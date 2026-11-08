//
// Created by lorenzopuchetta on 27/10/26.
//

#ifndef STARDEW_VALLEY_MAP_CANVAS_H
#define STARDEW_VALLEY_MAP_CANVAS_H
#include <QWidget>
#include "../common_src/zone.h"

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
    Zone* get_zone() const { return active_zone; };

    void setCurrentTile(uint16_t tile_id);
    void setCurrentEntity(const std::string& type, const std::string& id, int w, int h);
    void setActiveLayer(EditLayer layer);

    void registerTilePixmap(uint16_t tile_id, const QPixmap& pixmap);
    void registerEntityPixmap(const QString& type, const QPixmap& pixmap);

    void resizeMap(int new_cols, int new_rows, uint16_t fill);

    int getCols() const { return active_zone ? active_zone->get_cols() : 0; }
    int getRows() const { return active_zone ? active_zone->get_rows() : 0; }

    bool hasCabin() const;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    Zone* active_zone = nullptr;
    int tile_size;
    uint16_t current_selected_tile = EMPTY_TILE;
    // TODO (paso B): reemplazar por catalog.default_ground_for(active_zone->get_kind())
    uint16_t default_ground = 1;
    EntityPlacement current_entity{"cabin", "player_cabin", 0, 0, 5, 6};
    EditLayer activeLayer = EditLayer::Ground;

    int hover_x = -1;
    int hover_y = -1;

    QMap<uint16_t, QPixmap> tile_pixmaps;
    QMap<QString, QPixmap> entity_pixmaps;

    void applyToolAt(int x_pixels, int y_pixels);
    void eraseAt(int grid_x, int grid_y);
};


#endif //STARDEW_VALLEY_MAP_CANVAS_H
