cmake_minimum_required(VERSION 3.25)
project(stardew LANGUAGES CXX)
add_library(common_src STATIC
        common_src/deserializer.cpp
        common_src/protocol.cpp)
target_include_directories(common_src PUBLIC common)
target_compile_features(common_src PUBLIC cxx_std_20)
target_compile_options(common_src PRIVATE -Wall -Wextra -pedantic)