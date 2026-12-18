vcpkg_check_linkage(ONLY_STATIC_LIBRARY)
if(NOT VCPKG_BUILD_TYPE STREQUAL "release")
    message(FATAL_ERROR "Use a release-only triplet. NovaGUI requires one prefix per build type.")
endif()
get_filename_component(source "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
vcpkg_cmake_configure(SOURCE_PATH "${source}" OPTIONS
    -DNOVAGUI_BUILD_SHOWCASE=OFF -DNOVAGUI_BUILD_DEMO=OFF
    -DNOVAGUI_BUILD_MCP=OFF -DNOVAGUI_INSTALL=ON -DBUILD_TESTING=OFF)
vcpkg_cmake_install()
vcpkg_install_copyright(FILE_LIST "${source}/LICENSE")
