#include "design.h"
#include <charconv>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
namespace tinygui::ui {
Scheme systemScheme();
namespace {
template<class T>
std::from_chars_result parseNumber(std::string_view s, T &value) {
    auto first = s.data(), last = first + s.size();
    if constexpr (requires { std::from_chars(first, last, value); }) {
        return std::from_chars(first, last, value);
    } else {
        // Older libc++ deletes the floating-point overload. Keep JSON locale-independent.
        auto token = s.substr(0, s.find_first_not_of("0123456789.eE+-"));
        std::istringstream input{std::string(token)};
        input.imbue(std::locale::classic());
        if (!(input >> value) || !input.eof() ||
            (value == 0 && token.substr(0, token.find_first_of("eE")).find_first_of("123456789") != token.npos))
            return {first, std::errc::invalid_argument};
        return {first + token.size(), {}};
    }
}
Color hex(unsigned n) {
    return {((n >> 16) & 255) / 255.f, ((n >> 8) & 255) / 255.f, (n & 255) / 255.f};
}
std::map<std::string, float *> properties(Theme &t) {
    std::map<std::string, float *> m = {{"spacing", &t.spacing},   {"padding", &t.padding},
                                        {"radius", &t.radius},     {"border", &t.border},
                                        {"opacity", &t.opacity},   {"elevation", &t.elevation},
                                        {"duration", &t.duration}, {"body", &t.body},
                                        {"caption", &t.caption},   {"title", &t.title}};
    auto color = [&](std::string name, Color &c) {
        m[name + ".r"] = &c.r;
        m[name + ".g"] = &c.g;
        m[name + ".b"] = &c.b;
        m[name + ".a"] = &c.a;
    };
    color("canvas", t.canvas);
    color("surface", t.surface);
    color("control", t.control);
    color("ink", t.ink);
    color("muted", t.muted);
    color("line", t.line);
    color("accent", t.accent);
    color("onAccent", t.onAccent);
    color("error", t.error);
    color("success", t.success);
    color("shadow", t.shadow);
    return m;
}
} // namespace
void Theme::setAccent(Color c) {
    accent = c;
    auto linear = [](float x) { return x <= .04045f ? x / 12.92f : std::pow((x + .055f) / 1.055f, 2.4f); };
    onAccent = hex(.2126 * linear(c.r) + .7152 * linear(c.g) + .0722 * linear(c.b) > .179 ? 0 : 0xffffff);
}
Theme preset(Scheme s) {
    if (s == Scheme::System)
        s = systemScheme();
    Theme t;
    if (s == Scheme::HighContrast) {
        t.canvas = t.surface = t.control = t.onAccent = hex(0);
        t.ink = t.line = t.muted = hex(0xffffff);
        t.accent = hex(0xffff00);
        t.success = hex(0x00ffbb);
        t.error = hex(0xff9393);
        t.border = 2;
        t.elevation = 0;
        t.highContrast = true;
        t.reducedMotion = true;
    } else if (s == Scheme::Dark) {
        t.canvas = hex(0x11151c);
        t.surface = hex(0x1b212b);
        t.control = hex(0x28303d);
        t.line = hex(0x394454);
        t.ink = hex(0xf5f7fa);
        t.muted = hex(0xaebcd0);
        t.accent = hex(0x83caff);
        t.onAccent = hex(0x06233b);
        t.error = hex(0xff9797);
        t.success = hex(0x62dcba);
    } else {
        t.canvas = hex(0xf2f5fa);
        t.surface = hex(0xffffff);
        t.control = hex(0xeaf0f8);
        t.line = hex(0xd1dae6);
        t.ink = hex(0x14243b);
        t.muted = hex(0x50637c);
        t.accent = hex(0x0065bd);
        t.onAccent = hex(0xffffff);
        t.error = hex(0xb62b42);
        t.success = hex(0x007660);
    }
    t.shadow = {0, 0, 0, .12f};
    return t;
}
std::string exportTheme(Theme t) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(9) << "{\n  \"reducedMotion\": " << int(t.reducedMotion)
        << ",\n  \"highContrast\": " << int(t.highContrast);
    for (auto &[key, value] : properties(t))
        out << ",\n  \"" << key << "\": " << *value;
    return out.str() + "\n}\n";
}
// Strict flat numeric JSON schema. Apply partial themes atomically.
bool importTheme(std::string_view s, Theme &theme) {
    Theme t = theme;
    auto fields = properties(t);
    float contrast = t.highContrast;
    fields["highContrast"] = &contrast;
    float reduced = t.reducedMotion;
    fields["reducedMotion"] = &reduced;
    std::set<std::string> seen;
    auto ws = [&] { s.remove_prefix(std::min(s.size(), s.find_first_not_of(" \t\r\n"))); };
    auto take = [&](char c) {
        ws();
        if (!s.starts_with(c))
            return false;
        s.remove_prefix(1);
        return true;
    };
    if (!take('{'))
        return false;
    do {
        if (!take('"'))
            return false;
        auto end = s.find('"');
        if (end == s.npos)
            return false;
        std::string key(s.substr(0, end));
        s.remove_prefix(end + 1);
        if (!fields.contains(key) || !seen.insert(key).second || !take(':'))
            return false;
        ws();
        if (s.empty() || s.front() < '0' || s.front() > '9' ||
            (s.size() > 1 && s.front() == '0' && s[1] >= '0' && s[1] <= '9'))
            return false;
        float v;
        auto [ptr, err] = parseNumber(s, v);
        auto token = s.substr(0, ptr - s.data());
        if (token.find(".e") != s.npos || token.find(".E") != s.npos)
            return false;
        if (err != std::errc{} || ptr == s.data() || ptr[-1] == '.' || !std::isfinite(v) || v > 128 ||
            ((key.find('.') != key.npos || key == "opacity") && v > 1))
            return false;
        s.remove_prefix(ptr - s.data());
        *fields[key] = v;
    } while (take(','));
    if (!take('}'))
        return false;
    ws();
    if ((contrast != 0 && contrast != 1) || !s.empty() || (reduced != 0 && reduced != 1) || t.body < 1 || t.title < 1 || t.caption < 1)
        return false;
    t.highContrast = contrast != 0;
    t.reducedMotion = reduced != 0;
    theme = t;
    return true;
}
} // namespace tinygui::ui
