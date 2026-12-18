#pragma once

#include "draw_list.h"
#include <array>

namespace tinygui::detail {
using DrawLayers = std::array<DrawList, 4>;

struct TextureStorage {
    unsigned id = 0;
    int width = 0, height = 0;
    TextureFormat format = TextureFormat::Rgba;
    virtual ~TextureStorage() = default;
};

class RenderDevice {
public:
    virtual ~RenderDevice() = default;
    virtual Texture allocate(int width, int height, TextureFormat format, const unsigned char* data) = 0;
    virtual bool update(const Texture& texture, int x, int y, int width, int height,
        const unsigned char* pixels) = 0;
    virtual void submit(const DrawLayers& layers, FrameSize size, Color background,
        bool profile, RendererStats& stats) = 0;
};

std::unique_ptr<RenderDevice> createOpenGlDevice(RendererBackend backend);
void applyLegacyColor(const Color& color);
}
