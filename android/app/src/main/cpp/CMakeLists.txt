
cmake_minimum_required(VERSION 3.18)
project(drillz LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Configuração Raylib
include(FetchContent)

set(PLATFORM Android CACHE STRING "" FORCE)
set(GRAPHICS GRAPHICS_API_OPENGL_ES3 CACHE STRING "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(raylib)

# Diretório raiz do projeto
get_filename_component(
    ROOT
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../.."
    ABSOLUTE
)

set(S "${ROOT}/src")

# Android Native App Glue
set(NATIVE_APP_GLUE
    "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue"
)

if(NOT EXISTS "${NATIVE_APP_GLUE}/android_native_app_glue.c")
    message(FATAL_ERROR "Android Native App Glue não encontrado no NDK")
endif()

add_library(native_app_glue STATIC
    "${NATIVE_APP_GLUE}/android_native_app_glue.c"
)

target_include_directories(native_app_glue PUBLIC
    "${NATIVE_APP_GLUE}"
)

# Executável nativo do jogo
add_library(drillz SHARED
    ${S}/main.cpp
    ${S}/map_sf.cpp
    ${S}/character.cpp
    ${S}/player.cpp
    ${S}/vehicle.cpp
    ${S}/weapons.cpp
    ${S}/input.cpp
    ${S}/peoplenav.cpp
    ${S}/zombies.cpp
    ${S}/enemies.cpp
    ${S}/euphoria.cpp
    ${S}/world.cpp
    ${S}/audio.cpp
    ${S}/save.cpp
    ${S}/ui.cpp
    ${S}/net.cpp
    ${S}/mp.cpp
)

target_include_directories(drillz PRIVATE
    "${S}"
    "${NATIVE_APP_GLUE}"
)

target_compile_definitions(drillz PRIVATE
    PLATFORM_ANDROID
)

set(CMAKE_SHARED_LINKER_FLAGS
    "${CMAKE_SHARED_LINKER_FLAGS} -u ANativeActivity_onCreate"
)

target_link_libraries(drillz PRIVATE
    raylib
    native_app_glue
    log
    android
    EGL
    GLESv3
    OpenSLES
)
