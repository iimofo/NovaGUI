#include "tinygui.h"
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace tinygui {
bool loadImageFromFile(const char* name, const char* filepath) {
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
} // namespace tinygui
