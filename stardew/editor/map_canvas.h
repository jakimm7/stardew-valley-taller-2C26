//
// Created by lorenzopuchetta on 27/10/26.
//

#ifndef STARDEW_VALLEY_MAP_CANVAS_H
#define STARDEW_VALLEY_MAP_CANVAS_H
#include <QWidget>
#include "../common_src/map_tiles.h"

class MapCanvas : public QWidget{
    Q_OBJECT

public:
    enum class EditLayer {
        Ground,
        Objects,
        Eraser
    };

    MapCanvas(int initial_cols , int intial_rows, int initial_tile_size, QWidget* parent = nullptr);

    void setCurrentTile(uint16_t tile_id);
    void setActiveLayer(EditLayer layer);
    void registerTilePixmap(uint16_t tile_id, const QPixmap& pixmap);
    void resizeMap(int new_cols, int new_rows);

    int getCols() const { return cols; }
    int getRows() const { return rows; }

    bool hasCabin() const;
    bool saveToml(const std::string& filepath, const std::string& map_name) const;
    bool loadFromToml(const std::string& filepath, std::string& out_map_name);

protected:

    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;


private:
    int cols;
    int rows;
    int tile_size;
    uint16_t current_selected_tile;
    EditLayer activeLayer;

    int hover_x;
    int hover_y;

    std::vector<uint16_t> layer_ground;
    std::vector<uint16_t> layer_objects;
    QMap<uint16_t, QPixmap> tile_pixmaps;

    void applyToolAt(int x_pixels, int y_pixels);
};


#endif //STARDEW_VALLEY_MAP_CANVAS_H
