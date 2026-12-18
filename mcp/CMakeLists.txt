include(FetchContent)
FetchContent_Declare(nlohmann_json
    URL https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.12.0
    URL_HASH SHA256=4b92eb0c06d10683f7447ce9406cb97cd4b453be18d7279320f7b2f025c10187
    TLS_VERIFY TRUE)
FetchContent_MakeAvailable(nlohmann_json)
add_library(novagui_ipc STATIC ipc.cpp protocol.cpp)
target_link_libraries(novagui_ipc PUBLIC nlohmann_json::nlohmann_json PRIVATE advapi32 ole32)
target_compile_features(novagui_ipc PUBLIC cxx_std_20)
add_executable(novagui-mcp server.cpp)
target_link_libraries(novagui-mcp PRIVATE novagui_ipc)
add_library(novagui_bridge STATIC bridge.cpp)
target_link_libraries(novagui_bridge PUBLIC NovaGUI::NovaGUI PRIVATE novagui_ipc windowscodecs ole32 uuid)
target_compile_definitions(novagui_bridge PUBLIC NOVAGUI_MCP=1)
if(TARGET novagui_widget_gallery)
    target_link_libraries(novagui_widget_gallery PRIVATE novagui_bridge)
endif()

if(BUILD_TESTING AND NOVAGUI_TEST_GRAPHICS AND TARGET novagui_widget_gallery)
    find_program(NOVAGUI_NODE node)
    if(NOVAGUI_NODE)
        add_test(NAME novagui.mcp COMMAND "${NOVAGUI_NODE}" "${PROJECT_SOURCE_DIR}/tests/mcp.mjs"
            $<TARGET_FILE:novagui-mcp> $<TARGET_FILE:novagui_widget_gallery>)
        set_tests_properties(novagui.mcp PROPERTIES LABELS desktop RUN_SERIAL TRUE TIMEOUT 60)
    endif()
endif()
