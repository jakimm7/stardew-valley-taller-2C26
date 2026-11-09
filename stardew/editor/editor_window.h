//
// Created by lorenzopuchetta on 27/10/26.
//

#ifndef STARDEW_VALLEY_EDITOR_WINDOW_H
#define STARDEW_VALLEY_EDITOR_WINDOW_H
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QSpinBox>
#include <QString>
#include "map_canvas.h"
#include "../common_src/world_map_io.h"


class EditorWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit EditorWindow(QWidget *parent = nullptr);
private:
    TileCatalog catalog;
    WorldMap world;
    size_t current_zone = 0;

    MapCanvas* canvas;
    QListWidget* zone_list;
    QListWidget* palette_list;
    QLineEdit* input_map_name;
    QLineEdit* input_music;
    QSpinBox* spin_darkness;
    QLabel* label_level;
    QSpinBox* spin_cols;
    QSpinBox* spin_rows;
    QComboBox* combo_layer;


    void setupUi();
    void buildPixmaps();
    void rebuildZoneList();
    void activateZone(size_t index);
    void refreshPalette(ZoneKind kind);

    size_t countUnknownTiles() const;
    void newWorld();
    void addInteriorZone();
    void deleteCurrentZone();
    void exportToml();
    void importToml();
};


#endif //STARDEW_VALLEY_EDITOR_WINDOW_H
