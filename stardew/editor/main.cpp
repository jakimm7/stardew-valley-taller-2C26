#include <QApplication>
#include <QWidget>

#include "editor_window.h"


int main(int argc, char* argv[]) {

    QApplication app(argc, argv);

    EditorWindow window(nullptr);

    window.show();
    return app.exec();
}
