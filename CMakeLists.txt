cmake_minimum_required(VERSION 3.16)
project(DrillZ LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

add_executable(drillz
    src/main.cpp
    src/map_sf.cpp
    src/character.cpp
    src/player.cpp
    src/vehicle.cpp
    src/weapons.cpp
    src/input.cpp
    src/peoplenav.cpp
    src/zombies.cpp
    src/enemies.cpp
    src/world.cpp
    src/audio.cpp
    src/save.cpp
    src/ui.cpp
    src/net.cpp
    src/mp.cpp
)
target_link_libraries(drillz PRIVATE raylib)
if(WIN32)
    target_link_libraries(drillz PRIVATE ws2_32)
endif()

# Copia os assets para ao lado do executável (alternativa: rodar da raiz do projeto)
add_custom_command(TARGET drillz POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:drillz>/assets)
