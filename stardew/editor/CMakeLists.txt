add_executable(taller_editor)

# Prendemos AUTOMOC para que Qt procese los Q_OBJECT
set_target_properties(taller_editor PROPERTIES
        OUTPUT_NAME taller_editor
        AUTOMOC ON
)

target_sources(taller_editor PRIVATE
        main.cpp
        editor_window.cpp
        map_canvas.cpp

        PUBLIC
        editor_window.h
        map_canvas.h
)

target_link_libraries(taller_editor
        PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets
        tomlplusplus::tomlplusplus
)
