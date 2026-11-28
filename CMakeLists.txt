cmake_minimum_required(VERSION 3.16)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/src/VERSION" RETRIS_VERSION LIMIT_COUNT 1)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/VERSION")
project(Retris VERSION ${RETRIS_VERSION} LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(RETRIS_MIYOO_ALLIUM "Build the Miyoo Mini Allium package target" OFF)

set(RETRIS_SOFTWARE_RENDERER OFF)
if(RETRIS_MIYOO_ALLIUM)
    set(RETRIS_SOFTWARE_RENDERER ON)

    set(SDL_AUDIO OFF CACHE BOOL "" FORCE)
    set(SDL_JOYSTICK OFF CACHE BOOL "" FORCE)
    set(SDL_HAPTIC OFF CACHE BOOL "" FORCE)
    set(SDL_SENSOR OFF CACHE BOOL "" FORCE)
    set(SDL_POWER OFF CACHE BOOL "" FORCE)
    set(SDL_ALSA OFF CACHE BOOL "" FORCE)
    set(SDL_JACK OFF CACHE BOOL "" FORCE)
    set(SDL_PULSEAUDIO OFF CACHE BOOL "" FORCE)
    set(SDL_PIPEWIRE OFF CACHE BOOL "" FORCE)
    set(SDL_SNDIO OFF CACHE BOOL "" FORCE)
    set(SDL_ESD OFF CACHE BOOL "" FORCE)
    set(SDL_NAS OFF CACHE BOOL "" FORCE)
    set(SDL_LIBSAMPLERATE OFF CACHE BOOL "" FORCE)
    set(SDL_DBUS OFF CACHE BOOL "" FORCE)
    set(SDL_IBUS OFF CACHE BOOL "" FORCE)
    set(SDL_LIBUDEV OFF CACHE BOOL "" FORCE)
    set(SDL_X11 OFF CACHE BOOL "" FORCE)
    set(SDL_WAYLAND OFF CACHE BOOL "" FORCE)
    set(SDL_KMSDRM ON CACHE BOOL "" FORCE)
    set(SDL_KMSDRM_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_RPI OFF CACHE BOOL "" FORCE)
    set(SDL_VIVANTE OFF CACHE BOOL "" FORCE)
    set(SDL_OPENGL OFF CACHE BOOL "" FORCE)
    set(SDL_OPENGLES OFF CACHE BOOL "" FORCE)
    set(SDL_VULKAN OFF CACHE BOOL "" FORCE)
    set(SDL_HIDAPI OFF CACHE BOOL "" FORCE)
endif()

# Build SDL2 statically from source
include(FetchContent)
FetchContent_Declare(
    SDL2
    URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.9/SDL2-2.30.9.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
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
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(SDL2TTF_VENDORED ON CACHE BOOL "" FORCE)
set(SDL2TTF_SHARED OFF CACHE BOOL "" FORCE)
set(SDL2TTF_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDL2TTF_HARFBUZZ OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL2_ttf)

add_executable(retris)

set(RETRIS_RENDERER_SOURCE src/Renderer.cpp)
if(RETRIS_SOFTWARE_RENDERER)
    set(RETRIS_RENDERER_SOURCE src/RendererSoftware.cpp)
endif()

target_sources(retris PRIVATE
    src/main.cpp
    src/Game.cpp
    src/Board.cpp
    src/Piece.cpp
    ${RETRIS_RENDERER_SOURCE}
    src/Menu.cpp
    src/InputHandler.cpp
    src/Log.cpp
)

target_include_directories(retris PRIVATE src)

target_link_libraries(retris PRIVATE
    SDL2::SDL2main
    SDL2::SDL2-static
    SDL2_ttf::SDL2_ttf-static
)

if(RETRIS_SOFTWARE_RENDERER)
    target_compile_definitions(retris PRIVATE RETRIS_SOFTWARE_RENDERER)
else()
    if(WIN32)
        target_link_libraries(retris PRIVATE opengl32)
    else()
        find_package(OpenGL REQUIRED)
        target_link_libraries(retris PRIVATE OpenGL::GL)
    endif()
endif()

if(RETRIS_MIYOO_ALLIUM)
    target_compile_definitions(retris PRIVATE RETRIS_MIYOO_ALLIUM)
    target_link_options(retris PRIVATE -static-libstdc++ -static-libgcc)
    target_link_libraries(retris PRIVATE dl pthread)
endif()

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
        ${CMAKE_SOURCE_DIR}/src/retris.glsl
        $<TARGET_FILE_DIR:retris>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/src/retris.ttf
        $<TARGET_FILE_DIR:retris>
)

if(RETRIS_MIYOO_ALLIUM)
    set(RETRIS_ALLIUM_PACKAGE_ROOT "${CMAKE_BINARY_DIR}/miyoo-allium")
    set(RETRIS_ALLIUM_PACKAGE_DIR "${RETRIS_ALLIUM_PACKAGE_ROOT}/Retris.pak")
    set(RETRIS_ALLIUM_LAUNCH_SH "${CMAKE_BINARY_DIR}/launch-allium.sh")

    file(WRITE "${RETRIS_ALLIUM_LAUNCH_SH}" "#!/bin/sh\nHOME=\${PWD}\nexport HOME\nexec ./retris\n")

    add_custom_target(miyoo-allium
        COMMAND ${CMAKE_COMMAND} -E rm -rf "${RETRIS_ALLIUM_PACKAGE_DIR}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${RETRIS_ALLIUM_PACKAGE_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:retris>" "${RETRIS_ALLIUM_PACKAGE_DIR}/retris"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/src/retris.ttf" "${RETRIS_ALLIUM_PACKAGE_DIR}/retris.ttf"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${RETRIS_ALLIUM_LAUNCH_SH}" "${RETRIS_ALLIUM_PACKAGE_DIR}/launch.sh"
        COMMAND /bin/chmod +x "${RETRIS_ALLIUM_PACKAGE_DIR}/retris" "${RETRIS_ALLIUM_PACKAGE_DIR}/launch.sh"
        COMMAND ${CMAKE_STRIP} "${RETRIS_ALLIUM_PACKAGE_DIR}/retris"
        DEPENDS retris
        COMMENT "Packaging Retris for Allium CFW"
    )
endif()
