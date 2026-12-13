// Image files and the font atlas share the renderer's texture lifetime.
inline bool loadImageFromData(const char* name, unsigned char* pixels, int width, int height) {
    if (!name || !pixels || width <= 0 || height <= 0) return false;
    const auto found = ctx.imageCache.find(name);
    if (found != ctx.imageCache.end() && found->second.loaded) return true;
    auto texture = detail::makeTexture(width, height, detail::TextureFormat::Rgba, pixels);
    if (!texture) return false;
    auto& img = ctx.imageCache[name];
    img.textureID = detail::nativeTextureId(texture);
    img.width = width;
    img.height = height;
    img.loaded = true;
    img.texture = std::move(texture);
    return true;
}

inline bool createTestImage(const char* name, int size = 64) {
    if (size <= 0 || size > 4096) return false;
    std::vector<unsigned char> pixels(static_cast<std::size_t>(size) * size * 4);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const auto index = (static_cast<std::size_t>(y) * size + x) * 4;
            const bool bright = ((x / 8) + (y / 8)) % 2 == 0;
            pixels[index] = bright ? 255 : 100;
            pixels[index + 1] = bright ? 100 : 255;
            pixels[index + 2] = 100;
            pixels[index + 3] = 255;
        }
    }
    return loadImageFromData(name, pixels.data(), size, size);
}

inline bool loadImageFromFile(const char* name, const char* filepath) {
    if (!name || !filepath) return false;
    int width, height, channels;
    std::unique_ptr<unsigned char, decltype(&stbi_image_free)> pixels(
        stbi_load(filepath, &width, &height, &channels, 4), stbi_image_free);
    if (!pixels) {
        std::printf("Failed to load image: %s\n", filepath);
        return false;
    }
    if (!loadImageFromData(name, pixels.get(), width, height)) return false;
    std::printf("Successfully loaded image: %s (%dx%d)\n", filepath, width, height);
    return true;
}

inline void image(float x, float y, float w, float h, const char* name) {
    const auto it = name ? ctx.imageCache.find(name) : ctx.imageCache.end();
    if (it == ctx.imageCache.end() || !textureValid(it->second.texture)) {
        drawRect(x, y, w, h, COLOR_DARK_GRAY);
        drawRectOutline(x, y, w, h, COLOR_RED, 2.0f);
        alignedLabel(x, y, w, h, "IMG?", CAPTION_FONT, COLOR_RED);
        return;
    }
    drawTexturedRect(x, y, w, h, it->second.texture);
}
