find_package(Threads REQUIRED)

target_sources(taller_common
    PRIVATE
        liberror.cpp
        resolver.cpp
        resolvererror.cpp
        socket.cpp
        protocol.cpp
        dto_codec.cpp
        map_types.cpp
        toml_read.cpp
        tile_catalog.cpp
        zone.cpp
        world_map.cpp
        world_map_io.cpp
        map_validator.cpp
        collision_calculator.cpp
        fence_pieces.cpp
        data_dir.cpp
    PUBLIC

        liberror.h
        data_dir.h
        resolver.h
        resolvererror.h
        socket.h
        queue.h
        thread.h
        dtos.h
        dto_codec.h
        protocol.h
        protocol_constants.h
        connection_closed.h
        responses_msg.h
        map_constants.h
        map_types.h
        catalog_types.h
        skin_catalog.h
        toml_read.h
        tile_catalog.h
        zone.h
        world_map.h
        world_map_io.h
        map_validator.h
        collision_calculator.h
        fence_pieces.h
)

set_source_files_properties(
        liberror.cpp resolver.cpp resolvererror.cpp socket.cpp protocol.cpp
        TARGET_DIRECTORY taller_common
        PROPERTIES COMPILE_OPTIONS "-Wno-suggest-override")

target_link_libraries(taller_common PUBLIC Threads::Threads tomlplusplus::tomlplusplus)
