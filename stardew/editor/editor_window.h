//
// Created by lorenzopuchetta on 27/10/26.
//

#ifndef STARDEW_VALLEY_EDITOR_WINDOW_H
#define STARDEW_VALLEY_EDITOR_WINDOW_H
#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QSpinBox>
#include <QString>

#include "map_canvas.h"


class EditorWindow: public QMainWindow {
    Q_OBJECT
public:
    explicit EditorWindow(QWidget* parent = nullptr);

private:
    MapCanvas* canvas;
    QListWidget* palette_list;
    QLineEdit* input_map_name;
    QSpinBox* spin_cols;
    QSpinBox* spin_rows;
    QComboBox* combo_slice_size;
    QComboBox* combo_layer;
    QString current_tileset_name;

    void setupUi();
    void loadDefaultPlaceholders();
    void loadTilesetSheet();
    void loadSpritesFolder();
    void exportToml();
};


#endif  // STARDEW_VALLEY_EDITOR_WINDOW_H
