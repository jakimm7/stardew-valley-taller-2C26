cmake_minimum_required(VERSION 3.25)
project(stardew LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
        tomlplusplus
        GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
        GIT_TAG v3.4.0
)
FetchContent_MakeAvailable(tomlplusplus)

find_package(Threads REQUIRED)

# ---- common ----
add_library(common_src STATIC
        common_src/deserializer.cpp
        common_src/liberror.cpp
        common_src/protocol.cpp
        common_src/resolver.cpp
        common_src/resolvererror.cpp
        common_src/socket.cpp)
target_include_directories(common_src PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(common_src PUBLIC _POSIX_C_SOURCE=200809L)
target_compile_options(common_src PRIVATE -Wall -Wextra -pedantic)
target_link_libraries(common_src PUBLIC Threads::Threads)

# ---- server ----
# server_src/game/model queda afuera hasta que las entidades tengan contenido.
add_executable(server
        server_src/main.cpp
        server_src/server.cpp
        server_src/game/clients_manager.cpp
        server_src/game/game.cpp
        server_src/game/game_loop.cpp
        server_src/game/game_world.cpp
        server_src/game/games_manager.cpp
        server_src/game/player.cpp
        server_src/network/acceptor.cpp
        server_src/network/client_handler.cpp
        server_src/network/server_receiver.cpp
        server_src/network/server_sender.cpp
        server_src/network/server_serializer.cpp)
target_compile_options(server PRIVATE -Wall -Wextra -pedantic)
target_link_libraries(server PRIVATE common_src tomlplusplus::tomlplusplus)
