inline int standardMenuDropdowns();
inline void drawModalDialog();

namespace detail {
inline void windowCoordinateScale(float& x, float& y) {
    x = y = 1;
    if (!ctx.window) return;
    const int platform = glfwGetPlatform();
    if (platform == GLFW_PLATFORM_WIN32 || platform == GLFW_PLATFORM_X11) {
        glfwGetWindowContentScale(ctx.window, &x, &y);
        x = std::max(x, 0.25f);
        y = std::max(y, 0.25f);
    }
}

inline void logicalWindowSize(float& width, float& height) {
    int w, h;
    glfwGetWindowSize(ctx.window, &w, &h);
    float x, y;
    windowCoordinateScale(x, y);
    width = w / x;
    height = h / y;
}

inline void updateWindowSizeLimits(float x, float y) {
    if (ctx.windowScaleX == x && ctx.windowScaleY == y) return;
    ctx.windowScaleX = x;
    ctx.windowScaleY = y;
    glfwSetWindowSizeLimits(ctx.window, static_cast<int>(std::lround(800 * x)),
        static_cast<int>(std::lround(600 * y)), GLFW_DONT_CARE, GLFW_DONT_CARE);
}
}

// ==================== Initialization ====================
inline bool init(int w, int h, const char* title) {
    if (ctx.window) return false;
    if (!glfwInit()) return false;
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
    ctx.window = glfwCreateWindow(w, h, title, NULL, NULL);
    if (!ctx.window) {
        glfwTerminate();
        return false;
    }
    
    // Set minimum window size to 800x600
    float scaleX, scaleY;
    detail::windowCoordinateScale(scaleX, scaleY);
    detail::updateWindowSizeLimits(scaleX, scaleY);
    
    glfwMakeContextCurrent(ctx.window);

    ctx.mouseX = ctx.mouseY = 0;
    ctx.mouseDown = ctx.mousePressed = false;
    ctx.activeInput = nullptr;
    
    // Initialize layout
    ctx.layoutX = ctx.layoutY = 0;
    ctx.layoutSpacing = 8.0f;
    ctx.layoutVertical = true;
    
    // Initialize menu system
    ctx.menuBarVisible = true;
    ctx.activeMenu = -1;
    ctx.hoveredMenu = -1;
    ctx.menuBarHeight = 25.0f;
    ctx.pendingMenuResult = -1;

    return true;
}

// The single-window API owns GLFW. Call from the same thread as init().
inline void shutdown() {
    if (!ctx.window) return;
    glfwMakeContextCurrent(ctx.window);
    detail::releaseFontAtlas();
    // GLFW destroys the window and its GL context, which releases its textures.
    glfwTerminate();
    ctx = Context{};
}

inline bool windowShouldClose() { return !ctx.window || glfwWindowShouldClose(ctx.window); }

// ==================== Event Handling ====================
inline void pollEvents() {
    ctx.mousePressed = false;
    glfwPollEvents();

    double x, y;
    glfwGetCursorPos(ctx.window, &x, &y);
    float scaleX, scaleY;
    detail::windowCoordinateScale(scaleX, scaleY);
    detail::updateWindowSizeLimits(scaleX, scaleY);
    ctx.mouseX = static_cast<float>(x / scaleX);
    ctx.mouseY = static_cast<float>(y / scaleY);

    bool down = glfwGetMouseButton(ctx.window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    ctx.mousePressed = down && !ctx.mouseDown;
    ctx.mouseDown = down;
}

// ==================== Frame Rendering ====================
inline void beginFrame() {
    // Use framebuffer size for viewport (pixels)
    int fbW, fbH;
    glfwGetFramebufferSize(ctx.window, &fbW, &fbH);
    glViewport(0, 0, fbW, fbH);
    glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Use window size for 2D coordinates (logical units)
    float w, h;
    detail::logicalWindowSize(w, h);
    if (w > 0 && h > 0 && fbW > 0 && fbH > 0) detail::setFontDensity(fbW / w, fbH / h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Top-left origin, Y down
    glOrtho(0, std::max(w, 1.0f), std::max(h, 1.0f), 0, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Get the menu result from the last frame
inline int getMenuResult() {
    int result = ctx.pendingMenuResult;
    ctx.pendingMenuResult = -1; // Clear after reading
    return result;
}

inline void endFrame() { 
    // Automatically draw dropdown menus at the end of frame
    ctx.pendingMenuResult = standardMenuDropdowns();
    
    // Draw modal dialogs on top of everything
    drawModalDialog();
    
    glfwSwapBuffers(ctx.window); 
}
