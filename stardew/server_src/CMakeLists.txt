target_sources(taller_server PRIVATE
        main.cpp
        server.cpp
        config/config_loader.cpp
        game/game_loop.cpp
        game/game_world.cpp
        game/farm.cpp
        game/mine.cpp
        game/ChatRouter.cpp
        game/gift_exchange.cpp
        game/game_clock.cpp
        game/game_saver.cpp
        game/zone_layout.cpp
        game/level_spawner.cpp
        game/player.cpp
        game/model/house.cpp
        game/model/inventory.cpp
        game/model/item.cpp
        game/model/npc.cpp
        game/model/npcs/clint.cpp
        game/model/npcs/marnie.cpp
        game/model/npcs/pierre.cpp
        game/model/npcs/robin.cpp
        game/model/furniture/bed.cpp
        game/model/enemy.cpp
        game/model/enemies/orc.cpp
        game/model/enemies/skeleton.cpp
        game/model/enemies/skull.cpp
        game/model/enemies/vampire.cpp
        game/model/enemies/vampire_female.cpp
        game/model/enemies/vampire_male.cpp
        game/model/farm_land.cpp
        game/model/storage_chest.cpp
        game/model/animal.cpp
        game/model/animal_farm.cpp
        game/model/animals/cow.cpp
        game/model/animals/chicken.cpp
        game/model/crop.cpp
        game_session/clients_manager.cpp
        game_session/game_session.cpp
        game_session/games_manager.cpp
        game_session/lobby_handler.cpp
        network/acceptor.cpp
        network/client_handler.cpp
        network/server_deserializer.cpp
        network/receiver_handler.cpp
        network/server_protocol.cpp
        network/server_receiver.cpp
        network/server_sender.cpp
        network/server_serializer.cpp)

set_source_files_properties(
        network/acceptor.cpp network/server_receiver.cpp network/server_sender.cpp
        TARGET_DIRECTORY taller_server
        PROPERTIES COMPILE_OPTIONS "-Wno-suggest-override")
