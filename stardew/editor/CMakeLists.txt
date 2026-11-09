add_executable(taller_editor)

set_target_properties(taller_editor PROPERTIES
        OUTPUT_NAME taller_editor
        AUTOMOC ON
)

target_sources(taller_editor PRIVATE
        main.cpp
        editor_window.cpp
        map_canvas.cpp
        world_template.cpp

        PUBLIC
        editor_window.h
        map_canvas.h
        world_template.h
)

target_compile_definitions(taller_editor PRIVATE
        ASSETS_DIR="${PROJECT_SOURCE_DIR}/assets/img"
        MAPS_DIR="${PROJECT_SOURCE_DIR}/maps"
        TILES_TOML_PATH="${PROJECT_SOURCE_DIR}/assets/tiles.toml")

target_link_libraries(taller_editor
        PRIVATE
        taller_common
        Qt${QT_VERSION_MAJOR}::Widgets

)
