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
        LABELS desktop SKIP_RETURN_CODE 77 TIMEOUT 20 WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
endif()

add_executable(novagui_layout_test layout.cpp)
target_link_libraries(novagui_layout_test PRIVATE NovaGUI::NovaGUI)
add_test(NAME novagui.layout COMMAND novagui_layout_test)
add_executable(novagui_layout_benchmark layout_benchmark.cpp)
target_link_libraries(novagui_layout_benchmark PRIVATE NovaGUI::NovaGUI)

add_executable(novagui_widget_test widgets.cpp)
target_link_libraries(novagui_widget_test PRIVATE NovaGUI::NovaGUI)
add_test(NAME novagui.widgets COMMAND novagui_widget_test)
if(NOVAGUI_TEST_GRAPHICS)
    foreach(backend core legacy)
        add_test(NAME novagui.widgets_${backend} COMMAND novagui_widget_test --${backend})
        set_tests_properties(novagui.widgets_${backend} PROPERTIES
            LABELS desktop SKIP_RETURN_CODE 77 TIMEOUT 30 WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    endforeach()
endif()

if(WIN32 AND NOVAGUI_TEST_GRAPHICS AND TARGET novagui_widget_gallery)
    add_test(NAME novagui.accessibility COMMAND powershell.exe -NoProfile -ExecutionPolicy RemoteSigned
        -File "${CMAKE_CURRENT_SOURCE_DIR}/accessibility.ps1" $<TARGET_FILE:novagui_widget_gallery>)
    set_tests_properties(novagui.accessibility PROPERTIES LABELS desktop RUN_SERIAL TRUE TIMEOUT 30)
endif()

if(WIN32 AND NOVAGUI_TEST_GRAPHICS)
    add_executable(novagui_dialog_test dialogs.cpp)
    target_link_libraries(novagui_dialog_test PRIVATE NovaGUI::NovaGUI)
    add_test(NAME novagui.dialogs COMMAND novagui_dialog_test)
    set_tests_properties(novagui.dialogs PROPERTIES LABELS "desktop;interactive" RUN_SERIAL TRUE TIMEOUT 40)
endif()

add_executable(novagui_semantic_test semantics.cpp)
target_link_libraries(novagui_semantic_test PRIVATE NovaGUI::NovaGUI)
add_test(NAME novagui.semantics COMMAND novagui_semantic_test)
