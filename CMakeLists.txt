cmake_minimum_required(VERSION 3.16)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/src/VERSION" RETRIS_VERSION LIMIT_COUNT 1)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/VERSION")
project(Retris VERSION ${RETRIS_VERSION} LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build SDL2 statically from source
include(FetchContent)
FetchContent_Declare(
    SDL2
    URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.9/SDL2-2.30.9.zip
)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL2)

# Point SDL2_ttf to the SDL2 we just built
set(SDL2_DIR "${sdl2_BINARY_DIR}" CACHE PATH "" FORCE)

# Build SDL2_ttf statically from source with vendored dependencies
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    SDL2_ttf
    URL https://github.com/libsdl-org/SDL_ttf/releases/download/release-2.22.0/SDL2_ttf-2.22.0.zip
)
set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
set(SDLTTF_SHARED OFF CACHE BOOL "" FORCE)
set(SDLTTF_SAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL2_ttf)

add_executable(retris)

target_sources(retris PRIVATE
    src/main.cpp
    src/Game.cpp
    src/Board.cpp
    src/Piece.cpp
    src/Renderer.cpp
    src/Menu.cpp
    src/InputHandler.cpp
)

target_include_directories(retris PRIVATE src)

target_link_libraries(retris PRIVATE
    SDL2::SDL2main
    SDL2::SDL2-static
    SDL2_ttf::SDL2_ttf-static
    opengl32
)

# Windows: link required system libraries for static SDL2
if(WIN32)
    target_compile_definitions(retris PRIVATE NOMINMAX)
    target_link_libraries(retris PRIVATE
        winmm
        imm32
        version
        setupapi
        dinput8
        dxguid
        user32
        gdi32
        shell32
        ole32
        oleaut32
        advapi32
    )
endif()

# Copy shader asset next to the executable so it can be found at runtime
add_custom_command(TARGET retris POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/src/shader.glsl
        ${CMAKE_SOURCE_DIR}/src/retris.ttf
        $<TARGET_FILE_DIR:retris>
)
