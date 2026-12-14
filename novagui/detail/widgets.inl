// Helper function to calculate minimum button size for text + padding
inline void getMinButtonSize(const char* text, float& minW, float& minH, float padding = 8.0f) {
    const auto metrics = measureText(text ? text : "", BUTTON_FONT);
    minW = metrics.width + 2 * padding;
    minH = metrics.height + 2 * padding;
}

inline bool button(float x, float y, float w, float h, const char* text, WidgetId id) {
    const Rect bounds{x, y, w, h};
    detail::registerWidget(id, bounds);
    sem::expose(id,bounds,"button",text?text:"",sem::Focus|sem::Invoke);
    bool hovered = detail::widgetHovered(id, bounds);
    bool pressed = hovered && ctx.mouseDown;

    // Choose button color based on state
    const Color& buttonColor = pressed ? THEME_BUTTON_ACTIVE : 
                              (hovered ? THEME_BUTTON_HOVER : THEME_BUTTON);
    
    drawRect(x, y, w, h, buttonColor);

    alignedLabel(x, y, w, h, text, BUTTON_FONT);
    if (focusedWidget() == id) drawRectOutline(x, y, w, h, COLOR_CYAN);

    return detail::takePress(id, bounds) || detail::activationKey(id) || sem::take(id,sem::Invoke);
}

inline bool button(float x, float y, float w, float h, const char* text) {
    return button(x, y, w, h, text, detail::positionId("button", x, y, widgetId(text ? text : "")));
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
    (void)showIcon;
    const auto id = detail::positionId("sidebar", x, y, widgetId(text ? text : ""));
    const Rect bounds{x, y, w, h};
    detail::registerWidget(id, bounds);
    sem::expose(id,bounds,"tab",text?text:"",sem::Focus|sem::Invoke,false,isActive);
    bool hovered = detail::widgetHovered(id, bounds);
    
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
    
    if (focusedWidget() == id) drawRectOutline(x, y, w, h, COLOR_CYAN);
    return detail::takePress(id, bounds) || detail::activationKey(id) || sem::take(id,sem::Invoke);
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

// ==================== Additional Widgets ====================

// Checkbox widget
inline bool checkbox(float x, float y, float size, const char* text, bool& checked, WidgetId id) {
    const Rect bounds{x, y, size, size};
    detail::registerWidget(id, bounds);
    sem::expose(id,bounds,"checkbox",text?text:"",sem::Focus|sem::Invoke,false,checked);
    bool hovered = detail::widgetHovered(id, bounds);
    const bool activated = detail::takePress(id, bounds) || detail::activationKey(id) || sem::take(id,sem::Invoke);
    if (activated) {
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
    
    if (focusedWidget() == id) drawRectOutline(x, y, size, size, COLOR_CYAN);
    return activated;
}

inline bool checkbox(float x, float y, float size, const char* text, bool& checked) {
    return checkbox(x, y, size, text, checked, detail::positionId("checkbox", x, y, widgetId(text ? text : "")));
}

// Slider widget
inline bool slider(float x, float y, float w, float h, float& value, float minValue, float maxValue, WidgetId id) {
    if (!(w > 0) || !(maxValue > minValue)) return false;
    const Rect bounds{x, y, w, h};
    auto& router = ctx.inputRouter;
    detail::registerWidget(id, bounds);
    sem::range(id,bounds,"Slider",value,minValue,maxValue,false);
    const bool hovered = detail::widgetHovered(id, bounds);
    detail::InputEvent press{};
    const bool started = detail::takePress(id, bounds, &press, true);
    const bool dragging = started || (router.capture == id && router.permitted(router.layer, id) && ctx.mouseDown);
    const float original = value;
    if (dragging) {
        const float relativeX = (started ? press.x : ctx.mouseX) - x;
        value = std::lerp(minValue, maxValue, std::clamp(relativeX / w, 0.0f, 1.0f));
    } else if (router.focus == id && router.permitted(router.layer, id)) {
        const float step = (maxValue - minValue) * 0.01f;
        if (router.takeKey(id, GLFW_KEY_LEFT)) value = std::max(minValue, value - step);
        if (router.takeKey(id, GLFW_KEY_RIGHT)) value = std::min(maxValue, value + step);
    }
    

    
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
    
    if (focusedWidget() == id) drawRectOutline(x, y, w, h, COLOR_CYAN);
    return dragging || value != original;
}

inline bool slider(float x, float y, float w, float h, float& value, float minValue = 0.0f, float maxValue = 1.0f) {
    return slider(x, y, w, h, value, minValue, maxValue, detail::positionId("slider", x, y));
}

// Progress bar widget
inline void progressBar(float x, float y, float w, float h, float progress, const Color& fillColor = COLOR_GREEN) {
    progress = std::max(0.0f, std::min(1.0f, progress));
    

    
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
inline int listBox(float x, float y, float w, float h, const char** items, int itemCount, int& selectedIndex,
    WidgetId id) {
    if (itemCount <= 0) return -1;
    
    // Draw list background
    drawRect(x, y, w, h, THEME_INPUT);
    drawRectOutline(x, y, w, h, THEME_TEXT, 1.0f);
    
    float itemHeight = 25.0f;
    int visibleItems = (int)(h / itemHeight);
    int clickedItem = -1;
    const Rect bounds{x, y, w, h};
    detail::registerWidget(id, bounds);
    sem::expose(id,bounds,"list","List",sem::Focus);
    sem::Group listGroup(id);
    auto& router = ctx.inputRouter;
    if (router.focus == id && router.permitted(router.layer, id)) {
        if (router.takeKey(id, GLFW_KEY_UP)) clickedItem = std::max(0, selectedIndex - 1);
        if (router.takeKey(id, GLFW_KEY_DOWN)) clickedItem = std::min(itemCount - 1, selectedIndex + 1);
        if (clickedItem >= 0) selectedIndex = clickedItem;
    }
    
    // Enable clipping
    pushClip(x, y, w, h);
    
    for (int i = 0; i < itemCount && i < visibleItems; i++) {
        float itemY = y + i * itemHeight;
        const Rect row{x, itemY, w, itemHeight};
        bool hovered = detail::widgetHovered(id, row);
        const auto child = widgetId("listRow", widgetId("owner",id) ^ i);
        sem::expose(child,row,"row",items[i],sem::Invoke,false,i==selectedIndex,{},false,id);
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
        if (detail::takePress(id, row) || sem::take(child,sem::Invoke)) {
            selectedIndex = i;
            clickedItem = i;
        }
    }
    
    popClip();
    if (focusedWidget() == id) drawRectOutline(x, y, w, h, COLOR_CYAN);
    return clickedItem;
}

inline int listBox(float x, float y, float w, float h, const char** items, int itemCount, int& selectedIndex) {
    return listBox(x, y, w, h, items, itemCount, selectedIndex, detail::positionId("list", x, y));
}

inline int dropdown(float x, float y, float w, float h, const char** items, int itemCount,
    int& selectedIndex, bool& isOpen, WidgetId id) {
    if (itemCount <= 0) { isOpen = false; return -1; }
    auto& router = ctx.inputRouter;
    const Rect bounds{x, y, w, h};
    const int visible = std::min(itemCount, 6);
    const Rect list{x, y + h, w, 25.0f * visible};
    if (!isOpen && router.popup == id) router.closePopup();
    if (isOpen && !router.popup && router.priority == detail::InputLayer::Content
        && glfwGetWindowAttrib(ctx.window, GLFW_FOCUSED))
        router.openPopup(id);
    isOpen = router.popup == id && router.priority == detail::InputLayer::Popup;
    detail::InputScope scope(isOpen ? detail::InputLayer::Popup : router.layer);
    detail::registerWidget(id, isOpen ? Rect{x, y, w, h + list.height} : bounds);

    const auto hovered = detail::widgetHovered(id, bounds);
    drawRect(x, y, w, h, hovered ? THEME_BUTTON_HOVER : THEME_INPUT);
    drawRectOutline(x, y, w, h, focusedWidget() == id ? COLOR_CYAN : THEME_TEXT);
    const bool hasItem = selectedIndex >= 0 && selectedIndex < itemCount;
    alignedLabel(x + 8, y, w - 28, h, hasItem ? items[selectedIndex] : "Select...",
        BODY_FONT, hasItem ? THEME_TEXT : THEME_TEXT_DIM, TextAlign::Left);
    const float arrowX = x + w - 13, arrowY = y + h * 0.5f;
    drawLine(arrowX, arrowY - 2, arrowX + 4, arrowY + 2);
    drawLine(arrowX + 4, arrowY + 2, arrowX + 8, arrowY - 2);

    if (auto* node = sem::expose(id,bounds,"combobox","Dropdown",sem::Focus|sem::Invoke,
            false,false,hasItem ? items[selectedIndex] : "")) node->expanded = isOpen;
    sem::Group popupGroup(id);
    const bool pressed = detail::takePress(id, bounds);
    const bool activated = detail::activationKey(id) || sem::take(id,sem::Invoke);
    int clicked = -1;
    if (pressed || activated) {
        if (isOpen) {
            if (activated && hasItem) clicked = selectedIndex;
            router.closePopup();
            isOpen = false;
        } else {
            router.openPopup(id);
            isOpen = true;
        }
    }
    if (!isOpen) return clicked;

    router.popupSeen = true;
    detail::InputScope popupScope(detail::InputLayer::Popup);
    if (detail::overlayKey(GLFW_KEY_ESCAPE) || detail::anyPressOutside({x, y, w, h + list.height})) {
        router.closePopup();
        isOpen = false;
        return -1;
    }
    if (router.takeKey(id, GLFW_KEY_UP)) selectedIndex = std::clamp(selectedIndex - 1, 0, itemCount - 1);
    if (router.takeKey(id, GLFW_KEY_DOWN)) selectedIndex = std::min(itemCount - 1, selectedIndex + 1);

    detail::pushLayer(detail::Layer::Popup);
    drawRect(list.x, list.y, list.width, list.height, THEME_INPUT);
    drawRectOutline(list.x, list.y, list.width, list.height, THEME_TEXT);
    pushClip(list.x, list.y, list.width, list.height);
    const int first = std::clamp(selectedIndex - visible + 1, 0, itemCount - visible);
    for (int row = 0; row < visible; ++row) {
        const int index = first + row;
        const Rect item{x, list.y + row * 25, w, 25};
        const auto child = widgetId("option", widgetId("owner",id) ^ index);
        sem::expose(child,item,"menuitem",items[index],sem::Invoke,false,index==selectedIndex,{},false,id);
        const bool itemHovered = detail::widgetHovered(id, item);
        if (index == selectedIndex || itemHovered)
            drawRect(item.x, item.y, item.width, item.height, index == selectedIndex ? THEME_SELECTION : THEME_BUTTON_HOVER);
        alignedLabel(x + 8, item.y, w - 16, 25, items[index], BODY_FONT, THEME_TEXT, TextAlign::Left);
        if (detail::takePress(id, item) || sem::take(child,sem::Invoke)) {
            selectedIndex = clicked = index;
            router.closePopup();
            isOpen = false;
        }
    }
    popClip();
    detail::popLayer();
    return clicked;
}

inline int dropdown(float x, float y, float w, float h, const char** items, int itemCount,
    int& selectedIndex, bool& isOpen) {
    return dropdown(x, y, w, h, items, itemCount, selectedIndex, isOpen, detail::positionId("dropdown", x, y));
}

inline int simpleDropdown(float x, float y, float w, float h, const char** items, int itemCount, int& selectedIndex) {
    bool isOpen = ctx.inputRouter.popup == detail::positionId("dropdown", x, y);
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
        const auto id = detail::positionId("tab", tabX, y, widgetId(tabNames[i]));
        const Rect bounds{tabX, y, tabWidth, h};
        detail::registerWidget(id, bounds);
    sem::expose(id,bounds,"tab",tabNames[i],sem::Focus|sem::Invoke,false,activeTab==i);
        bool hovered = detail::widgetHovered(id, bounds);
        
        Color tabColor = isActive ? THEME_BUTTON_ACTIVE : (hovered ? THEME_BUTTON_HOVER : THEME_BUTTON);
        drawRect(tabX, y, tabWidth, h, tabColor);
        
        if (isActive) {
            drawRectOutline(tabX, y, tabWidth, h, THEME_TEXT, 2.0f);
        } else {
            drawRectOutline(tabX, y, tabWidth, h, THEME_TEXT_DIM, 1.0f);
        }
        
        alignedLabel(tabX, y, tabWidth, h, tabNames[i], BUTTON_FONT);
        
        if (focusedWidget() == id) drawRectOutline(tabX, y, tabWidth, h, COLOR_CYAN);
        if (detail::takePress(id, bounds) || detail::activationKey(id) || sem::take(id,sem::Invoke)) {
            activeTab = i;
            clickedTab = i;
        }
    }
    
    return clickedTab;
}

inline void beginTabContent(float x, float y, float w, float h) {
    drawRect(x, y, w, h, THEME_INPUT);
    drawRectOutline(x, y, w, h, THEME_TEXT, 1.0f);
    
    pushClip(x, y, w, h);
}

inline void endTabContent() {
    popClip();
}
