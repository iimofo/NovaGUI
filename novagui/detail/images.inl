// ==================== Image System ====================
// Image loading function declarations (implementations after widgets)
inline bool loadImageFromData(const char* name, unsigned char* pixels, int width, int height) {
    ImageData& img = ctx.imageCache[name];
    if (img.loaded) return true;
    
    glGenTextures(1, &img.textureID);
    glBindTexture(GL_TEXTURE_2D, img.textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    img.width = width; img.height = height; img.loaded = true;
    return true;
}

inline bool createTestImage(const char* name, int size = 64) {
    unsigned char* pixels = new unsigned char[size * size * 4];
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            int idx = (y * size + x) * 4;
            bool checker = ((x / 8) + (y / 8)) % 2 == 0;
            pixels[idx + 0] = checker ? 255 : 100;
            pixels[idx + 1] = checker ? 100 : 255;
            pixels[idx + 2] = 100;
            pixels[idx + 3] = 255;
        }
    }
    bool result = loadImageFromData(name, pixels, size, size);
    delete[] pixels;
    return result;
}

// Load image from file (PNG, JPG, BMP, TGA, etc.)
inline bool loadImageFromFile(const char* name, const char* filepath) {
    int width, height, channels;
    unsigned char* pixels = stbi_load(filepath, &width, &height, &channels, 4); // Force RGBA
    
    if (!pixels) {
        printf("Failed to load image: %s\n", filepath);
        return false;
    }
    
    bool result = loadImageFromData(name, pixels, width, height);
    stbi_image_free(pixels);
    
    if (result) {
        printf("Successfully loaded image: %s (%dx%d)\n", filepath, width, height);
    }
    
    return result;
}

// Image system implementations
inline void image(float x, float y, float w, float h, const char* name) {
    auto it = ctx.imageCache.find(name);
    if (it == ctx.imageCache.end() || !it->second.loaded) {
        drawRect(x, y, w, h, COLOR_DARK_GRAY);
        drawRectOutline(x, y, w, h, COLOR_RED, 2.0f);
        alignedLabel(x, y, w, h, "IMG?", CAPTION_FONT, COLOR_RED);
        return;
    }
    
    ImageData& img = it->second;
    
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, img.textureID);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(x, y);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(x + w, y);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(x + w, y + h);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(x, y + h);
    glEnd();
    
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
}
