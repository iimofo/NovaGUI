namespace sem { inline void begin(); }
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
inline bool init(int w, int h, const char* title, RendererBackend backend) {
    if (ctx.window) return false;
    if (!glfwInit()) return false;
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
    auto open = [&](RendererBackend requested) {
        const bool core = requested == RendererBackend::Core;
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, core ? 3 : 2);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, core ? 3 : 1);
        glfwWindowHint(GLFW_OPENGL_PROFILE, core ? GLFW_OPENGL_CORE_PROFILE : GLFW_OPENGL_ANY_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, core ? GLFW_TRUE : GLFW_FALSE);
        ctx.window = glfwCreateWindow(w, h, title, nullptr, nullptr);
        if (ctx.window) {
            glfwMakeContextCurrent(ctx.window);
            if (detail::initializeRenderer(requested)) return;
            glfwDestroyWindow(ctx.window);
            ctx.window = nullptr;
        }
    };
    if (backend == RendererBackend::Automatic) {
        open(RendererBackend::Core);
        if (!ctx.window) open(RendererBackend::Legacy);
    } else {
        open(backend);
    }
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
    ctx.inputRouter = {};
    detail::bindClipboardWindow(ctx.window);
    glfwSetCharCallback(ctx.window, [](GLFWwindow*, unsigned int codepoint) { onChar(codepoint); });
    glfwSetKeyCallback(ctx.window, [](GLFWwindow*, int key, int scan, int action, int mods) {
        onKey(key, scan, action, mods);
    });
    glfwSetMouseButtonCallback(ctx.window, [](GLFWwindow* window, int button, int action, int mods) {
        const bool context = button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS;
        if (button != GLFW_MOUSE_BUTTON_LEFT && !context) return;
        double x, y;
        glfwGetCursorPos(window, &x, &y);
        float scaleX, scaleY;
        detail::windowCoordinateScale(scaleX, scaleY);
        ctx.inputRouter.pending.push_back({context ? detail::EventKind::Context : action == GLFW_PRESS ? detail::EventKind::Press
            : detail::EventKind::Release, 0, mods,
            static_cast<float>(x / scaleX), static_cast<float>(y / scaleY), glfwGetTime()});
    });
    glfwSetScrollCallback(ctx.window, [](GLFWwindow* window, double dx, double dy) {
        double x, y;
        glfwGetCursorPos(window, &x, &y);
        float scaleX, scaleY;
        detail::windowCoordinateScale(scaleX, scaleY);
        const bool shift = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS
            || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
        detail::InputEvent event{detail::EventKind::Scroll, 0, shift ? GLFW_MOD_SHIFT : 0,
            static_cast<float>(x / scaleX), static_cast<float>(y / scaleY)};
        event.scrollX = static_cast<float>(dx);
        event.scrollY = static_cast<float>(dy);
        ctx.inputRouter.pending.push_back(event);
    });
    glfwSetWindowFocusCallback(ctx.window, [](GLFWwindow*, int focused) {
        if (focused) return;
        ctx.inputRouter.capture = 0;
        ctx.inputRouter.closePopup();
        ctx.inputRouter.pending.clear();
        ctx.activeMenu = -1;
    });
    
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

inline bool init(int w, int h, const char* title) {
    return init(w, h, title, RendererBackend::Automatic);
}

// The single-window API owns GLFW. Call from the same thread as init().
inline void shutdown() {
    if (!ctx.window) return;
    glfwMakeContextCurrent(ctx.window);
    ime::detach();
    access::disable();
    detail::releaseFontAtlas();
    detail::bindClipboardWindow(nullptr);
    ctx.imageCache.clear();
    detail::shutdownRenderer();
    // GLFW destroys the window and its GL context, which releases its textures.
    glfwTerminate();
    sem::session = {};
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
    ctx.mousePressed = std::any_of(ctx.inputRouter.pending.begin(), ctx.inputRouter.pending.end(),
        [](const detail::InputEvent& event) { return event.kind == detail::EventKind::Press; });
    ctx.mouseDown = down;
}

// ==================== Frame Rendering ====================
inline void beginFrame() {
    if (!ctx.window) return;
    int fbW, fbH;
    glfwGetFramebufferSize(ctx.window, &fbW, &fbH);
    float w, h;
    detail::logicalWindowSize(w, h);
    if (w > 0 && h > 0 && fbW > 0 && fbH > 0) detail::setFontDensity(fbW / w, fbH / h);
    detail::beginDrawing({w, h, fbW, fbH}, THEME_BG);
    ctx.inputRouter.begin(ctx.modal.visible || ctx.customModal, ctx.activeMenu >= 0);
    access::begin();
    sem::begin();
}

// Get the menu result from the last frame
inline int getMenuResult() {
    int result = ctx.pendingMenuResult;
    ctx.pendingMenuResult = -1; // Clear after reading
    return result;
}

inline void endFrame() {
    if (!ctx.window) return;
    detail::pushLayer(detail::Layer::Menu);
    ctx.pendingMenuResult = standardMenuDropdowns();
    detail::popLayer();
    detail::pushLayer(detail::Layer::Modal);
    drawModalDialog();
    detail::popLayer();
    ime::finish();
    sem::session.finish();
    access::publish();
    detail::submitDrawing();
    if (ctx.afterSubmit) ctx.afterSubmit();
    ctx.inputRouter.finish(ctx.mouseDown);
    glfwSwapBuffers(ctx.window);
}
