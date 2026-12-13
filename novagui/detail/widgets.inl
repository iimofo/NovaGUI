// Helper function to calculate minimum button size for text + padding
inline void getMinButtonSize(const char* text, float& minW, float& minH, float padding = 8.0f) {
    const auto metrics = measureText(text ? text : "", BUTTON_FONT);
    minW = metrics.width + 2 * padding;
    minH = metrics.height + 2 * padding;
}

inline bool button(float x, float y, float w, float h, const char* text) {
    // Hit-test in window coords (no Y flip)
    bool hovered = pointInRect(ctx.mouseX, ctx.mouseY, x, y, w, h);
    bool pressed = hovered && ctx.mouseDown;

    // Choose button color based on state
    const Color& buttonColor = pressed ? THEME_BUTTON_ACTIVE : 
                              (hovered ? THEME_BUTTON_HOVER : THEME_BUTTON);
    
    drawRect(x, y, w, h, buttonColor);

    alignedLabel(x, y, w, h, text, BUTTON_FONT);

    return hovered && ctx.mousePressed;
}

// Auto-sizing button that expands to fit text + padding
inline bool autoButton(float x, float y, const char* text, float padding = 8.0f) {
    float w, h;
    getMinButtonSize(text, w, h, padding);
    return button(x, y, w, h, text);
}

// ==================== Vertical Sidebar Tabs ====================
// Vertical sidebar tab system for left-side navigation

// Single vertical tab button
inline bool verticalTab(float x, float y, float w, float h, const char* text, bool isActive, bool showIcon = false) {
    bool hovered = pointInRect(ctx.mouseX, ctx.mouseY, x, y, w, h);
    bool pressed = hovered && ctx.mouseDown;
    
    // Choose colors based on state
    Color bgColor;
    if (isActive) {
        bgColor = THEME_BUTTON_ACTIVE;
    } else if (hovered) {
        bgColor = THEME_BUTTON_HOVER;
    } else {
        bgColor = Color(0.2f, 0.2f, 0.2f, 1.0f); // Darker sidebar background
    }
    
    // Draw tab background
    drawRect(x, y, w, h, bgColor);
    
    // Draw active indicator (left border)
    if (isActive) {
        drawRect(x, y, 3.0f, h, COLOR_CYAN); // Accent color for active tab
    }
    
    const auto& textColor = isActive ? THEME_TEXT : (hovered ? THEME_TEXT : THEME_TEXT_DIM);
    alignedLabel(x, y, w, h, text, SIDEBAR_FONT, textColor);
    
    // Draw separator line at bottom
    drawLine(x + 5, y + h, x + w - 5, y + h, THEME_TEXT_DIM, 0.5f);
    
    return hovered && ctx.mousePressed;
}

// Vertical sidebar tab bar
inline int verticalTabBar(float x, float y, float w, const char** tabNames, int tabCount, int& activeTab, float tabHeight = 50.0f) {
    if (tabCount <= 0) return -1;
    
    // Draw sidebar background
    float windowW, windowH;
    detail::logicalWindowSize(windowW, windowH);
    float sidebarHeight = windowH - y;
    drawRect(x, y, w, sidebarHeight, Color(0.15f, 0.15f, 0.15f, 1.0f));
    
    int clickedTab = -1;
    
    for (int i = 0; i < tabCount; i++) {
        float tabY = y + i * tabHeight;
        bool isActive = (i == activeTab);
        
        if (verticalTab(x, tabY, w, tabHeight, tabNames[i], isActive)) {
            activeTab = i;
            clickedTab = i;
        }
    }
    
    // Draw right border of sidebar
    drawLine(x + w, y, x + w, y + sidebarHeight, THEME_TEXT_DIM, 1.0f);
    
    return clickedTab;
}

// Helper function to get sidebar width
inline float getSidebarWidth() {
    return 120.0f; // Standard sidebar width
}

// ==================== Input Box (with caret & selection) ====================
inline bool input(float x, float y, float w, float h, InputState& inputState, const char* hint = "") {
    bool inside = pointInRect(ctx.mouseX, ctx.mouseY, x, y, w, h);
    bool isActive = (ctx.activeInput == &inputState);

    bool shiftDown = glfwGetKey(ctx.window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                     glfwGetKey(ctx.window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;

    const float s = TINYGUI_LABEL_SCALE;
    const float padX = 8.0f;
    const float lineH = measureText("", detail::INPUT_FONT).lineHeight;
    const float textY = y + (h - lineH) * 0.5f;
    const float textAreaW = w - 2 * padX;

    // Precompute character widths for current text
    float charWidths[TINYGUI_MAX_TEXT]{};
    float cumWidths[TINYGUI_MAX_TEXT]{};
    float totalTextWidth = 0.0f;
    int len = computeCharWidths(inputState.text, s, charWidths, cumWidths, TINYGUI_MAX_TEXT - 1, &totalTextWidth);

    // Calculate caret position and adjust scroll offset
    auto caretXAt = [&](int idx) -> float {
        if (idx <= 0) return 0.0f;
        if (idx >= len) return totalTextWidth;
        return cumWidths[idx];
    };

    // Ensure caret is visible by adjusting scroll offset
    if (isActive) {
        float caretPos = caretXAt(inputState.caret);
        float visibleStart = inputState.scrollOffset;
        float visibleEnd = inputState.scrollOffset + textAreaW;
        
        // Scroll right if caret is beyond visible area
        if (caretPos > visibleEnd - 10) {
            inputState.scrollOffset = caretPos - textAreaW + 10;
        }
        // Scroll left if caret is before visible area
        else if (caretPos < visibleStart + 10) {
            inputState.scrollOffset = std::max(0.0f, caretPos - 10);
        }
        
        // Clamp scroll offset
        inputState.scrollOffset = std::max(0.0f, std::min(inputState.scrollOffset, std::max(0.0f, totalTextWidth - textAreaW)));
    }

    auto indexFromX = [&](float mouseX) -> int {
        float lx = (mouseX - (x + padX)) + inputState.scrollOffset;
        if (lx <= 0.0f) return 0;
        if (lx >= totalTextWidth) return len;
        
        // Find the character position closest to the mouse
        for (int i = 0; i < len; ++i) {
            float charStart = cumWidths[i];
            float charEnd = charStart + charWidths[i];
            float charMid = (charStart + charEnd) * 0.5f;
            if (lx < charMid) return i;
        }
        return len;
    };

    if (ctx.mousePressed && inside) {
        ctx.activeInput = &inputState;
        isActive = true;
        int newCaret = indexFromX(ctx.mouseX);
        if (!shiftDown) inputState.selAnchor = newCaret;
        inputState.caret = newCaret;
        inputState.selecting = true;
        glfwFocusWindow(ctx.window);
        resetBlink(&inputState);
    } else if (ctx.mousePressed && !inside && isActive) {
        ctx.activeInput = nullptr;
        inputState.selecting = false;
    } else if (!ctx.mouseDown) {
        inputState.selecting = false;
    }

    // Drag selection
    if (isActive && inputState.selecting) {
        inputState.caret = indexFromX(ctx.mouseX);
        resetBlink(&inputState);
    }

    // Draw box
    const Color& inputColor = isActive ? THEME_INPUT_ACTIVE : THEME_INPUT;
    drawRect(x, y, w, h, inputColor);
    
    // Enable scissor test for text clipping
    detail::pushClip(x + padX, y, textAreaW, h);

    // Draw selection (behind text)
    if (isActive && hasSelection(&inputState)) {
        int a = std::min(inputState.selAnchor, inputState.caret);
        int b = std::max(inputState.selAnchor, inputState.caret);
        float selX0 = x + padX + caretXAt(a) - inputState.scrollOffset;
        float selX1 = x + padX + caretXAt(b) - inputState.scrollOffset;

        drawRect(selX0, textY, selX1 - selX0, lineH, THEME_SELECTION);
    }

    // Draw text or hint
    if (inputState.text[0] != 0) {
        label(x + padX - inputState.scrollOffset, textY, inputState.text, detail::INPUT_FONT, THEME_TEXT);
    } else if (hint[0] != 0 && !isActive) {
        label(x + padX, textY, hint, detail::INPUT_FONT, THEME_TEXT_DIM);
    }

    // Draw caret (blinking)
    if (isActive) {
        double t = glfwGetTime();
        bool showCaret = fmod(t - inputState.blinkStart, 1.0) < 0.5;
        if (showCaret) {
            float cx = x + padX + caretXAt(inputState.caret) - inputState.scrollOffset;
            drawLine(cx, textY, cx, textY + lineH, THEME_TEXT);
        }
    }
    
    // Disable scissor test
    detail::popClip();
    
    // Draw input border
    drawRectOutline(x, y, w, h, isActive ? THEME_TEXT : THEME_TEXT_DIM, 1.0f);

    return isActive;
}

// ==================== Additional Widgets ====================

// Checkbox widget
inline bool checkbox(float x, float y, float size, const char* text, bool& checked) {
    bool hovered = pointInRect(ctx.mouseX, ctx.mouseY, x, y, size, size);
    
    if (hovered && ctx.mousePressed) {
        checked = !checked;
    }
    
    // Draw checkbox box
    const Color& boxColor = hovered ? THEME_BUTTON_HOVER : THEME_INPUT;
    drawRect(x, y, size, size, boxColor);
    drawRectOutline(x, y, size, size, THEME_TEXT, 1.0f);
    
    // Draw checkmark if checked
    if (checked) {
        float margin = size * 0.2f;
        drawLine(x + margin, y + size * 0.5f, x + size * 0.4f, y + size - margin, THEME_TEXT, 2.0f);
        drawLine(x + size * 0.4f, y + size - margin, x + size - margin, y + margin, THEME_TEXT, 2.0f);
    }
    
    // Draw label
    if (text && text[0]) {
        alignedLabel(x + size + 8, y, 0, size, text, BODY_FONT, THEME_TEXT, TextAlign::Left);
    }
    
    return hovered && ctx.mousePressed;
}

// Slider widget
inline bool slider(float x, float y, float w, float h, float& value, float minValue = 0.0f, float maxValue = 1.0f) {
    bool hovered = pointInRect(ctx.mouseX, ctx.mouseY, x, y, w, h);
    bool dragging = hovered && ctx.mouseDown;
    
    if (dragging) {
        float relativeX = ctx.mouseX - x;
        float t = relativeX / w;
        t = std::max(0.0f, std::min(1.0f, t));
        value = minValue + t * (maxValue - minValue);
    }
    
    // Ensure proper OpenGL state for drawing
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Draw track
    float trackY = y + h * 0.4f;
    float trackH = h * 0.2f;
    drawRect(x, trackY, w, trackH, THEME_INPUT);
    
    // Draw track outline to make it more visible
    drawRectOutline(x, trackY, w, trackH, THEME_TEXT_DIM, 1.0f);
    
    // Draw handle
    float t = (value - minValue) / (maxValue - minValue);
    float handleX = x + t * w;
    float handleW = 8.0f;
    float handleH = h;
    
    const Color& handleColor = dragging ? THEME_BUTTON_ACTIVE : 
                              (hovered ? THEME_BUTTON_HOVER : THEME_BUTTON);
    drawRect(handleX - handleW * 0.5f, y, handleW, handleH, handleColor);
    
    return dragging;
}

// Progress bar widget
inline void progressBar(float x, float y, float w, float h, float progress, const Color& fillColor = COLOR_GREEN) {
    progress = std::max(0.0f, std::min(1.0f, progress));
    
    // Ensure proper OpenGL state for drawing
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Draw background
    drawRect(x, y, w, h, THEME_INPUT);
    
    // Draw progress fill
    if (progress > 0.0f) {
        drawRect(x, y, w * progress, h, fillColor);
    }
    
    // Draw border
    drawRectOutline(x, y, w, h, THEME_TEXT, 1.0f);
}

// ==================== List & Dropdown Widgets ====================
// List box widget
inline int listBox(float x, float y, float w, float h, const char** items, int itemCount, int& selectedIndex) {
    if (itemCount <= 0) return -1;
    
    // Draw list background
    drawRect(x, y, w, h, THEME_INPUT);
    drawRectOutline(x, y, w, h, THEME_TEXT, 1.0f);
    
    float itemHeight = 25.0f;
    int visibleItems = (int)(h / itemHeight);
    int clickedItem = -1;
    
    // Enable clipping
    detail::pushClip(x, y, w, h);
    
    for (int i = 0; i < itemCount && i < visibleItems; i++) {
        float itemY = y + i * itemHeight;
        bool hovered = pointInRect(ctx.mouseX, ctx.mouseY, x, itemY, w, itemHeight);
        bool isSelected = (i == selectedIndex);
        
        // Item background
        if (isSelected) {
            drawRect(x, itemY, w, itemHeight, THEME_SELECTION);
        } else if (hovered) {
            drawRect(x, itemY, w, itemHeight, THEME_BUTTON_HOVER);
        }
        
        // Item text
        alignedLabel(x + 8, itemY, w - 16, itemHeight, items[i], BODY_FONT, THEME_TEXT, TextAlign::Left);
        
        // Handle click
        if (hovered && ctx.mousePressed) {
            selectedIndex = i;
            clickedItem = i;
        }
    }
    
    detail::popClip();
    return clickedItem;
}

// Dropdown widget
inline int dropdown(float x, float y, float w, float h, const char** items, int itemCount, int& selectedIndex, bool& isOpen) {
    if (itemCount <= 0) return -1;
    
    // Main dropdown button
    bool buttonHovered = pointInRect(ctx.mouseX, ctx.mouseY, x, y, w, h);
    const Color& buttonColor = buttonHovered ? THEME_BUTTON_HOVER : THEME_INPUT;
    drawRect(x, y, w, h, buttonColor);
    drawRectOutline(x, y, w, h, THEME_TEXT, 1.0f);
    
    // Selected item text
    if (selectedIndex >= 0 && selectedIndex < itemCount) {
        alignedLabel(x + 8, y, w - 28, h, items[selectedIndex], BODY_FONT, THEME_TEXT, TextAlign::Left);
    } else {
        alignedLabel(x + 8, y, w - 28, h, "Select...", BODY_FONT, THEME_TEXT_DIM, TextAlign::Left);
    }
    
    // Dropdown arrow
    float arrowSize = 8.0f;
    float arrowX = x + w - arrowSize - 5;
    float arrowY = y + h * 0.5f;
    drawLine(arrowX, arrowY - 2, arrowX + 4, arrowY + 2);
    drawLine(arrowX + 4, arrowY + 2, arrowX + 8, arrowY - 2);
    
    // Toggle dropdown on click
    if (buttonHovered && ctx.mousePressed) {
        isOpen = !isOpen;
    }
    
    int clickedItem = -1;
    
    // Draw dropdown list if open
    if (isOpen) {
        float listY = y + h;
        float listH = std::min((float)itemCount * 25.0f, 150.0f);
        
        // Draw list background
        drawRect(x, listY, w, listH, THEME_INPUT);
        drawRectOutline(x, listY, w, listH, THEME_TEXT, 1.0f);
        
        // Enable clipping for list
        detail::pushClip(x, listY, w, listH);
        
        for (int i = 0; i < itemCount; i++) {
            float itemY = listY + i * 25.0f;
            bool hovered = pointInRect(ctx.mouseX, ctx.mouseY, x, itemY, w, 25.0f);
            bool isSelected = (i == selectedIndex);
            
            // Item background
            if (isSelected) {
                drawRect(x, itemY, w, 25.0f, THEME_SELECTION);
            } else if (hovered) {
                drawRect(x, itemY, w, 25.0f, THEME_BUTTON_HOVER);
            }
            
            // Item text
            alignedLabel(x + 8, itemY, w - 16, 25.0f, items[i], BODY_FONT, THEME_TEXT, TextAlign::Left);
            
            // Handle click
            if (hovered && ctx.mousePressed) {
                selectedIndex = i;
                clickedItem = i;
                isOpen = false; // Close dropdown
            }
        }
        
        detail::popClip();
        
        // Close dropdown if clicked outside
        if (ctx.mousePressed && !pointInRect(ctx.mouseX, ctx.mouseY, x, y, w, h + listH)) {
            isOpen = false;
        }
    }
    
    return clickedItem;
}

// Simple dropdown without state management
inline int simpleDropdown(float x, float y, float w, float h, const char** items, int itemCount, int& selectedIndex) {
    static bool isOpen = false;
    return dropdown(x, y, w, h, items, itemCount, selectedIndex, isOpen);
}

// Tab system implementations
inline int tabBar(float x, float y, float w, float h, const char** tabNames, int tabCount, int& activeTab) {
    if (tabCount <= 0) return -1;
    
    float tabWidth = w / tabCount;
    int clickedTab = -1;
    
    for (int i = 0; i < tabCount; i++) {
        float tabX = x + i * tabWidth;
        bool isActive = (i == activeTab);
        bool hovered = pointInRect(ctx.mouseX, ctx.mouseY, tabX, y, tabWidth, h);
        
        Color tabColor = isActive ? THEME_BUTTON_ACTIVE : (hovered ? THEME_BUTTON_HOVER : THEME_BUTTON);
        drawRect(tabX, y, tabWidth, h, tabColor);
        
        if (isActive) {
            drawRectOutline(tabX, y, tabWidth, h, THEME_TEXT, 2.0f);
        } else {
            drawRectOutline(tabX, y, tabWidth, h, THEME_TEXT_DIM, 1.0f);
        }
        
        alignedLabel(tabX, y, tabWidth, h, tabNames[i], BUTTON_FONT);
        
        if (hovered && ctx.mousePressed) {
            activeTab = i;
            clickedTab = i;
        }
    }
    
    return clickedTab;
}

inline void beginTabContent(float x, float y, float w, float h) {
    drawRect(x, y, w, h, THEME_INPUT);
    drawRectOutline(x, y, w, h, THEME_TEXT, 1.0f);
    
    detail::pushClip(x, y, w, h);
}

inline void endTabContent() {
    detail::popClip();
}
