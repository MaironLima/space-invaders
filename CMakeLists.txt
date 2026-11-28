cmake_minimum_required(VERSION 3.21)
project(SpaceInvaders LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# raylib: usa o instalado no sistema (desktop) ou baixa e compila o 5.5.
# Pacote do codigo-fonte da versao (bem menor que clonar o repositorio com historico).
set(RAYLIB_URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
include(FetchContent)

if(EMSCRIPTEN)
    # No build web os .c do raylib entram direto no executavel, sem montar a libraylib.a:
    # no Windows com Controle de Aplicativo (Smart App Control) o llvm-ar do emsdk e bloqueado.
    # SOURCE_SUBDIR inexistente = so baixa, nao roda o CMake do raylib.
    FetchContent_Declare(raylib
        URL ${RAYLIB_URL}
        DOWNLOAD_EXTRACT_TIMESTAMP ON
        SOURCE_SUBDIR nao-usar-cmake-do-raylib)
    FetchContent_MakeAvailable(raylib)
    set(RAYLIB_SRC ${raylib_SOURCE_DIR}/src)
    set(RAYLIB_WEB_SOURCES
        ${RAYLIB_SRC}/rcore.c ${RAYLIB_SRC}/rshapes.c ${RAYLIB_SRC}/rtextures.c
        ${RAYLIB_SRC}/rtext.c ${RAYLIB_SRC}/rmodels.c ${RAYLIB_SRC}/raudio.c ${RAYLIB_SRC}/utils.c)
    set_source_files_properties(${RAYLIB_WEB_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")
else()
    find_package(raylib 5.5 QUIET)
    if(NOT raylib_FOUND)
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(raylib
            URL ${RAYLIB_URL}
            DOWNLOAD_EXTRACT_TIMESTAMP ON
            SYSTEM)
        FetchContent_MakeAvailable(raylib)
    endif()
endif()

set(GAME_SOURCES
    SpaceInvaders/Background.cpp
    SpaceInvaders/Bullet.cpp
    SpaceInvaders/Enemy.cpp
    SpaceInvaders/EnemyFactory.cpp
    SpaceInvaders/EnemyManager.cpp
    SpaceInvaders/Game.cpp
    SpaceInvaders/Gfx.cpp
    SpaceInvaders/Particle.cpp
    SpaceInvaders/Player.cpp
    SpaceInvaders/RankingClient.cpp
    SpaceInvaders/RoundedRectShape.cpp
    SpaceInvaders/Shield.cpp
    SpaceInvaders/SoundManager.cpp
    SpaceInvaders/Spritegen.cpp
    SpaceInvaders/Storage.cpp)

add_executable(SpaceInvaders SpaceInvaders/main.cpp ${GAME_SOURCES} ${RAYLIB_WEB_SOURCES})
target_include_directories(SpaceInvaders PRIVATE SpaceInvaders)
if(EMSCRIPTEN)
    target_include_directories(SpaceInvaders SYSTEM PRIVATE ${RAYLIB_SRC})
    target_compile_definitions(SpaceInvaders PRIVATE PLATFORM_WEB GRAPHICS_API_OPENGL_ES2)
else()
    target_link_libraries(SpaceInvaders PRIVATE raylib)
endif()

if(EMSCRIPTEN)
    # Gera index.html/.js/.wasm/.data direto na pasta que o servidor publica em "/"
    set(WEB_OUT ${CMAKE_SOURCE_DIR}/server/public/game)
    set_target_properties(SpaceInvaders PROPERTIES
        OUTPUT_NAME index
        SUFFIX ".html"
        RUNTIME_OUTPUT_DIRECTORY ${WEB_OUT})
    target_compile_options(SpaceInvaders PRIVATE -fexceptions)
    target_link_options(SpaceInvaders PRIVATE
        -fexceptions
        -sUSE_GLFW=3
        -sALLOW_MEMORY_GROWTH=1
        -sFORCE_FILESYSTEM=1
        -sEXPORTED_RUNTIME_METHODS=HEAPF32 # o audio do raylib (miniaudio) le Module.HEAPF32
        -lidbfs.js
        "--preload-file=${CMAKE_SOURCE_DIR}/SpaceInvaders/assets@assets"
        "--pre-js=${CMAKE_SOURCE_DIR}/web/pre.js"
        "--shell-file=${CMAKE_SOURCE_DIR}/web/shell.html")
    set_property(TARGET SpaceInvaders APPEND PROPERTY LINK_DEPENDS
        ${CMAKE_SOURCE_DIR}/web/pre.js ${CMAKE_SOURCE_DIR}/web/shell.html)
    # Para hospedar o front na Vercel: repassa /scores e /ranking para a VPS
    add_custom_command(TARGET SpaceInvaders POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_SOURCE_DIR}/web/vercel.json ${WEB_OUT}/vercel.json)
elseif(WIN32)
    target_link_libraries(SpaceInvaders PRIVATE winhttp)
endif()

if(MSVC)
    target_compile_options(SpaceInvaders PRIVATE /W3 /utf-8)
else()
    target_compile_options(SpaceInvaders PRIVATE -Wall -Wextra)
endif()

if(NOT EMSCRIPTEN AND EXISTS ${CMAKE_SOURCE_DIR}/SpaceInvaders/assets)
    add_custom_command(TARGET SpaceInvaders POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/SpaceInvaders/assets
            $<TARGET_FILE_DIR:SpaceInvaders>/assets
        COMMENT "Copiando assets")
endif()
