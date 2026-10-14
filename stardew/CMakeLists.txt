cmake_minimum_required(VERSION 3.22)
project(stardew LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)

option(BUILD_CLIENT "Compilar el cliente (SDL)" ON)
option(BUILD_EDITOR "Compilar el editor" ON)
option(BUILD_TESTS "Compilar los tests" ON)

set(SANITIZE "" CACHE STRING "Sanitizer a usar")
if(SANITIZE)
    add_compile_options(-fsanitize=${SANITIZE} -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=${SANITIZE})
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

#add_subdirectory(common_src)
#add_subdirectory(server_src)
#if(BUILD_CLIENT)
#add_subdirectory(client)
#endif()
#if(BUILD_EDITOR)
#    add_subdirectory(editor)
#endif()
#if(BUILD_TESTS)
#    enable_testing()
#    add_subdirectory(tests)
#endif()
