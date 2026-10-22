find_package(Threads REQUIRED)


target_sources(taller_common
    PRIVATE
        liberror.cpp
        resolver.cpp
        resolvererror.cpp
        socket.cpp
        protocol.cpp
        deserializer.cpp
        serealizer.cpp
        # TODO: Aca agregamos los .cpp que vayamos haciendo
    PUBLIC
        liberror.h
        resolver.h
        resolvererror.h
        socket.h
        queue.h
        thread.h
        serealizer.h
        protocol.h
        connection_closed.h
        deserializer.h
        dtos.h
        protocol_constants.h
        # TODO: Aca agregamos cada .h nuevo

)
target_link_libraries(taller_common PUBLIC Threads::Threads)
