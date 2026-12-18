#pragma once
#include "renderer.h"
#include "typography.h"
#include <algorithm>
#include <cmath>
#include <string>
// Windows RPC headers define small as char, including at Theme::small() call sites.
#if defined(_WIN32) && defined(small)
#undef small
#endif
struct GLFWwindow;
namespace tinygui::ui {
enum class Scheme { Light, Dark, System, HighContrast };
struct Theme {
    Color canvas, surface, control, ink, muted, line, accent, onAccent, error, success, shadow;
    float spacing = 10, padding = 14, radius = 7, border = 1, opacity = 1, elevation = 3, duration = .16f;
    float body = 14, caption = 12, title = 24;
    bool reducedMotion = false, highContrast = false;
    FontStyle normal() const { return {body}; }
    FontStyle small() const { return {caption}; }
    FontStyle heading() const { return {title, FontWeight::Semibold}; }
    void setAccent(Color);
};
Theme preset(Scheme);
std::string exportTheme(Theme);
bool importTheme(std::string_view, Theme &);
enum class FileAction { Open, Save, Directory };
enum class FileStatus { Chosen, Cancelled, Unsupported, Failed };
struct FileResult {
    FileStatus status;
    std::filesystem::path path;
};
FileResult fileDialog(GLFWwindow *, FileAction);
enum class Easing { Linear, Smooth, Out };
inline float ease(float t, Easing e = Easing::Smooth) {
    t = std::clamp(t, 0.f, 1.f);
    return e == Easing::Linear ? t : e == Easing::Smooth ? t * t * (3 - 2 * t) : 1 - std::pow(1 - t, 3.f);
}
inline Color mix(Color a, Color b, float t) {
    return {std::lerp(a.r, b.r, t), std::lerp(a.g, b.g, t), std::lerp(a.b, b.b, t), std::lerp(a.a, b.a, t)};
}
inline Rect mix(Rect a, Rect b, float t) {
    return {std::lerp(a.x, b.x, t), std::lerp(a.y, b.y, t), std::lerp(a.width, b.width, t),
            std::lerp(a.height, b.height, t)};
}
inline Color fade(Color a, float opacity) {
    a.a *= std::clamp(opacity, 0.f, 1.f);
    return a;
}
struct Motion {
    float from = 0, to = 0;
    double start = 0;
    float value(double now, const Theme &t, Easing curve = Easing::Smooth) const {
        return t.reducedMotion || t.duration <= 0
                   ? to
                   : std::lerp(from, to, ease(float(now - start) / t.duration, curve));
    }
    float target(float v, double now, const Theme &t) {
        if (v != to) {
            from = value(now, t);
            start = now;
            to = v;
        }
        return value(now, t);
    }
};
} // namespace tinygui::ui
