find_package(Threads REQUIRED)


target_sources(taller_common
    PRIVATE
        liberror.cpp
        resolver.cpp
        resolvererror.cpp
        socket.cpp
        protocol.cpp
        dto_codec.cpp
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
        # TODO: Aca agregamos cada .h nuevo

)

set_source_files_properties(
        liberror.cpp resolver.cpp resolvererror.cpp socket.cpp protocol.cpp
        TARGET_DIRECTORY taller_common
        PROPERTIES COMPILE_OPTIONS "-Wno-suggest-override")

target_link_libraries(taller_common PUBLIC Threads::Threads)
