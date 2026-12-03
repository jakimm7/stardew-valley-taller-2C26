#include <QApplication>
#include <QMessageBox>
#include <exception>
#include <utility>

#include "../common_src/data_dir.h"

#include "editor_window.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    TileCatalog catalog;
    try {
        DataDir::enter();
        catalog = TileCatalog::load(TILES_TOML_PATH);
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "No se pudo cargar el catálogo", e.what());
        return 1;
    }

    EditorWindow window(std::move(catalog));
    window.show();
    return app.exec();
}
