add_executable(taller_editor)

set_target_properties(taller_editor PROPERTIES
        OUTPUT_NAME taller_editor
        AUTOMOC ON
)

target_sources(taller_editor PRIVATE
        main.cpp
        editor_window.cpp
        editor_window.h
        footprint_sync.cpp
        footprint_sync.h
        map_canvas.cpp
        map_canvas.h
        sprite_loader.cpp
        sprite_loader.h
        warp_generator.cpp
        warp_generator.h
        world_template.cpp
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
