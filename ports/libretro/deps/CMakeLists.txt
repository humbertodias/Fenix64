cmake_minimum_required(VERSION 3.24)
project(fenix_static_deps C)
include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# Keep verified archives available for subsequent offline builds.
function(source name filename url digest)
    set(archive "${CMAKE_BINARY_DIR}/../downloads/${filename}")
    file(DOWNLOAD "${url}" "${archive}" EXPECTED_HASH "SHA256=${digest}" TLS_VERIFY ON)
    FetchContent_Declare(${name} URL "${archive}" URL_HASH "SHA256=${digest}"
        SOURCE_SUBDIR skip_auto_add)
    FetchContent_MakeAvailable(${name})
    set(${name}_SOURCE_DIR "${${name}_SOURCE_DIR}" PARENT_SCOPE)
    set(${name}_BINARY_DIR "${${name}_BINARY_DIR}" PARENT_SCOPE)
endfunction()

source(zlib zlib-1.3.1.tar.gz https://zlib.net/fossils/zlib-1.3.1.tar.gz
    9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23)
source(png libpng-1.6.47.tar.gz https://codeload.github.com/pnggroup/libpng/tar.gz/refs/tags/v1.6.47
    631a4c58ea6c10c81f160c4b21fa8495b715d251698ebc2552077e8450f30454)
source(sdl SDL2-2.32.10.tar.gz https://www.libsdl.org/release/SDL2-2.32.10.tar.gz
    5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165)
source(mixer SDL2_mixer-2.8.1.tar.gz https://www.libsdl.org/projects/SDL_mixer/release/SDL2_mixer-2.8.1.tar.gz
    cb760211b056bfe44f4a1e180cc7cb201137e4d1572f2002cc1be728efd22660)
source(xmp libxmp.tar.gz https://codeload.github.com/libsdl-org/libxmp/tar.gz/75e85f8a5be65f9f95fb946086bee17da158166f
    56d0191149fd289594ff2d735bb4ec5da2a693a38ef36d5cffb2ee9870efee44)

add_subdirectory("${zlib_SOURCE_DIR}" "${zlib_BINARY_DIR}" EXCLUDE_FROM_ALL)
# libpng also preprocesses headers outside its own compile target. Put both
# zlib headers in the same include directory for the cross compiler.
configure_file("${zlib_SOURCE_DIR}/zlib.h" "${zlib_BINARY_DIR}/zlib.h" COPYONLY)
set(ZLIB_INCLUDE_DIR "${zlib_BINARY_DIR}")
set(ZLIB_LIBRARY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/libz.a")
set(PNG_SHARED OFF CACHE BOOL "")
set(PNG_TESTS OFF CACHE BOOL "")
set(PNG_TOOLS OFF CACHE BOOL "")
add_subdirectory("${png_SOURCE_DIR}" "${png_BINARY_DIR}" EXCLUDE_FROM_ALL)
target_include_directories(png_static PRIVATE "${zlib_BINARY_DIR}")

# The frontend handles physical video and audio. Retain SDL's dummy drivers
# and virtual joystick, and avoid runtime probing for third-party libraries.
foreach(opt SHARED TEST TESTS X11 WAYLAND KMSDRM RPI ALSA JACK PIPEWIRE
        PULSEAUDIO SNDIO NAS OSS LIBSAMPLERATE DBUS IBUS LIBUDEV COCOA METAL RENDER_METAL
        OPENGL OPENGLES VULKAN HAPTIC HIDAPI_JOYSTICK SYSTEM_ICONV)
    set(SDL_${opt} OFF CACHE BOOL "" FORCE)
endforeach()
set(SDL_CCACHE OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "")
set(SDL_STATIC_PIC ON CACHE BOOL "")
set(SDL2_DISABLE_SDL2MAIN ON CACHE BOOL "")
add_subdirectory("${sdl_SOURCE_DIR}" "${sdl_BINARY_DIR}" EXCLUDE_FROM_ALL)

# SDL_mixer uses its built-in WAV, FLAC, MP3, Vorbis and TiMidity decoders.
# Supply the tracker decoder in the location expected by its vendored build.
file(CREATE_LINK "${xmp_SOURCE_DIR}" "${mixer_SOURCE_DIR}/external/libxmp" SYMBOLIC)
set(LIBXMP_PIC ON CACHE BOOL "")
set(LIBXMP_DOCS OFF CACHE BOOL "")
set(SDL2MIXER_VENDORED ON CACHE BOOL "")
foreach(opt INSTALL SAMPLES DEPS_SHARED CMD OPUS WAVPACK MIDI_NATIVE MIDI_FLUIDSYNTH)
    set(SDL2MIXER_${opt} OFF CACHE BOOL "")
endforeach()
add_subdirectory("${mixer_SOURCE_DIR}" "${mixer_BINARY_DIR}" EXCLUDE_FROM_ALL)
add_custom_target(fenix_deps DEPENDS SDL2-static SDL2_mixer xmp_static png_static zlibstatic)

# Use the same archive names on MinGW and Unix.
if(MINGW)
    set_target_properties(zlibstatic PROPERTIES OUTPUT_NAME z)
    set_target_properties(SDL2-static PROPERTIES OUTPUT_NAME SDL2)
    set_target_properties(SDL2_mixer PROPERTIES OUTPUT_NAME SDL2_mixer)
    set_target_properties(xmp_static PROPERTIES OUTPUT_NAME xmp)
endif()
