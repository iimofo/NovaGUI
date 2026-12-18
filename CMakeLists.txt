cmake_minimum_required(VERSION 3.24)
project(NovaGUI VERSION 2.0.0 LANGUAGES C CXX)
set(NOVAGUI_VERSION "${PROJECT_VERSION}-beta.1")
include(GNUInstallDirs)
option(NOVAGUI_INSTALL "Install the SDK" ${PROJECT_IS_TOP_LEVEL})
option(NOVAGUI_BUILD_SHARED "Build Unix shared library with system shared GLFW" OFF)
option(NOVAGUI_STATIC_RUNTIME "Statically link MinGW executables" OFF)
if(MINGW AND NOVAGUI_STATIC_RUNTIME)
    add_link_options(-static)
endif()
if(MSVC)
    add_compile_options(/utf-8)
endif()
# Keep embedded dependencies static, scoped to this directory.
set(BUILD_SHARED_LIBS OFF)
set(nova_kind STATIC)
if(NOVAGUI_BUILD_SHARED)
    if(NOT UNIX OR NOT NOVAGUI_USE_SYSTEM_GLFW)
        message(FATAL_ERROR "Shared SDK requires Unix and NOVAGUI_USE_SYSTEM_GLFW=ON")
    endif()
    set(nova_kind SHARED)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

option(NOVAGUI_BUILD_DEMO "Build the NovaGUI demo" ${PROJECT_IS_TOP_LEVEL})
option(NOVAGUI_BUILD_SHOWCASE "Build the renderer and input showcases" ${PROJECT_IS_TOP_LEVEL})
option(NOVAGUI_USE_SYSTEM_GLFW "Use an installed GLFW package" OFF)
option(NOVAGUI_USE_SYSTEM_FREETYPE "Use an installed FreeType package" OFF)
option(NOVAGUI_TEST_GRAPHICS "Register tests requiring a desktop and OpenGL context" OFF)

find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)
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
    set(FT_DISABLE_HVF ON)
    set(FT_DISABLE_ZLIB ON)
    set(FT_DISABLE_BZIP2 ON)
    set(FT_DISABLE_PNG ON)
    set(FT_DISABLE_HARFBUZZ ON)
    set(FT_DISABLE_BROTLI ON)
    set(SKIP_INSTALL_ALL ON)
    FetchContent_Declare(freetype
        URL https://codeload.github.com/freetype/freetype/tar.gz/refs/tags/VER-2-15-0
        URL_HASH SHA256=87c7f1f8699b91e89f773f7dcfa505b044e1dae67f62a55d4e29c3afdcac4fb8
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

function(novagui_add_unicode)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(UTF8PROC_INSTALL OFF)
    set(BUILD_TESTING OFF)
    FetchContent_Declare(utf8proc
        URL https://codeload.github.com/JuliaStrings/utf8proc/tar.gz/refs/tags/v2.11.0
        URL_HASH SHA256=c24379b5fa0a429a1f9a3fc23b44a75f2b141a34c09146a529a55d20a5808070
        TLS_VERIFY TRUE
    )
    FetchContent_Declare(sheenbidi
        GIT_REPOSITORY https://github.com/Tehreer/SheenBidi.git
        GIT_TAG ad1e91b4fc0f70480bd817931c05699837b1b7fb
        GIT_CONFIG core.symlinks=false
    )
    FetchContent_MakeAvailable(utf8proc sheenbidi)
    # Bundle only the private archive, without installing a second SDK.
    if(sheenbidi_SOURCE_DIR AND TARGET SheenBidi)
        set_property(DIRECTORY "${sheenbidi_SOURCE_DIR}" PROPERTY EXCLUDE_FROM_ALL TRUE)
    endif()
endfunction()
novagui_add_unicode()

set(novagui_font "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/NotoSans.ttf")
set(novagui_font_source "${CMAKE_CURRENT_BINARY_DIR}/novagui_fallback_font.cpp")
add_custom_command(OUTPUT "${novagui_font_source}"
    COMMAND "${CMAKE_COMMAND}" "-DINPUT=${novagui_font}" "-DOUTPUT=${novagui_font_source}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFont.cmake"
    DEPENDS "${novagui_font}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFont.cmake"
    VERBATIM
)

add_library(novagui ${nova_kind} novagui/query.cpp novagui/design.cpp novagui/platform.cpp novagui/layout.cpp novagui/typography.cpp novagui/unicode.cpp novagui/input.cpp novagui/renderer.cpp
    novagui/renderer_gl.cpp novagui/images.cpp "${novagui_font_source}")
add_library(NovaGUI::NovaGUI ALIAS novagui)
configure_file(cmake/version.h.in generated/novagui/version.h @ONLY)
set_target_properties(novagui PROPERTIES EXPORT_NAME NovaGUI VERSION ${PROJECT_VERSION} SOVERSION 2)
target_include_directories(novagui PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_compile_features(novagui PUBLIC cxx_std_20)
target_link_libraries(novagui PUBLIC "$<BUILD_INTERFACE:glfw>" OpenGL::GL PRIVATE Threads::Threads
    "$<BUILD_INTERFACE:${novagui_freetype};harfbuzz;utf8proc;SheenBidi::SheenBidi>")

if(WIN32)
    target_sources(novagui PRIVATE novagui/uia.cpp novagui/ime.cpp)
    target_link_libraries(novagui PRIVATE ole32 oleaut32 uuid advapi32 uiautomationcore comctl32 imm32)
endif()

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
    add_executable(novagui_widget_gallery examples/widget_gallery.cpp)
    target_link_libraries(novagui_widget_gallery PRIVATE NovaGUI::NovaGUI)
    if(WIN32)
        target_link_libraries(novagui_widget_gallery PRIVATE psapi)
    endif()
    add_executable(novagui_layout_showcase examples/layout_showcase.cpp)
    target_link_libraries(novagui_layout_showcase PRIVATE NovaGUI::NovaGUI)
    add_executable(novagui_showcase examples/renderer_showcase.cpp)
    target_link_libraries(novagui_showcase PRIVATE NovaGUI::NovaGUI)
    add_executable(novagui_unicode_showcase examples/unicode_showcase.cpp)
    target_link_libraries(novagui_unicode_showcase PRIVATE NovaGUI::NovaGUI)
    if(MSVC)
        target_compile_options(novagui_unicode_showcase PRIVATE /utf-8)
    endif()
endif()

if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
endif()
if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL)
    add_subdirectory(tests)
endif()

option(NOVAGUI_BUILD_MCP "Build optional Windows local MCP tools and gallery adapter" OFF)
if(NOVAGUI_BUILD_MCP)
    if(NOT WIN32)
        message(FATAL_ERROR "The NovaGUI MCP transport currently requires Windows")
    endif()
    add_subdirectory(mcp)
endif()
if(NOVAGUI_INSTALL)
    include(cmake/Install.cmake)
endif()
