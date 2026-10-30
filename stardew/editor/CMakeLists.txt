# 1. Buscamos Qt acá adentro también (por si alguna vez compilan con TALLER_CLIENT=OFF)
find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets REQUIRED)

# 2. Declaramos el ejecutable. El nombre DEBE ser "taller_editor"
# porque tu CMakeLists.txt raíz lo busca en la línea set_project_warnings(taller_editor ...)
add_executable(taller_editor)

# 3. Activamos las macros de Qt (Q_OBJECT) específicamente para este ejecutable
set_target_properties(taller_editor PROPERTIES
        AUTOMOC ON
        AUTOUIC ON
        AUTORCC ON
)

# 4. Agregamos los archivos usando el mismo formato que pasaste
target_sources(taller_editor
        PRIVATE
        main.cpp
        editor_window.cpp
        map_canvas.cpp
        editor_window.h
        map_canvas.h
)

# 5. Linkeamos contra la librería común del TP y contra la interfaz gráfica de Qt
target_link_libraries(taller_editor
        PRIVATE
        taller_common
        Qt${QT_VERSION_MAJOR}::Widgets
)
