// ==================== Menu System ====================

// Menu item structure
struct MenuItem {
    const char* text;
    bool enabled;
    bool separator;
    
    MenuItem(const char* t = "", bool e = true, bool s = false) 
        : text(t), enabled(e), separator(s) {}
};

// Menu positions storage
inline float menuPositions[10]; // Support up to 10 menus

// Draw menu bar
inline bool menuBar(const char** menuTitles, int menuCount) {
    if (!ctx.menuBarVisible) return false;
    auto& router = ctx.inputRouter;
    detail::InputScope inputScope(ctx.activeMenu >= 0 ? detail::InputLayer::Menu : detail::InputLayer::Content);
    
    float windowW, windowH;
    detail::logicalWindowSize(windowW, windowH);
    
    // Draw menu bar background
    drawRect(0, 0, (float)windowW, ctx.menuBarHeight, THEME_BUTTON);
    drawLine(0, ctx.menuBarHeight, (float)windowW, ctx.menuBarHeight, THEME_TEXT, 1.0f);
    
    float currentX = 10.0f;
    bool menuClicked = false;
    
    for (int i = 0; i < menuCount && i < 10; i++) {
        float textW = measureText(menuTitles[i], MENU_FONT).width;
        float menuW = textW + 20.0f;
        
        // Store menu position for dropdown alignment
        menuPositions[i] = currentX;
        
        const auto id = widgetId(menuTitles[i], widgetId("menuBar", i));
        const Rect title{currentX, 0, menuW, ctx.menuBarHeight};
        detail::registerWidget(id, title);
        bool hovered = detail::widgetHovered(id, title);
        bool isActive = (ctx.activeMenu == i);
        if (auto* n = sem::expose(id,title,"menuitem",menuTitles[i],sem::Focus|sem::Invoke))
            n->expanded = isActive;
        
        // Draw menu title background if hovered or active
        if (hovered || isActive) {
            drawRect(currentX, 0, menuW, ctx.menuBarHeight, 
                    isActive ? THEME_BUTTON_ACTIVE : THEME_BUTTON_HOVER);
        }
        
        // Draw menu title text
        alignedLabel(currentX, 0, menuW, ctx.menuBarHeight, menuTitles[i], MENU_FONT);
        
        // Handle menu interaction
        if (hovered) ctx.hoveredMenu = i;
        if (detail::takePress(id, title) || detail::activationKey(id) || sem::take(id,sem::Invoke)) {
            ctx.activeMenu = ctx.activeMenu == i ? -1 : i;
            router.priority = detail::InputLayer::Menu;
            menuClicked = true;
        }
        
        currentX += menuW + 5.0f;
    }
    
    return menuClicked;
}

// Draw dropdown menu
inline int dropdownMenu(float x, float y, MenuItem* items, int itemCount) {
    if (ctx.activeMenu == -1) return -1;
    detail::InputScope inputScope(detail::InputLayer::Menu);
    
    float menuW = 150.0f;
    float itemH = 25.0f;
    float menuH = itemCount * itemH;
    bool outside = false;
    for (const auto& event : ctx.inputRouter.frame)
        outside |= !event.consumed && event.kind == detail::EventKind::Press && event.y >= y
            && !detail::hit({x, y, menuW, menuH}, event.x, event.y);
    outside |= ctx.inputRouter.frame.empty() && ctx.mousePressed && !ctx.inputRouter.syntheticConsumed
        && ctx.mouseY >= y && !detail::hit({x, y, menuW, menuH}, ctx.mouseX, ctx.mouseY);
    if (outside || detail::overlayKey(GLFW_KEY_ESCAPE)) {
        ctx.activeMenu = -1;
        return -1;
    }
    
    // Draw menu background
    drawRect(x, y, menuW, menuH, THEME_INPUT);
    drawRectOutline(x, y, menuW, menuH, THEME_TEXT, 1.0f);
    
    int clickedItem = -1;
    
    for (int i = 0; i < itemCount; i++) {
        float itemY = y + i * itemH;
        
        if (items[i].separator) {
            // Draw separator line
            drawLine(x + 5, itemY + itemH * 0.5f, x + menuW - 5, itemY + itemH * 0.5f, THEME_TEXT_DIM, 1.0f);
        } else {
            const auto id = widgetId(items[i].text, widgetId("menuItem", ctx.activeMenu * 32 + i));
            const Rect row{x, itemY, menuW, itemH};
            sem::expose(id,row,"menuitem",items[i].text,sem::Focus|sem::Invoke,!items[i].enabled);
            if (items[i].enabled) detail::registerWidget(id, row);
            bool hovered = detail::widgetHovered(id, row) || focusedWidget() == id;
            
            // Draw item background if hovered
            if (hovered && items[i].enabled) {
                drawRect(x, itemY, menuW, itemH, THEME_BUTTON_HOVER);
            }
            
            // Draw item text
            Color textColor = items[i].enabled ? THEME_TEXT : THEME_TEXT_DIM;
            alignedLabel(x + 10, itemY, menuW - 20, itemH, items[i].text, MENU_FONT, textColor, TextAlign::Left);
            
            // Handle click
            if (items[i].enabled && (detail::takePress(id, row) || detail::activationKey(id) || sem::take(id,sem::Invoke))) {
                clickedItem = i;
                ctx.activeMenu = -1; // Close menu after selection
            }
        }
    }
    
    return clickedItem;
}

// Convenience function for common menu - just draws menu bar
inline void standardMenuBarOnly() {
    static const char* menuTitles[] = {"File", "Edit", "View", "Help"};
    menuBar(menuTitles, 4);
}

// Draw dropdown menus - call this AFTER all other GUI elements
inline int standardMenuDropdowns() {
    static MenuItem fileMenu[] = {
        MenuItem("New", true),
        MenuItem("Open", true),
        MenuItem("Save", true),
        MenuItem("", true, true), // separator
        MenuItem("Exit", true)
    };
    static MenuItem editMenu[] = {
        MenuItem("Undo", false),
        MenuItem("Redo", false),
        MenuItem("", true, true), // separator
        MenuItem("Cut", true),
        MenuItem("Copy", true),
        MenuItem("Paste", true)
    };
    static MenuItem viewMenu[] = {
        MenuItem("Zoom In", true),
        MenuItem("Zoom Out", true),
        MenuItem("Reset Zoom", true)
    };
    static MenuItem helpMenu[] = {
        MenuItem("About", true),
        MenuItem("Documentation", true)
    };
    
    int result = -1;
    
    switch (ctx.activeMenu) {
        case 0: // File menu
            result = dropdownMenu(menuPositions[0], ctx.menuBarHeight + 1, fileMenu, 5);
            if (result >= 0) result += 100; // File menu items: 100-104
            break;
        case 1: // Edit menu
            result = dropdownMenu(menuPositions[1], ctx.menuBarHeight + 1, editMenu, 6);
            if (result >= 0) result += 200; // Edit menu items: 200-205
            break;
        case 2: // View menu
            result = dropdownMenu(menuPositions[2], ctx.menuBarHeight + 1, viewMenu, 3);
            if (result >= 0) result += 300; // View menu items: 300-302
            break;
        case 3: // Help menu
            result = dropdownMenu(menuPositions[3], ctx.menuBarHeight + 1, helpMenu, 2);
            if (result >= 0) result += 400; // Help menu items: 400-401
            break;
    }
    
    return result;
}

// Convenience function for common menu (backward compatibility)
inline int standardMenuBar() {
    standardMenuBarOnly();
    return standardMenuDropdowns();
}

// Get menu bar height (for adjusting content position)
inline float getMenuBarHeight() {
    return ctx.menuBarVisible ? ctx.menuBarHeight : 0.0f;
}

// ==================== Easy Menu System ====================
// Simple function - just call this once at the beginning of your frame!
inline int easyMenuBar() {
    standardMenuBarOnly();
    return getMenuResult(); // Returns result from previous frame
}
