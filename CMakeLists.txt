cmake_minimum_required(VERSION 3.24)
project(NovaGUI VERSION 2.0.0 LANGUAGES C CXX)

option(NOVAGUI_BUILD_DEMO "Build the NovaGUI demo" ${PROJECT_IS_TOP_LEVEL})
option(NOVAGUI_BUILD_SHOWCASE "Build the renderer showcase and benchmark" ${PROJECT_IS_TOP_LEVEL})
option(NOVAGUI_USE_SYSTEM_GLFW "Use an installed GLFW package" OFF)
option(NOVAGUI_USE_SYSTEM_FREETYPE "Use an installed FreeType package" OFF)
option(NOVAGUI_TEST_GRAPHICS "Register tests requiring a desktop and OpenGL context" OFF)

find_package(OpenGL REQUIRED)
if(NOVAGUI_USE_SYSTEM_GLFW)
    find_package(glfw3 3.4 CONFIG REQUIRED)
else()
    include(FetchContent)
    set(GLFW_BUILD_EXAMPLES OFF)
    set(GLFW_BUILD_TESTS OFF)
    set(GLFW_BUILD_DOCS OFF)
    set(GLFW_INSTALL OFF)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        option(GLFW_BUILD_WAYLAND "Build GLFW's Wayland backend" OFF)
    endif()
    FetchContent_Declare(glfw
        URL https://codeload.github.com/glfw/glfw/tar.gz/refs/tags/3.4
        URL_HASH SHA256=c038d34200234d071fae9345bc455e4a8f2f544ab60150765d7704e08f3dac01
        TLS_VERIFY TRUE
    )
    FetchContent_MakeAvailable(glfw)
endif()

if(NOVAGUI_USE_SYSTEM_FREETYPE)
    find_package(Freetype 2.14 REQUIRED)
    set(novagui_freetype Freetype::Freetype)
else()
    include(FetchContent)
    set(FT_DISABLE_ZLIB ON)
    set(FT_DISABLE_BZIP2 ON)
    set(FT_DISABLE_PNG ON)
    set(FT_DISABLE_HARFBUZZ ON)
    set(FT_DISABLE_BROTLI ON)
    set(SKIP_INSTALL_ALL ON)
    FetchContent_Declare(freetype
        URL https://codeload.github.com/freetype/freetype/tar.gz/refs/tags/VER-2-14-3
        URL_HASH SHA256=dc49de6b01a266eef4876a4dd34d9842c475d3e28ff2eff63bd2fb760ab56261
        TLS_VERIFY TRUE
    )
    FetchContent_MakeAvailable(freetype)
    unset(SKIP_INSTALL_ALL)
    set(novagui_freetype freetype)
endif()

include(FetchContent)
function(novagui_add_harfbuzz)
    set(HB_BUILD_SUBSET OFF)
    set(HB_HAVE_CORETEXT OFF)
    set(SKIP_INSTALL_ALL ON)
    FetchContent_Declare(harfbuzz
        URL https://codeload.github.com/harfbuzz/harfbuzz/tar.gz/refs/tags/12.3.2
        URL_HASH SHA256=3ca6621821e19266710ec1a0cb6146fdc832a75828f7c55fea5502c2a810c3c8
        TLS_VERIFY TRUE
    )
    FetchContent_MakeAvailable(harfbuzz)
endfunction()
novagui_add_harfbuzz()

set(novagui_font "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/NotoSans.ttf")
set(novagui_font_source "${CMAKE_CURRENT_BINARY_DIR}/novagui_fallback_font.cpp")
add_custom_command(OUTPUT "${novagui_font_source}"
    COMMAND "${CMAKE_COMMAND}" "-DINPUT=${novagui_font}" "-DOUTPUT=${novagui_font_source}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFont.cmake"
    DEPENDS "${novagui_font}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFont.cmake"
    VERBATIM
)

add_library(novagui STATIC novagui/typography.cpp novagui/renderer.cpp
    novagui/renderer_gl.cpp "${novagui_font_source}")
add_library(NovaGUI::NovaGUI ALIAS novagui)
target_include_directories(novagui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(novagui PUBLIC cxx_std_20)
target_link_libraries(novagui PUBLIC glfw OpenGL::GL PRIVATE ${novagui_freetype} harfbuzz)

if(NOVAGUI_BUILD_DEMO)
    add_executable(novagui_demo main.cpp)
    target_link_libraries(novagui_demo PRIVATE NovaGUI::NovaGUI)
    foreach(asset IN ITEMS test1.jpg test2.jpg)
        configure_file("${asset}" "assets/${asset}" COPYONLY)
        add_custom_command(TARGET novagui_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_CURRENT_BINARY_DIR}/assets/${asset}"
                "$<TARGET_FILE_DIR:novagui_demo>/${asset}"
            VERBATIM
        )
    endforeach()
    set_target_properties(novagui_demo PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:novagui_demo>"
    )
endif()

if(NOVAGUI_BUILD_SHOWCASE)
    add_executable(novagui_showcase examples/renderer_showcase.cpp)
    target_link_libraries(novagui_showcase PRIVATE NovaGUI::NovaGUI)
endif()

if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
endif()
if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL)
    add_subdirectory(tests)
endif()
