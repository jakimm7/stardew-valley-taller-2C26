target_sources(taller_client PRIVATE
        client_deserializer.cpp
        client_protocol.cpp
        client_receiver.cpp
        client_sender.cpp
        client_serializer.cpp
        lobby/lobby_backend.cpp
        lobby/lobby_window.cpp
        main.cpp
        ../sdl_src/sdl_wrappers/game.cpp
        ../sdl_src/sdl_wrappers/game_state.cpp
        ../sdl_src/sdl_wrappers/texture_manager.cpp

        PUBLIC
        client_deserializer.h
        client_protocol.h
        client_receiver.h
        client_sender.h
        client_serializer.h
        lobby/lobby_window.h
        lobby/lobby_backend.h)
