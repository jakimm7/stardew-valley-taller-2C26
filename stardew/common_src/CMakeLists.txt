find_package(Threads REQUIRED)


target_sources(taller_common
    PRIVATE
        liberror.cpp
        resolver.cpp
        resolvererror.cpp
        socket.cpp
        protocol.cpp
        dto_codec.cpp
        world_map_io.cpp
        map_types.cpp
        zone.cpp
        world_map.cpp
        toml_read.cpp
        tile_catalog.cpp
        # TODO: Aca agregamos los .cpp que vayamos haciendo
    PUBLIC
        liberror.h
        resolver.h
        resolvererror.h
        socket.h
        queue.h
        thread.h
        dtos.h
        protocol.h
        protocol_constants.h
        map_constants.h
        connection_closed.h
        player_operation.h
        dto_codec.h
        responses_msg.h
        world_map.h
        tile_catalog.h
        world_map_io.h
        map_types.h
        zone.h
        toml_read.h
        # TODO: Aca agregamos cada .h nuevo

)

set_source_files_properties(
        liberror.cpp resolver.cpp resolvererror.cpp socket.cpp protocol.cpp
        TARGET_DIRECTORY taller_common
        PROPERTIES COMPILE_OPTIONS "-Wno-suggest-override")

target_link_libraries(taller_common PUBLIC Threads::Threads tomlplusplus::tomlplusplus)
