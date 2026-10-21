find_package(Threads REQUIRED)


target_sources(taller_common
    PRIVATE
        liberror.cpp
        resolver.cpp
        resolvererror.cpp
        Socket.cpp
        # TODO: Aca agregamos los .cpp que vayamos haciendo
    PUBLIC
        liberror.h
        resolver.h
        resolvererror.h
        Socket.h
        queue.h
        thread.h
        # TODO: Aca agregamos cada .h nuevo

)
target_link_libraries(taller_common PUBLIC Threads::Threads)
