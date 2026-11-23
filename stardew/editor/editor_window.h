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
#include <string>
#include <vector>

#include "../common_src/tile_catalog.h"
#include "../common_src/world_map.h"

#include "map_canvas.h"
#include "sprite_loader.h"

class EditorWindow: public QMainWindow {
    Q_OBJECT
public:
    explicit EditorWindow(TileCatalog catalog, QWidget* parent = nullptr);

private:
    TileCatalog catalog;
    WorldMap world;
    size_t current_zone = 0;

    MapCanvas* canvas = nullptr;
    QListWidget* zone_list = nullptr;
    QListWidget* palette_list = nullptr;
    QLineEdit* input_map_name = nullptr;
    QLineEdit* input_music = nullptr;
    QSpinBox* spin_darkness = nullptr;
    QLabel* label_level = nullptr;
    QSpinBox* spin_cols = nullptr;
    QSpinBox* spin_rows = nullptr;
    QComboBox* combo_tool = nullptr;

    void setupUi();
    void buildPixmaps();
    void registerAutotiles(SpriteLoader& loader, const TileDef& def);
    void rebuildZoneList();
    void activateZone(size_t index);
    void refreshPalette(ZoneKind kind);
    void selectTool(MapCanvas::Tool tool);
    void onPaletteItem(const QListWidgetItem* item);
    void showErrors(const QString& title, const QString& intro,
                    const std::vector<std::string>& errors);

    void newWorld();
    void addInteriorZone();
    void deleteCurrentZone();
    void exportToml();
    void importToml();
};

#endif  // STARDEW_VALLEY_EDITOR_WINDOW_H
