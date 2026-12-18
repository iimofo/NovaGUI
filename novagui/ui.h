#pragma once
#include "../tinygui.h"
#include "models.h"
#include <bit>
#include <cctype>
#include <charconv>
#include <chrono>
#include <functional>
#include <numeric>
#include <optional>
#include <set>
#include <unordered_map>

namespace tinygui::ui {
enum class Variant { Standard, Primary, Quiet, Danger };
enum class Icon {
    None,
    Add,
    Remove,
    Close,
    Check,
    Search,
    Next,
    Down,
    Back,
    Menu,
    Grid,
    Chart,
    Folder,
    Home,
    More,
    Play,
    Star,
    Settings
};
enum class Mark { Check, Radio, Switch };
struct State {
    bool disabled = false, selected = false, error = false;
};
struct Hit {
    bool activated = false, hover = false, held = false, focused = false;
    float hot = 0;
};
struct MenuState {
    int cursor = 0, first = 0;
    Point anchor{};
};
struct Toast {
    std::string text;
    double start = 0;
    float seconds = 3;
};
struct Number {
    InputState edit;
    int last = 0;
    bool ready = false;
};
struct Clip {
    explicit Clip(Rect r) { pushClip(r.x, r.y, r.width, r.height); }
    Clip(const Clip &) = delete;
    ~Clip() { popClip(); }
};
struct Overlay {
    detail::InputScope input;
    Overlay(bool modal = false) : input(modal ? detail::InputLayer::Modal : detail::InputLayer::Popup) {
        detail::pushLayer(modal ? detail::Layer::Modal : detail::Layer::Popup);
    }
    ~Overlay() { detail::popLayer(); }
};
inline Rect inset(Rect r, float n) {
    return {r.x + n, r.y + n, std::max(0.f, r.width - 2 * n), std::max(0.f, r.height - 2 * n)};
}
inline WidgetId part(WidgetId id, size_t n) {
    return widgetId("part", std::rotl(id, 23) ^ (0x9e3779b97f4a7c15ull * (n + 1)));
}
using Names = std::span<const std::string_view>;
struct Kit {
    Theme theme = preset(Scheme::Light);
    LayoutDirection direction = LayoutDirection::LTR;
    double now = 0;
    struct Transition {
        Motion motion;
        double seen = 0;
    };
    std::unordered_map<WidgetId, Transition> transitions;
    double swept = 0;
    void begin(double time) {
        now = time;
        if (time - swept > 2) {
            std::erase_if(transitions, [&](auto &pair) { return now - pair.second.seen > 2; });
            swept = now;
        }
    }
    bool rtl() const { return direction == LayoutDirection::RTL; }
    Rect slice(Rect r, float x, float width) const {
        return {leadingX(r.x, r.width, x, width, direction), r.y, std::max(0.f, width), r.height};
    }
    Rect cell(Rect r, int index, int count, float gap = 0) const {
        float w = (r.width - gap * (count - 1)) / std::max(1, count);
        return slice(r, index * (w + gap), w);
    }
    void fill(Rect r, Color c, float radius = -1) const {
        if (r.width > 0 && r.height > 0)
            drawRoundedRect(r.x, r.y, r.width, r.height, radius < 0 ? theme.radius : radius,
                            fade(c, theme.opacity));
    }
    void outline(Rect r, Color c, float thickness = -1) const {
        if (r.width > 0 && r.height > 0)
            drawRoundedBorder(r.x, r.y, r.width, r.height, theme.radius,
                              thickness < 0 ? theme.border : thickness, fade(c, theme.opacity));
    }
    void text(Rect r, std::string_view str, Color color, FontStyle font, bool center = false) const {
        if (str.empty() || r.width <= 0 || r.height <= 0)
            return;
        Clip clip(r);
        alignedLabel(r.x, r.y, r.width, r.height, std::string(str).c_str(), font, fade(color, theme.opacity),
                     center  ? TextAlign::Center
                     : rtl() ? TextAlign::Right
                             : TextAlign::Left);
    }
    void caption(Rect r, std::string_view str) const { text(r, str, theme.muted, theme.small()); }
    void card(Rect r, bool raised = true) const {
        if (raised && theme.elevation > 0) {
            for (int i = 2; i > 0; --i) {
                float d = theme.elevation * i * .35f;
                auto shadow = inset(r, -d);
                shadow.y += d;
                fill(shadow, fade(theme.shadow, .4f), theme.radius + d);
            }
        }
        fill(r, theme.surface);
        outline(r, theme.line);
    }
    bool key(WidgetId id, int k) const {
        auto &router = ctx.inputRouter;
        return router.focus == id && router.permitted(router.layer, id) && router.takeKey(id, k);
    }
    int step(WidgetId id) const {
        return (int(key(id, GLFW_KEY_RIGHT)) - int(key(id, GLFW_KEY_LEFT))) * (rtl() ? -1 : 1) +
               int(key(id, GLFW_KEY_DOWN)) - int(key(id, GLFW_KEY_UP));
    }
    float animate(WidgetId id, bool target) {
        auto &v = transitions[id];
        v.seen = now;
        return v.motion.target(target, now, theme);
    }
    Hit interact(WidgetId id, Rect r, bool disabled = false, detail::InputEvent *event = nullptr) {
        auto &router = ctx.inputRouter;
        auto bounds = detail::clippedHit(r);
        if (disabled || !id || bounds.width <= 0 || bounds.height <= 0) {
            if (router.capture == id)
                router.capture = 0;
            if (router.focus == id)
                router.focus = 0;
            return {};
        }
        detail::registerWidget(id, r);
        bool clicked = detail::takePress(id, r, event, true);
        bool hover = detail::widgetHovered(id, r);
        return {clicked || detail::activationKey(id), hover, router.capture == id && ctx.mouseDown,
                router.focus == id && router.permitted(router.layer, id), animate(id, hover)};
    }
    bool showFocus(bool focused) const {
        return focused && (theme.highContrast || !ctx.inputRouter.pointerFocus);
    }
    void ring(Rect r, Hit hit, State s = {}) const {
        if (showFocus(hit.focused) || s.error)
            outline(inset(r, 1), s.error ? theme.error : theme.accent, std::max(2.f, theme.border));
    }
    static std::string_view iconName(Icon glyph){
    static constexpr std::string_view names[]={"Button","Add","Remove","Close","Check","Search","Next","Expand","Back","Menu","Grid","Chart","Folder","Home","More","Play","Favorite","Settings"};
    return names[unsigned(glyph)];
    }
    void icon(Rect r, Icon kind, Color c, float size = 18) const {
        if (kind == Icon::None)
            return;
        float u = std::min({size, r.width, r.height}) / 20;
        if (u <= 0)
            return;
        float x = r.x + r.width / 2 - 10 * u, y = r.y + r.height / 2 - 10 * u;
        c = fade(c, theme.opacity);
        auto line = [&](float a, float b, float d, float e) {
            drawLine(x + a * u, y + b * u, x + d * u, y + e * u, c, 1.8f * u);
        };
        auto path = [&](std::initializer_list<Point> points) {
            for (auto p = points.begin() + 1; p != points.end(); ++p)
                line(p[-1].x, p[-1].y, p->x, p->y);
        };
        switch (kind) {
        case Icon::Add:
            line(10, 3, 10, 17);
            [[fallthrough]];
        case Icon::Remove:
            line(3, 10, 17, 10);
            break;
        case Icon::Close:
            line(4, 4, 16, 16);
            line(16, 4, 4, 16);
            break;
        case Icon::Check:
            path({{2, 10}, {8, 16}, {18, 4}});
            break;
        case Icon::Next:
        case Icon::Back: {
            bool right = (kind == Icon::Next) != rtl();
            float a = right ? 7 : 13;
            line(a, 4, 20 - a, 10);
            line(20 - a, 10, a, 16);
            break;
        }
        case Icon::Down:
            path({{4, 7}, {10, 13}, {16, 7}});
            break;
        case Icon::Menu:
            for (int i : {4, 10, 16})
                line(2, i, 18, i);
            break;
        case Icon::More:
            for (int i : {4, 10, 16})
                drawCircle(x + i * u, y + 10 * u, 1.6f * u, c);
            break;
        case Icon::Grid:
            for (int i : {2, 11})
                for (int j : {2, 11})
                    drawRoundedRect(x + i * u, y + j * u, 7 * u, 7 * u, u, c);
            break;
        case Icon::Chart:
            line(4, 18, 4, 10);
            line(10, 18, 10, 2);
            line(16, 18, 16, 6);
            break;
        case Icon::Folder:
            path({{2, 16}, {2, 4}, {8, 4}, {10, 7}, {18, 7}, {18, 16}, {2, 16}});
            break;
        case Icon::Home:
            path({{2, 10}, {10, 2}, {18, 10}, {17, 10}, {17, 18}, {3, 18}, {3, 10}, {2, 10}});
            break;
        case Icon::Play:
            drawTriangle({x + 5 * u, y + 2 * u}, {x + 18 * u, y + 10 * u}, {x + 5 * u, y + 18 * u}, c);
            break;
        case Icon::Star:
            path({{10, 1},
                  {13, 7},
                  {19, 8},
                  {14, 12},
                  {16, 18},
                  {10, 15},
                  {4, 18},
                  {6, 12},
                  {1, 8},
                  {7, 7},
                  {10, 1}});
            break;
        case Icon::Settings:
        case Icon::Search:
            drawRoundedBorder(x + 2 * u, y + 2 * u, 12 * u, 12 * u, 6 * u, 1.8f * u, c);
            if (kind == Icon::Search)
                line(12, 12, 18, 18);
            else
                drawCircle(x + 8 * u, y + 8 * u, 2 * u, c);
            break;
        default:
            break;
        }
    }
#include "detail/charts.inl"
#include "detail/controls.inl"
#include "detail/data.inl"
#include "detail/navigation.inl"
};
} // namespace tinygui::ui
