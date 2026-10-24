<<<<<<< HEAD
cmake_minimum_required(VERSION 3.24)

if (POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_EXTENSIONS 20)
set(CMAKE_CXX_EXTENSIONS ON)

project(stardew_valley VERSION 1.0 LANGUAGES CXX)

option(TALLER_TESTS "Enable / disable tests." ON)
option(TALLER_CLIENT "Enable / disable client program." ON)
option(TALLER_SERVER "Enable / disable server program." ON)
option(TALLER_EDITOR "Enable / disable editor program." ON)
option(TALLER_MAKE_WARNINGS_AS_ERRORS "Enable / disable warnings as errors." ON)

add_library(taller_common STATIC)
add_subdirectory(common_src)

include(cmake/CompilerWarnings.cmake)
set_project_warnings(taller_common ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
target_include_directories(taller_common PUBLIC common_src)

if(TALLER_CLIENT)
    include(FetchContent)
    FetchContent_Declare(SDL2 GIT_REPOSITORY https://github.com/libsdl-org/SDL.git GIT_TAG release-2.30.8 GIT_SHALLOW TRUE)
    FetchContent_Declare(SDL2_image GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git GIT_TAG release-2.8.2 GIT_SHALLOW TRUE)
    FetchContent_Declare(SDL2_mixer GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git GIT_TAG release-2.8.0 GIT_SHALLOW TRUE)
    FetchContent_Declare(SDL2_ttf GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git GIT_TAG release-2.22.0 GIT_SHALLOW TRUE)
    FetchContent_Declare(libSDL2pp URL https://github.com/libSDL2pp/libSDL2pp/archive/cc198c9a5657048bee67ece82de620b2d5661084.zip)
    FetchContent_MakeAvailable(SDL2 SDL2_image SDL2_mixer SDL2_ttf libSDL2pp)
endif()

if(TALLER_CLIENT)
    add_executable(taller_client)
    add_dependencies(taller_client taller_common SDL2pp::SDL2pp)
    add_subdirectory(client_src)
    set_project_warnings(taller_client ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
    target_include_directories(taller_client PRIVATE ${libSDL2pp_SOURCE_DIR})
    target_link_libraries(taller_client taller_common SDL2pp::SDL2pp)
endif()

if(TALLER_SERVER)
    add_executable(taller_server)
    add_dependencies(taller_server taller_common)
    add_subdirectory(server_src)
    set_project_warnings(taller_server ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
    target_link_libraries(taller_server taller_common)
endif()

if(TALLER_EDITOR)
    add_subdirectory(editor)
    set_project_warnings(taller_editor ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
endif()

if(TALLER_TEST)
    include(FetchContent)
    FetchContent_Declare(googletest URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    add_executable(taller_test)
    add_dependencies(taller_test taller_common)
    target_include_directories(taller_test PUBLIC common_src)
    add_subdirectory(tests)
    set_project_warnings(taller_test ${TALLER_MAKE_WARNINGS_AS_ERRORS} TRUE)
    target_include_directories(taller_test PUBLIC ${gtest_SOURCE_DIR}/include ${gmock_SOURCE_DIR}/include)
    target_link_libraries(taller_test taller_common GTest::gtest_main)
endif()
=======
cmake_minimum_required(VERSION 3.25)
project(stardew LANGUAGES CXX)
add_library(common_src STATIC
        common_src/deserializer.cpp
        common_src/protocol.cpp)
target_include_directories(common_src PUBLIC common)
target_compile_features(common_src PUBLIC cxx_std_20)
target_compile_options(common_src PRIVATE -Wall -Wextra -pedantic)
>>>>>>> feature/client-deserializer
