add_executable(novagui_tests foundation.cpp context_probe.cpp)
target_link_libraries(novagui_tests PRIVATE NovaGUI::NovaGUI)
add_test(NAME novagui.foundation COMMAND novagui_tests)
set_tests_properties(novagui.foundation PROPERTIES WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")

add_executable(novagui_clipboard_test clipboard.cpp)
target_link_libraries(novagui_clipboard_test PRIVATE NovaGUI::NovaGUI)
add_test(NAME novagui.clipboard COMMAND novagui_clipboard_test)
set_tests_properties(novagui.clipboard PROPERTIES TIMEOUT 20)

if(NOVAGUI_TEST_GRAPHICS)
    add_executable(novagui_graphics_smoke graphics_smoke.cpp)
    target_link_libraries(novagui_graphics_smoke PRIVATE NovaGUI::NovaGUI)
    add_test(NAME novagui.graphics_core COMMAND novagui_graphics_smoke --core)
    add_test(NAME novagui.graphics_legacy COMMAND novagui_graphics_smoke --legacy)
    set_tests_properties(novagui.graphics_core novagui.graphics_legacy PROPERTIES
        TIMEOUT 20 WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
endif()

add_executable(novagui_layout_test layout.cpp)
target_link_libraries(novagui_layout_test PRIVATE NovaGUI::NovaGUI)
add_test(NAME novagui.layout COMMAND novagui_layout_test)
add_executable(novagui_layout_benchmark layout_benchmark.cpp)
target_link_libraries(novagui_layout_benchmark PRIVATE NovaGUI::NovaGUI)
