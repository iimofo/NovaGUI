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
        
        bool hovered = pointInRect(ctx.mouseX, ctx.mouseY, currentX, 0, menuW, ctx.menuBarHeight);
        bool isActive = (ctx.activeMenu == i);
        
        // Draw menu title background if hovered or active
        if (hovered || isActive) {
            drawRect(currentX, 0, menuW, ctx.menuBarHeight, 
                    isActive ? THEME_BUTTON_ACTIVE : THEME_BUTTON_HOVER);
        }
        
        // Draw menu title text
        alignedLabel(currentX, 0, menuW, ctx.menuBarHeight, menuTitles[i], MENU_FONT);
        
        // Handle menu interaction
        if (hovered) {
            ctx.hoveredMenu = i;
            if (ctx.mousePressed) {
                ctx.activeMenu = (ctx.activeMenu == i) ? -1 : i;
                menuClicked = true;
            }
        }
        
        currentX += menuW + 5.0f;
    }
    
    return menuClicked;
}

// Draw dropdown menu
inline int dropdownMenu(float x, float y, MenuItem* items, int itemCount) {
    if (ctx.activeMenu == -1) return -1;
    
    float menuW = 150.0f;
    float itemH = 25.0f;
    float menuH = itemCount * itemH;
    if (ctx.mousePressed && ctx.mouseY > ctx.menuBarHeight
        && !pointInRect(ctx.mouseX, ctx.mouseY, x, y, menuW, menuH)) {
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
            bool hovered = pointInRect(ctx.mouseX, ctx.mouseY, x, itemY, menuW, itemH);
            
            // Draw item background if hovered
            if (hovered && items[i].enabled) {
                drawRect(x, itemY, menuW, itemH, THEME_BUTTON_HOVER);
            }
            
            // Draw item text
            Color textColor = items[i].enabled ? THEME_TEXT : THEME_TEXT_DIM;
            alignedLabel(x + 10, itemY, menuW - 20, itemH, items[i].text, MENU_FONT, textColor, TextAlign::Left);
            
            // Handle click
            if (hovered && ctx.mousePressed && items[i].enabled) {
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
