find_package(Qt6 COMPONENTS Widgets REQUIRED)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)


add_executable(taller_editor ${EDITOR_SRC})


target_sources(
        PRIVATE
        # TODO: Acá vamos agregando los .cpp
        PUBLIC
        # TODO: Acá vamos agregando los .cpp
)
target_link_libraries(taller_editor PRIVATE Qt6::Widgets taller_common)
