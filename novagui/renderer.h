#pragma once

#include <cstddef>
#include <memory>
#include <span>

namespace tinygui {
struct Color {
    float r, g, b, a;
    constexpr Color(float red = 1, float green = 1, float blue = 1, float alpha = 1)
        : r(red), g(green), b(blue), a(alpha) {}
    void apply() const;
};

struct Point { float x, y; };
struct Rect { float x, y, width, height; };
enum class RendererBackend { Automatic, Core, Legacy };

struct RendererStats {
    std::size_t submissions = 0, drawCalls = 0, vertices = 0, triangles = 0, uploadedBytes = 0;
    double recordingMs = 0, submissionMs = 0, gpuMs = -1;
};

namespace detail { struct TextureStorage; }
using Texture = std::shared_ptr<detail::TextureStorage>;

RendererBackend rendererBackend();
RendererStats rendererStats();
void setGpuProfiling(bool enabled);

// RGBA8 pixels in top-to-bottom row order. Textures belong to the active renderer.
Texture createTexture(int width, int height, std::span<const unsigned char> pixels);
bool textureValid(const Texture& texture);

void drawRoundedRect(float x, float y, float w, float h, float radius, const Color& color);
void drawRoundedBorder(float x, float y, float w, float h, float radius, float thickness, const Color& color);
void drawTriangle(Point a, Point b, Point c, const Color& color);
void drawCircle(float x, float y, float radius, const Color& color);
void drawGradientRect(float x, float y, float w, float h, const Color& top, const Color& bottom);
void drawTexturedRect(float x, float y, float w, float h, const Texture& texture, const Color& tint = {});
void pushClip(float x, float y, float width, float height);
void popClip();
}
