# Los .cpp de common_src NO van aca: ya estan en taller_common, que se linkea desde el CMakeLists raiz.
target_sources(taller_tests
        PRIVATE
        # Tests
        test_connection.cpp
        session_admin_test.cpp
        crop_test.cpp
        gift_test.cpp
        mineral_test.cpp
        combat_conditions_test.cpp
        knockback_test.cpp
        game_saver_test.cpp
        cheat_test.cpp
        messages_test.cpp
        house_test.cpp
        map_backdrop_test.cpp
        trap_test.cpp
        chest_test.cpp
        # vampire_test.cpp
        ../server_src/game/model/enemy.cpp
        ../server_src/game/model/item.cpp
        ../server_src/game/model/crop.cpp
        ../server_src/game/model/farm_land.cpp
        ../server_src/game/model/inventory.cpp
        ../server_src/game/model/furniture/bed.cpp
        ../server_src/game/model/furniture/decoration.cpp
        ../server_src/game/model/house.cpp
        ../server_src/game/model/decorations.cpp
        ../server_src/game/player.cpp
        ../server_src/game/gift_exchange.cpp
        ../server_src/game/model/mineral.cpp
        ../server_src/game/rock_spawner.cpp
        ../server_src/game/trap_spawner.cpp
        ../server_src/game/level_spawner.cpp
        ../server_src/game/model/enemies/orc.cpp
        ../server_src/game/model/enemies/skeleton.cpp
        ../server_src/game/model/minerals/coal.cpp
        ../server_src/game/model/minerals/lapislazuli.cpp
        ../server_src/game/model/minerals/silver.cpp
        ../server_src/game/model/minerals/gold.cpp
        ../server_src/game/model/enemies/vampire.cpp
        ../server_src/game/model/enemies/vampire_female.cpp
        ../server_src/game/model/enemies/vampire_male.cpp
        ../server_src/game/model/enemies/skull.cpp
        ../server_src/game/model/flame.cpp
        ../server_src/game/model/trap.cpp
        ../server_src/game/model/traps/spike_trap.cpp
        ../server_src/game/model/traps/flamethrower_trap.cpp
        ../server_src/game/model/bundles/combat_conditions.cpp
        ../server_src/game/game_saver.cpp
        # Protocolo del servidor
        ../server_src/network/server_deserializer.cpp
        ../server_src/network/server_protocol.cpp
        ../server_src/network/server_serializer.cpp
        # Protocolo del cliente
        ../client_src/network/client_deserializer.cpp
        ../client_src/network/client_protocol.cpp
        ../client_src/network/client_serializer.cpp
        ../client_src/chat/chat_parser.cpp
        PUBLIC
        test_connection.h
        ../server_src/network/server_deserializer.h
        ../server_src/network/server_protocol.h
        ../server_src/network/server_serializer.h
        ../client_src/network/client_deserializer.h
        ../client_src/network/client_protocol.h
        ../client_src/network/client_serializer.h
        )

if(TALLER_CLIENT)
        target_compile_definitions(taller_tests PRIVATE SDL_TEST_PROJECT_DIR="${PROJECT_SOURCE_DIR}")
    target_sources(taller_tests PRIVATE
            gift_sdl_test.cpp
            ../client_src/chat/chat_parser.cpp
            ../sdl_src/sdl_wrappers/game_state.cpp
            ../sdl_src/handlers/input_handler.cpp
            ../sdl_src/handlers/output_handler.cpp
            ../sdl_src/sdl_wrappers/texture_manager.cpp
            ../sdl_src/renders/dialogue_renderer.cpp
            ../sdl_src/renders/camera_renderer.cpp
            ../sdl_src/renders/player_sprite.cpp
            ../sdl_src/renders/ui_renderer.cpp
            ../sdl_src/renders/bundle_drawer.cpp
            ../sdl_src/renders/bundles_renderer.cpp
            ../sdl_src/renders/endgame_renderer.cpp
            ../sdl_src/audio/sound_manager.cpp
            ../sdl_src/audio/sound_player.cpp
            ../sdl_src/sdl_wrappers/video_settings.cpp)
    target_link_libraries(taller_tests SDL2pp::SDL2pp SDL2_image::SDL2_image
            SDL2_mixer::SDL2_mixer)
endif()
