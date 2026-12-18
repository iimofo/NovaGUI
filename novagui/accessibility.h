#pragma once
struct GLFWwindow;
namespace tinygui::access {
#ifdef _WIN32
bool enable(GLFWwindow *);
void begin();
void publish();
void disable();
#else
inline bool enable(GLFWwindow *) {
    return false;
}
inline void begin() {}
inline void publish() {}
inline void disable() {}
#endif
} // namespace tinygui::access
