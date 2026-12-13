#pragma once
#include <cstdint>
#include <string_view>
struct GLFWwindow;
namespace tinygui::ime {
#ifdef _WIN32
bool attach(GLFWwindow *);
void detach();
void finish();
std::string_view anchor(std::uint64_t, int x, int y, int height, bool secret);
bool composing();
#else
inline bool attach(GLFWwindow *) {
    return false;
}
inline void detach() {}
inline void finish() {}
inline std::string_view anchor(std::uint64_t, int, int, int, bool) {
    return {};
}
inline bool composing() {
    return false;
}
#endif
} // namespace tinygui::ime
