cmake_minimum_required(VERSION 3.16)
project(Retris VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fetch SFML
include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries")
FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 2.6.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SFML)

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
    sfml-graphics
    sfml-window
    sfml-system
)

# Windows static linking: link required system libraries
if(WIN32 AND SFML_STATIC_LIBRARIES)
    target_link_libraries(retris PRIVATE
        opengl32
        gdi32
        winmm
        ws2_32
        shlwapi
    )
endif()

# Windows specific: set subsystem to windows but with console for debugging
if(WIN32)
    target_link_libraries(retris PRIVATE sfml-main)
endif()

# Copy assets if needed (none for now, we draw procedurally)
