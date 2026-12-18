#pragma once

#include "novagui/renderer.h"

#include <cstdint>
#include <vector>

namespace tinygui::detail {
enum class TextureFormat { Rgba, Coverage };
enum class Layer { Content, Popup, Menu, Modal };

struct Vertex {
    Point position, uv;
    Color color;
    float material = 0;
};

struct DrawCommand {
    std::size_t firstIndex, indexCount;
    Texture texture;
    Rect clip;
};

struct DrawList {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<DrawCommand> commands;
};

struct FrameSize { float width, height; int pixelWidth, pixelHeight; };

bool initializeRenderer(RendererBackend backend);
void shutdownRenderer();
void beginDrawing(FrameSize size, Color background);
void submitDrawing();
void pushLayer(Layer layer);
void popLayer();
Rect currentClip();

Texture makeTexture(int width, int height, TextureFormat format, const unsigned char* data);
bool updateTexture(const Texture& texture, int x, int y, int width, int height, const unsigned char* data);
unsigned nativeTextureId(const Texture& texture);
void texturedQuad(Rect rect, const Texture& texture, Rect uv, Color tint);
// Adjacent triangles share edges without an antialiasing fringe.
void meshTriangle(Point a, Point b, Point c, Color color);
void solidRect(Rect rect, Color color);
void strokeLine(Point start, Point end, float width, Color color);
}
