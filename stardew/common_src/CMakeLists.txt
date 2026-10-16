file(GLOB_RECURSE COMMON_SOURCES CONFIGURE_DEPENDS *.cpp)

find_package(Threads REQUIRED)

target_sources(taller_common PRIVATE ${COMMON_SOURCES})

target_link_libraries(taller_common PUBLIC Threads::Threads)
