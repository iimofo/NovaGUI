#include "detail/render_device.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <numbers>

namespace tinygui {
namespace {
using namespace detail;
using Clock = std::chrono::steady_clock;

struct Scope { Layer layer; Rect clip; bool layerBoundary; };

struct Renderer {
    std::unique_ptr<RenderDevice> device;
    DrawLayers layers;
    std::vector<Scope> scopes;
    RendererBackend backend = RendererBackend::Automatic;
    RendererStats stats;
    FrameSize size{};
    Color background;
    Rect viewport{};
    Clock::time_point start;
    bool profiling = false;
    bool recording = false;
};

Renderer renderer;

bool hasArea(Rect r) { return r.width > 0 && r.height > 0; }

Rect intersect(Rect a, Rect b) {
    const float x = std::max(a.x, b.x), y = std::max(a.y, b.y);
    return {x, y, std::max(0.0f, std::min(a.x + a.width, b.x + b.width) - x),
        std::max(0.0f, std::min(a.y + a.height, b.y + b.height) - y)};
}

bool sameClip(Rect a, Rect b) {
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

DrawList* record(const Texture& texture, std::size_t count) {
    if (!renderer.recording || !hasArea(renderer.scopes.back().clip)) return nullptr;
    const auto& scope = renderer.scopes.back();
    auto& list = renderer.layers[static_cast<int>(scope.layer)];
    if (!list.commands.empty() && list.commands.back().texture == texture
        && sameClip(list.commands.back().clip, scope.clip)) {
        list.commands.back().indexCount += count;
    } else {
        list.commands.push_back({list.indices.size(), count, texture, scope.clip});
    }
    ++renderer.stats.submissions;
    return &list;
}

float feather() {
    return 0.5f * std::max(renderer.size.width / std::max(renderer.size.pixelWidth, 1),
        renderer.size.height / std::max(renderer.size.pixelHeight, 1));
}

Point operator+(Point a, Point b) { return {a.x + b.x, a.y + b.y}; }
Point operator-(Point a, Point b) { return {a.x - b.x, a.y - b.y}; }
Point operator*(Point p, float f) { return {p.x * f, p.y * f}; }
float dot(Point a, Point b) { return a.x * b.x + a.y * b.y; }
Point normal(Point p) {
    const float length = std::hypot(p.x, p.y);
    return length > 0 ? Point{p.y / length, -p.x / length} : Point{};
}

Point join(std::span<const Point> points, std::size_t i, float direction) {
    const auto n = points.size();
    const Point a = normal(points[i] - points[(i + n - 1) % n]);
    const Point b = normal(points[(i + 1) % n] - points[i]);
    return (a + b) * (direction / std::max(1.0f + dot(a, b), 0.25f));
}

void ringIndices(DrawList& list, std::uint32_t first, std::uint32_t n) {
    for (std::uint32_t i = 0; i < n; ++i) {
        const auto next = (i + 1) % n;
        list.indices.insert(list.indices.end(), {first + i, first + next, first + n + next,
            first + i, first + n + next, first + n + i});
    }
}

Color mix(Color a, Color b, float t) {
    return {std::lerp(a.r, b.r, t), std::lerp(a.g, b.g, t),
        std::lerp(a.b, b.b, t), std::lerp(a.a, b.a, t)};
}

void convex(std::span<const Point> points, Color top, Color bottom, float y, float h) {
    const auto n = static_cast<std::uint32_t>(points.size());
    float area = 0;
    for (std::uint32_t i = 1; i + 1 < n; ++i) {
        const auto a = points[i] - points[0], b = points[i + 1] - points[0];
        area += a.x * b.y - a.y * b.x;
    }
    if (area == 0 || !std::isfinite(area)) return;
    auto* list = record({}, (n - 2) * 3 + n * 6);
    if (!list) return;
    const auto base = static_cast<std::uint32_t>(list->vertices.size());
    // Bound the inward feather for thin shapes so the opaque contour cannot invert.
    Point min = points[0], max = points[0];
    for (const auto p : points) {
        min.x = std::min(min.x, p.x); min.y = std::min(min.y, p.y);
        max.x = std::max(max.x, p.x); max.y = std::max(max.y, p.y);
    }
    const float f = feather();
    const float inset = std::min(f, std::min(max.x - min.x, max.y - min.y) * 0.2f);
    for (int edge = 0; edge < 2; ++edge) {
        for (std::uint32_t i = 0; i < n; ++i) {
            const auto v = points[i];
            const auto offset = join(points, i, area > 0 ? 1.0f : -1.0f);
            auto color = mix(top, bottom, h > 0 ? std::clamp((v.y - y) / h, 0.0f, 1.0f) : 0.0f);
            if (edge) color.a = 0;
            list->vertices.push_back({v + offset * (edge ? f : -inset), {}, color});
        }
    }
    for (std::uint32_t i = 1; i + 1 < n; ++i)
        list->indices.insert(list->indices.end(), {base, base + i, base + i + 1});
    ringIndices(*list, base, n);
}

using Contour = std::array<Point, 128>;

std::span<const Point> roundedContour(Contour& points, Rect r, float radius, int arcSteps) {
    if (!arcSteps) {
        points[0] = {r.x, r.y}; points[1] = {r.x + r.width, r.y};
        points[2] = {r.x + r.width, r.y + r.height}; points[3] = {r.x, r.y + r.height};
        return {points.data(), 4};
    }
    const Point centers[] = {{r.x + r.width - radius, r.y + radius},
        {r.x + r.width - radius, r.y + r.height - radius},
        {r.x + radius, r.y + r.height - radius}, {r.x + radius, r.y + radius}};
    std::size_t n = 0;
    for (int corner = 0; corner < 4; ++corner) {
        for (int step = 0; step <= arcSteps; ++step) {
            const float angle = (corner - 1 + static_cast<float>(step) / arcSteps)
                * (std::numbers::pi_v<float> * 0.5f);
            points[n++] = centers[corner] + Point{std::cos(angle), std::sin(angle)} * radius;
        }
    }
    return {points.data(), n};
}
}

RendererBackend rendererBackend() { return renderer.backend; }
RendererStats rendererStats() { return renderer.stats; }
void setGpuProfiling(bool enabled) { renderer.profiling = enabled; }
void Color::apply() const { if (rendererBackend() == RendererBackend::Legacy) applyLegacyColor(*this); }

Texture createTexture(int width, int height, std::span<const unsigned char> pixels) {
    if (width <= 0 || height <= 0 || pixels.size() / 4 / static_cast<unsigned>(width)
        < static_cast<unsigned>(height)) return {};
    return makeTexture(width, height, TextureFormat::Rgba, pixels.data());
}

bool textureValid(const Texture& texture) { return texture && texture->id != 0; }
void drawTexturedRect(float x, float y, float w, float h, const Texture& texture, const Color& tint) {
    if (textureValid(texture)) texturedQuad({x, y, w, h}, texture, {0, 0, 1, 1}, tint);
}

void drawRoundedRect(float x, float y, float w, float h, float radius, const Color& color) {
    if (w <= 0 || h <= 0) return;
    Contour points;
    radius = std::clamp(radius, 0.0f, std::min(w, h) * 0.5f);
    convex(roundedContour(points, {x, y, w, h}, radius, radius > 0 ? 8 : 0), color, color, 0, 0);
}

void drawRoundedBorder(float x, float y, float w, float h, float radius, float thickness, const Color& color) {
    if (w <= 0 || h <= 0 || thickness <= 0) return;
    if (thickness * 2 >= std::min(w, h)) {
        drawRoundedRect(x, y, w, h, radius, color);
        return;
    }
    radius = std::clamp(radius, 0.0f, std::min(w, h) * 0.5f);
    Contour out, in;
    const int steps = radius > 0 ? 8 : 0;
    const auto outer = roundedContour(out, {x, y, w, h}, radius, steps);
    const auto inner = roundedContour(in, {x + thickness, y + thickness, w - thickness * 2,
        h - thickness * 2}, std::max(0.0f, radius - thickness), steps);
    const auto n = static_cast<std::uint32_t>(outer.size());
    auto* list = record({}, n * 18);
    if (!list) return;
    const auto base = static_cast<std::uint32_t>(list->vertices.size());
    const float f = std::min(thickness * 0.25f, feather());
    for (int edge = 0; edge < 4; ++edge) {
        Color tint = color;
        if (edge == 0 || edge == 3) tint.a = 0;
        for (std::uint32_t i = 0; i < n; ++i) {
            const auto p = edge < 2 ? outer[i] : inner[i];
            const auto offset = join(outer, i, 1);
            list->vertices.push_back({p + offset * ((edge == 0 || edge == 2) ? f : -f), {}, tint});
        }
    }
    for (std::uint32_t edge = 0; edge < 3; ++edge) ringIndices(*list, base + edge * n, n);
}

void drawTriangle(Point a, Point b, Point c, const Color& color) {
    const std::array points{a, b, c};
    convex(points, color, color, 0, 0);
}

void drawCircle(float x, float y, float radius, const Color& color) {
    if (!(radius > 0) || !std::isfinite(radius)) return;
    Contour points;
    const auto count = static_cast<int>(std::clamp(std::ceil(std::sqrt(radius / std::max(feather(), 0.01f)) * 5),
        16.0f, static_cast<float>(points.size())));
    for (int i = 0; i < count; ++i) {
        const float t = 2 * std::numbers::pi_v<float> * i / count;
        points[i] = {x + std::cos(t) * radius, y + std::sin(t) * radius};
    }
    convex({points.data(), static_cast<std::size_t>(count)}, color, color, 0, 0);
}

void drawGradientRect(float x, float y, float w, float h, const Color& top, const Color& bottom) {
    if (w <= 0 || h <= 0) return;
    Contour points;
    convex(roundedContour(points, {x, y, w, h}, 0, 0), top, bottom, y, h);
}

void pushClip(float x, float y, float w, float h) {
    if (!renderer.recording) return;
    const auto scope = renderer.scopes.back();
    renderer.scopes.push_back({scope.layer, intersect(scope.clip, {x, y, w, h}), false});
}

void popClip() {
    if (renderer.recording && !renderer.scopes.back().layerBoundary) renderer.scopes.pop_back();
}

namespace detail {
bool initializeRenderer(RendererBackend backend) {
    renderer.device = createOpenGlDevice(backend);
    if (!renderer.device) return false;
    renderer.backend = backend;
    return true;
}

void shutdownRenderer() {
    renderer.layers = {};
    renderer.scopes.clear();
    renderer.recording = false;
    renderer.device.reset();
    renderer.backend = RendererBackend::Automatic;
    renderer.stats = {};
}

void beginDrawing(FrameSize size, Color background) {
    if (!renderer.device) return;
    for (auto& list : renderer.layers) {
        list.commands.clear();
        list.vertices.clear();
        list.indices.clear();
    }
    renderer.size = size;
    renderer.background = background;
    renderer.viewport = {0, 0, size.width, size.height};
    renderer.scopes.clear();
    renderer.scopes.push_back({Layer::Content, renderer.viewport, true});
    renderer.stats = {};
    renderer.start = Clock::now();
    renderer.recording = true;
}

void submitDrawing() {
    if (!renderer.recording) return;
    renderer.recording = false;
    const auto submission = Clock::now();
    renderer.stats.recordingMs = std::chrono::duration<double, std::milli>(submission - renderer.start).count();
    if (renderer.size.pixelWidth > 0 && renderer.size.pixelHeight > 0
        && renderer.size.width > 0 && renderer.size.height > 0) {
        renderer.device->submit(renderer.layers, renderer.size, renderer.background,
            renderer.profiling, renderer.stats);
    }
    renderer.stats.submissionMs = std::chrono::duration<double, std::milli>(Clock::now() - submission).count();
}

void pushLayer(Layer layer) {
    if (renderer.recording) renderer.scopes.push_back({layer, renderer.viewport, true});
}

void popLayer() {
    if (!renderer.recording) return;
    while (!renderer.scopes.back().layerBoundary) renderer.scopes.pop_back();
    if (renderer.scopes.size() > 1) renderer.scopes.pop_back();
}

Rect currentClip() { return renderer.recording ? renderer.scopes.back().clip : Rect{}; }

Texture makeTexture(int width, int height, TextureFormat format, const unsigned char* data) {
    return renderer.device && width > 0 && height > 0 ? renderer.device->allocate(width, height, format, data)
        : Texture{};
}

bool updateTexture(const Texture& texture, int x, int y, int width, int height, const unsigned char* data) {
    return renderer.device && textureValid(texture) && data && x >= 0 && y >= 0 && width > 0 && height > 0
        && width <= texture->width - x && height <= texture->height - y
        && renderer.device->update(texture, x, y, width, height, data);
}

unsigned nativeTextureId(const Texture& texture) { return textureValid(texture) ? texture->id : 0; }

void texturedQuad(Rect rect, const Texture& texture, Rect uv, Color tint) {
    if (!hasArea(rect) || !textureValid(texture)) return;
    auto* list = record(texture, 6);
    if (!list) return;
    const auto base = static_cast<std::uint32_t>(list->vertices.size());
    const float right = rect.x + rect.width, bottom = rect.y + rect.height;
    const float u1 = uv.x + uv.width, v1 = uv.y + uv.height;
    const float material = texture->format == TextureFormat::Rgba ? 1.0f : 2.0f;
    list->vertices.insert(list->vertices.end(), {{{rect.x, rect.y}, {uv.x, uv.y}, tint, material},
        {{right, rect.y}, {u1, uv.y}, tint, material}, {{right, bottom}, {u1, v1}, tint, material},
        {{rect.x, bottom}, {uv.x, v1}, tint, material}});
    list->indices.insert(list->indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
}

void meshTriangle(Point a, Point b, Point c, Color color) {
    if (auto* list = record({}, 3)) {
        for (auto point : {a, b, c}) {
            list->indices.push_back(static_cast<std::uint32_t>(list->vertices.size()));
            list->vertices.push_back({point, {}, color});
        }
    }
}

void solidRect(Rect rect, Color color) {
    drawGradientRect(rect.x, rect.y, rect.width, rect.height, color, color);
}

void strokeLine(Point start, Point end, float width, Color color) {
    if (!(width > 0)) return;
    if (start.x == end.x && start.y == end.y) {
        drawCircle(start.x, start.y, width * 0.5f, color);
        return;
    }
    const auto offset = normal(end - start) * (width * 0.5f);
    const std::array points{start + offset, end + offset, end - offset, start - offset};
    convex(points, color, color, 0, 0);
}
}
}
