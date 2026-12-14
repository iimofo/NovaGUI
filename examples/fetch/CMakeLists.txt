cmake_minimum_required(VERSION 3.24)
project(NovaFetch LANGUAGES C CXX)
include(FetchContent)
# Use an unpacked source distribution. Override for a separate checkout.
set(NOVA_SOURCE "${CMAKE_CURRENT_LIST_DIR}/../.." CACHE PATH "Local NovaGUI sources")
FetchContent_Declare(NovaGUI SOURCE_DIR "${NOVA_SOURCE}")
FetchContent_MakeAvailable(NovaGUI)
add_executable(fetch_example ../consumer/minimal.cpp)
target_link_libraries(fetch_example PRIVATE NovaGUI::NovaGUI)
