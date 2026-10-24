target_sources(taller_client PRIVATE
    main.cpp
    protocol_sdl.cpp
    ../sdl_src/sdl_wrappers/game.cpp
    ../sdl_src/sdl_wrappers/game_state.cpp
    ../sdl_src/sdl_wrappers/world_state_receiver.cpp
    ../sdl_src/sdl_wrappers/texture_manager.cpp
)
