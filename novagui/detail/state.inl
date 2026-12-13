inline constexpr int TINYGUI_MAX_TEXT = 256;
inline constexpr float TINYGUI_LABEL_SCALE = 2.0f; // default label scale

// =============== Color System ===============
struct Color {
    float r, g, b, a;
    Color(float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.0f) : r(r), g(g), b(b), a(a) {}
    void apply() const { glColor4f(r, g, b, a); }
};

// Predefined colors
inline const Color COLOR_WHITE(1.0f, 1.0f, 1.0f, 1.0f);
inline const Color COLOR_BLACK(0.0f, 0.0f, 0.0f, 1.0f);
inline const Color COLOR_GRAY(0.5f, 0.5f, 0.5f, 1.0f);
inline const Color COLOR_LIGHT_GRAY(0.8f, 0.8f, 0.8f, 1.0f);
inline const Color COLOR_DARK_GRAY(0.3f, 0.3f, 0.3f, 1.0f);
inline const Color COLOR_RED(1.0f, 0.0f, 0.0f, 1.0f);
inline const Color COLOR_GREEN(0.0f, 1.0f, 0.0f, 1.0f);
inline const Color COLOR_BLUE(0.0f, 0.0f, 1.0f, 1.0f);
inline const Color COLOR_YELLOW(1.0f, 1.0f, 0.0f, 1.0f);
inline const Color COLOR_ORANGE(1.0f, 0.5f, 0.0f, 1.0f);
inline const Color COLOR_PURPLE(0.5f, 0.0f, 1.0f, 1.0f);
inline const Color COLOR_CYAN(0.0f, 1.0f, 1.0f, 1.0f);

// UI Theme colors
inline const Color THEME_BG(0.15f, 0.15f, 0.15f, 1.0f);           // Background
inline const Color THEME_BUTTON(0.3f, 0.3f, 0.3f, 1.0f);          // Button normal
inline const Color THEME_BUTTON_HOVER(0.7f, 0.3f, 0.3f, 1.0f);    // Button hovered
inline const Color THEME_BUTTON_ACTIVE(0.5f, 0.2f, 0.2f, 1.0f);   // Button pressed
inline const Color THEME_INPUT(0.3f, 0.3f, 0.3f, 1.0f);           // Input normal
inline const Color THEME_INPUT_ACTIVE(0.6f, 0.3f, 0.3f, 1.0f);    // Input active
inline const Color THEME_SELECTION(0.25f, 0.45f, 0.85f, 1.0f);    // Text selection
inline const Color THEME_TEXT(1.0f, 1.0f, 1.0f, 1.0f);            // Normal text
inline const Color THEME_TEXT_DIM(0.7f, 0.7f, 0.7f, 1.0f);        // Disabled/hint text

// Input field state
struct InputState {
    char text[TINYGUI_MAX_TEXT];
    int caret;
    int selAnchor;
    bool selecting;
    double blinkStart;
    float scrollOffset; // Horizontal scroll offset for long text
    
    InputState() {
        text[0] = 0;
        caret = selAnchor = 0;
        selecting = false;
        blinkStart = 0.0;
        scrollOffset = 0.0f;
    }
};

// Image data structure
struct ImageData {
    unsigned int textureID;
    int width, height;
    bool loaded;
    
    ImageData() : textureID(0), width(0), height(0), loaded(false) {}
};

// Multi-line text area state
struct TextAreaState {
    char text[TINYGUI_MAX_TEXT * 4]; // Larger buffer for multi-line
    int caret;
    int selAnchor;
    bool selecting;
    double blinkStart;
    float scrollY;
    
    TextAreaState() {
        text[0] = 0;
        caret = selAnchor = 0;
        selecting = false;
        blinkStart = 0.0;
        scrollY = 0.0f;
    }
};

// Modal dialog state
struct ModalState {
    bool visible;
    char title[256];
    char message[512];
    int result; // 0=none, 1=ok, 2=cancel, 3=yes, 4=no
    int type;   // 0=alert, 1=confirm, 2=yesno
    
    ModalState() {
        visible = false;
        title[0] = message[0] = 0;
        result = type = 0;
    }
};

struct Context {
    GLFWwindow* window;
    float mouseX, mouseY;
    bool mouseDown;
    bool mousePressed;
    
    // Active input field
    InputState* activeInput;
    
    // Layout state
    float layoutX, layoutY;  // Current layout position
    float layoutSpacing;     // Space between widgets
    bool layoutVertical;     // Layout direction
    
    // Menu system state
    bool menuBarVisible;
    int activeMenu;          // -1 = none, 0+ = menu index
    int hoveredMenu;         // -1 = none, 0+ = menu index
    float menuBarHeight;
    int pendingMenuResult;   // Store menu result for automatic handling
    
    // Image system
    std::map<std::string, ImageData> imageCache;
    
    // Modal dialog system
    ModalState modal;
    float windowScaleX, windowScaleY;
};

inline Context ctx;
