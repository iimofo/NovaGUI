# NovaGUI (TinyGUI)

NovaGUI 2.0 is feature-frozen for beta preparation. See [Phase 6](PHASE6.md) for the inspector, Windows accessibility and input options, and asynchronous table queries. Local MCP tools are experimental and disabled by default.

A powerful, easy-to-use C++ GUI library for building desktop applications with minimal code!

![image](ssc.png)

## Widget Gallery

Build `novagui_widget_gallery` with the default showcase option. Run with `--legacy` to select the compatibility backend or `--benchmark` for startup, full gallery and virtualized table measurements. Search for a component, use Tab and Shift+Tab to move focus, and activate buttons with Enter or Space. Arrow keys adjust values and Escape closes menus and dialogs. Try the Appearance page to customize accent, motion, radius and borders. Import and Export use `theme.json` in the working directory.

```cpp
#include "tinygui.h"

struct Preferences {
    tinygui::ui::Kit ui;
    bool sync = true;
    float volume = 0.75f;

    void draw(double seconds) {
        ui.begin(seconds);
        ui.toggle(tinygui::widgetId("sync"), {24, 24, 200, 36}, "Sync", sync);
        ui.slider(tinygui::widgetId("volume"), {24, 80, 200, 36}, volume);
    }
};
```

Keep the instance between frames. Call `draw(glfwGetTime())` between `beginFrame()` and `endFrame()`. Use stable, distinct IDs and logical rectangles from Phase 4. Assign `ui.theme = tinygui::ui::preset(tinygui::ui::Scheme::Dark)` to switch themes. See [Phase 5](PHASE5.md) for the widget catalog, benchmark results and platform limitations.

## Responsive layouts

Build `novagui_layout_showcase` with the default showcase option. Drag the divider to resize the sidebar. Drag the Deployments heading to either side or click it to switch sides. Scroll the deployment list, narrow the window, collapse Key metrics, select Latency and switch RTL on. Save and Restore use `nova-layout.txt` in the working directory. Values in the dashboard are illustrative.

```cpp
#include "tinygui.h"

tinygui::layout::Tree dashboard;
void setup() {
    using namespace tinygui::layout;
    Style row;
    row.mode = Mode::Flex;
    row.padding = all(16);
    row.gap = 12;
    dashboard.set(root, row);
    Style sidebar;
    sidebar.width = percent(25);
    sidebar.minWidth = 140;
    dashboard.add(root, sidebar);
    Style content;
    content.width = weight();
    dashboard.add(root, content);
}
```

Call `setup()` once. Each frame call `dashboard.layout({0, 0, width, height}, direction)` with logical dimensions and a `tinygui::LayoutDirection`. Keep the IDs returned by `add` and use `dashboard[id].bounds` to position controls. A `tinygui::layout::Clip` scoped to the box clips drawing and widget events. The existing cursor API is unchanged. See the [layout architecture](ARCHITECTURE.md#phase-4-responsive-layout) and [technical report](PHASE4.md).

## ✨ Features

### 🎨 **Core Widgets**
- **Windows** with minimum size constraints (800×600)
- **Labels** with custom colors and scaling
- **Buttons** with hover effects and click detection
- **Text Input** with cursor and text selection
- **Checkboxes** with custom text labels
- **Sliders** with customizable ranges
- **Progress Bars** with custom colors

### 📋 **Menu System**
- **Professional Menu Bar** (File, Edit, View, Help)
- **Dropdown Menus** with separators and disabled items
- **Automatic rendering** - no complex setup required
- **Menu item callbacks** with unique IDs

### 🎨 **Theming & Colors**
- **Built-in color system** (RED, GREEN, BLUE, YELLOW, etc.)
- **Professional themes** (dark theme included)
- **Customizable colors** for all widgets
- **Consistent visual styling**

### 📐 **Layout Management**
- **Auto-layout system** - widgets position themselves
- **Manual positioning** for precise control
- **Spacing controls** and alignment helpers
- **Layout-aware widgets** for rapid development

### 🔧 **Developer Features**
- **Single public include** - include `tinygui.h`
- **CMake build** with pinned GLFW
- **Cross-platform** - Windows, macOS, Linux
- **Beginner-friendly** API with extensive examples

---

## 🏁 Quick Start

### 1. **Include the Library**
```cpp
#include "tinygui.h"
#include <cstdio>
```

### 2. **Basic Application Structure**
```cpp
int main() {
    if (!tinygui::init(800, 600, "TinyGUI Enhanced Demo")) return -1;

    // Char callback for typing (printable characters inserted at caret)
    glfwSetCharCallback(tinygui::ctx.window, [](GLFWwindow*, unsigned int codepoint){
        tinygui::onChar(codepoint);
    });

    // Key callback for navigation, selection, delete/backspace
    glfwSetKeyCallback(tinygui::ctx.window, [](GLFWwindow*, int key, int scancode, int action, int mods){
        tinygui::onKey(key, scancode, action, mods);
    });
    
    // Demo state variables
    static bool checkboxValue = false;
    static float sliderValue = 0.5f;
    static float progressValue = 0.0f;
    
    // Input field states
    static tinygui::InputState input1;
    static tinygui::InputState input2;

    while (!tinygui::windowShouldClose()) {
        tinygui::pollEvents();
        tinygui::beginFrame();
        
        // Easy menu system - handles everything automatically!
        int menuResult = tinygui::easyMenuBar();
        if (menuResult >= 0) {
            printf("Menu item selected: %d\n", menuResult);
            // Handle menu actions:
            // File: 100-104, Edit: 200-205, View: 300-302, Help: 400-401
            if (menuResult == 104) { // Exit
                break; // Exit the main loop
            }
        }
        
        // Adjust content position for menu bar
        float menuOffset = tinygui::getMenuBarHeight() + 10;
        
        // Manual layout demo
        tinygui::label(50, menuOffset, "TinyGUI Enhanced - With Menu Bar", 3.0f, tinygui::COLOR_YELLOW);
        
        if (tinygui::button(50, menuOffset + 25, 120, 40, "Click Me!"))
            printf("Button clicked!\n");
            
        tinygui::input(180, menuOffset + 25, 200, 40, input1, "Enter text here...");
        
        tinygui::checkbox(50, menuOffset + 85, 20, "Enable feature", checkboxValue);
        
        tinygui::slider(50, menuOffset + 125, 200, 20, sliderValue, 0.0f, 1.0f);
        
        // Update progress based on slider
        progressValue = sliderValue;
        tinygui::progressBar(50, menuOffset + 165, 200, 15, progressValue, tinygui::COLOR_GREEN);
        
        // Layout-based demo
        tinygui::beginLayout(400, menuOffset + 25, true, 10);
        
        tinygui::labelLayout("Auto Layout Demo:", 2.5f, tinygui::COLOR_CYAN);
        tinygui::layoutSpacing(5);
        
        if (tinygui::buttonLayout(150, 35, "Layout Button"))
            printf("Layout button clicked!\n");
        
        tinygui::inputLayout(200, 35, input2, "Layout input...");
        
        static bool layoutCheck = true;
        tinygui::checkboxLayout(18, "Layout checkbox", layoutCheck);
        
        static float layoutSlider = 0.3f;
        tinygui::sliderLayout(180, 20, layoutSlider, 0.0f, 2.0f);
        
        // Display all values in GUI
        char valueText[200];
        snprintf(valueText, sizeof(valueText), "Slider: %.2f, Checkbox: %s", 
                sliderValue, checkboxValue ? "ON" : "OFF");
        tinygui::label(50, menuOffset + 215, valueText, 2.0f, tinygui::THEME_TEXT_DIM);
        
        // Display input field contents
        char inputDisplayText[300];
        snprintf(inputDisplayText, sizeof(inputDisplayText), "Input1: '%s'", input1.text.c_str());
        tinygui::label(50, menuOffset + 245, inputDisplayText, 2.0f, tinygui::COLOR_CYAN);
        
        snprintf(inputDisplayText, sizeof(inputDisplayText), "Input2: '%s'", input2.text.c_str());
        tinygui::label(50, menuOffset + 275, inputDisplayText, 2.0f, tinygui::COLOR_CYAN);

        tinygui::endFrame(); // Automatically handles dropdown menus!
    }

    return 0;
}
```

---

## 📚 Widget Reference

### 🏷️ **Labels**
```cpp
// Basic label
tinygui::label(x, y, "Text");

// Styled label
tinygui::label(x, y, "Colored Text", 2.0f, tinygui::COLOR_RED);
```

### 🔘 **Buttons**
```cpp
if (tinygui::button(x, y, width, height, "Button Text")) {
    // Button was clicked
}
```

### ✏️ **Text Input**
```cpp
// Create input state (one per input field)
static tinygui::InputState myInput;

// Draw input field
tinygui::input(x, y, width, height, myInput, "Hint text...");

// Access the text
printf("User typed: %s\n", myInput.text.c_str());
```

### ☑️ **Checkboxes**
```cpp
static bool checked = false;
tinygui::checkbox(x, y, size, "Enable feature", checked);
```

### 🎚️ **Sliders**
```cpp
static float value = 0.5f;
tinygui::slider(x, y, width, height, value, 0.0f, 1.0f);
```

### 📊 **Progress Bars**
```cpp
float progress = 0.75f; // 75%
tinygui::progressBar(x, y, width, height, progress, tinygui::COLOR_GREEN);
```

### 📋 **Menu System**
```cpp
// Easy menu system (handles everything automatically)
int menuResult = tinygui::easyMenuBar();
if (menuResult == 104) { // File -> Exit
    break; // Close application
}
// Menu IDs: File(100-104), Edit(200-205), View(300-302), Help(400-401)
```

---

## 🎨 **Colors & Theming**

### **Predefined Colors**
```cpp
tinygui::COLOR_WHITE
tinygui::COLOR_BLACK
tinygui::COLOR_RED
tinygui::COLOR_GREEN
tinygui::COLOR_BLUE
tinygui::COLOR_YELLOW
tinygui::COLOR_ORANGE
tinygui::COLOR_PURPLE
tinygui::COLOR_CYAN
```

### **Theme Colors**
```cpp
tinygui::THEME_BG          // Background
tinygui::THEME_BUTTON      // Button normal
tinygui::THEME_BUTTON_HOVER // Button hovered
tinygui::THEME_INPUT       // Input field
tinygui::THEME_TEXT        // Normal text
tinygui::THEME_TEXT_DIM    // Disabled text
```

### **Custom Colors**
```cpp
tinygui::Color myColor(1.0f, 0.5f, 0.2f); // RGB values 0.0-1.0
tinygui::label(x, y, "Custom Color", 2.0f, myColor);
```

---

## 📐 **Layout Management**

### **Auto Layout**
```cpp
// Start vertical layout at position (x, y)
tinygui::beginLayout(100, 50, true, 10); // vertical, 10px spacing

// Widgets position themselves automatically
tinygui::labelLayout("Settings");
tinygui::buttonLayout(150, 35, "Save");
tinygui::inputLayout(200, 35, inputState, "Name...");
tinygui::checkboxLayout(20, "Auto-save", autoSave);
tinygui::sliderLayout(180, 20, volume, 0.0f, 1.0f);

// Add extra spacing
tinygui::layoutSpacing(20);
```

### **Manual Positioning**
```cpp
// Position widgets manually
tinygui::button(50, 100, 120, 40, "Button 1");
tinygui::button(200, 100, 120, 40, "Button 2");
```

---

## Build Instructions

NovaGUI's CMake build requires CMake 3.24 or later, a C++20 compiler,
a C compiler for the dependency build, and OpenGL development
headers. On Windows use an MSVC toolchain with a Windows SDK or a
MinGW-w64 toolchain with its Windows headers and import libraries. On
macOS install Xcode Command Line Tools. On Debian or Ubuntu install
`libgl1-mesa-dev` and `xorg-dev`; the pinned GLFW build defaults to X11 on Linux.
Enable the Wayland backend with `-DGLFW_BUILD_WAYLAND=ON` after installing
the Wayland development packages.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

CMake downloads and verifies pinned GLFW 3.4, FreeType 2.14.3, and
HarfBuzz 12.3.2 sources. Use
`-DNOVAGUI_USE_SYSTEM_GLFW=ON` for an installed GLFW 3.4-compatible CMake
package, or `-DFETCHCONTENT_SOURCE_DIR_GLFW=/path/to/glfw-3.4` for a
previously verified local source tree. Use `-DNOVAGUI_USE_SYSTEM_FREETYPE=ON`
to link an installed FreeType 2.14 or newer.

Run `novagui_demo` from the directory containing the executable so it finds
both demo images. On a single-config build this is `build`. With the Visual
Studio generator it is typically `build/Release`. Enable the OpenGL smoke
test with `-DNOVAGUI_TEST_GRAPHICS=ON` on a machine with a usable desktop.

Applications that add this project via `add_subdirectory` link
`NovaGUI::NovaGUI` and include `tinygui.h`. Call
`tinygui::shutdown()` after the frame loop to release the window and context.

### Typography

```cpp
tinygui::label(20, 20, "Settings", tinygui::HEADING_FONT);
const tinygui::FontStyle custom{16, tinygui::FontWeight::Medium};
tinygui::alignedLabel(20, 60, 240, 32, "Centered", custom);
const auto metrics = tinygui::measureText("Centered", custom);
```

Font sizes use logical pixels. Existing float-scale labels and measurements
still work with a scale of `2.0f` corresponding to 14 logical pixels.
`tinygui::setFontFile(path)` loads a local TrueType or OpenType font and an
empty path restores automatic selection. The default uses Segoe UI Variable
or Segoe UI on Windows when installed, with a redistributable Noto Sans
fallback included under the SIL Open Font License.

Portions of this software are copyright © 1996–2026 The FreeType Project
(https://freetype.org). All rights reserved. See the
[FreeType license](licenses/FreeType.txt), [HarfBuzz license](licenses/HarfBuzz.txt),
and [Noto Sans license](assets/fonts/OFL-NotoSans.txt).

See [ARCHITECTURE.md](ARCHITECTURE.md) for the module map and findings.

### Renderer showcase

`novagui_showcase` demonstrates primitives, typography, transparency,
textures, nested clipping, and existing widgets. It starts with the Core
backend when available. Pass `--legacy` to select the compatibility backend
or `--core` to require OpenGL 3.3 Core.

```sh
novagui_showcase --benchmark
```

The benchmark prints measurements for 100, 1,000 and 10,000 widgets on both
backends. Applications can select a backend with the four-argument
`tinygui::init` overload and access timings through `tinygui::rendererStats()`.

### Unicode and input

`novagui_unicode_showcase` demonstrates multilingual rendering, selectable
paragraph direction, single-line and multiline editors, clipboard commands,
and popup and modal interaction. Use Tab and Shift+Tab to move focus.

```cpp
tinygui::InputState message;
tinygui::TextInputOptions options;
options.direction = tinygui::TextDirection::RTL;
options.maxGraphemes = 140;
tinygui::input(20, 20, 400, 36, message, "Message", options);
```

`InputState::text` stores UTF-8 in `std::string`. Pass `text.c_str()` to C
APIs. Initialization installs the GLFW input callbacks automatically.
Applications that supply their own GLFW character or key callbacks can
still forward events to `tinygui::onChar` and `tinygui::onKey`.


## 📁 **File Structure**
```
YourProject/
├── tinygui.h          # Public entry point
├── novagui/detail/    # Internal implementation headers
├── main.cpp           # Demo application
└── README.md
```

---

## 🎯 **Complete Example**

```cpp
#include "tinygui.h"
#include <cstdio>

int main() {
    if (!tinygui::init(800, 600, "My GUI App")) return -1;

    // Input callbacks
    glfwSetCharCallback(tinygui::ctx.window, [](GLFWwindow*, unsigned int c){
        tinygui::onChar(c);
    });
    glfwSetKeyCallback(tinygui::ctx.window, [](GLFWwindow*, int key, int scancode, int action, int mods){
        tinygui::onKey(key, scancode, action, mods);
    });

    // Application state
    static tinygui::InputState nameInput;
    static tinygui::InputState emailInput;
    static bool notifications = true;
    static float volume = 0.7f;

    while (!tinygui::windowShouldClose()) {
        tinygui::pollEvents();
        tinygui::beginFrame();

        // Handle menu
        int menu = tinygui::easyMenuBar();
        if (menu == 104) break; // Exit

        float menuHeight = tinygui::getMenuBarHeight();

        // Manual layout
        tinygui::label(50, menuHeight + 20, "User Settings", 3.0f, tinygui::COLOR_YELLOW);
        
        tinygui::label(50, menuHeight + 60, "Name:");
        tinygui::input(120, menuHeight + 55, 200, 30, nameInput, "Enter your name...");
        
        tinygui::label(50, menuHeight + 100, "Email:");
        tinygui::input(120, menuHeight + 95, 200, 30, emailInput, "Enter email...");
        
        tinygui::checkbox(50, menuHeight + 140, 20, "Enable notifications", notifications);
        
        tinygui::label(50, menuHeight + 180, "Volume:");
        tinygui::slider(120, menuHeight + 180, 200, 20, volume, 0.0f, 1.0f);
        
        tinygui::progressBar(50, menuHeight + 220, 200, 15, volume, tinygui::COLOR_GREEN);
        
        if (tinygui::button(50, menuHeight + 260, 100, 35, "Save Settings")) {
            printf("Name: %s\n", nameInput.text.c_str());
            printf("Email: %s\n", emailInput.text.c_str());
            printf("Notifications: %s\n", notifications ? "ON" : "OFF");
            printf("Volume: %.2f\n", volume);
        }

        // Auto layout example
        tinygui::beginLayout(400, menuHeight + 60, true, 10);
        tinygui::labelLayout("Quick Actions:", 2.0f, tinygui::COLOR_CYAN);
        if (tinygui::buttonLayout(150, 30, "Quick Save")) {
            printf("Quick save clicked!\n");
        }
        if (tinygui::buttonLayout(150, 30, "Load Defaults")) {
            volume = 0.5f;
            notifications = true;
        }

        tinygui::endFrame();
    }

    return 0;
}
```

---

## 🌟 Future Plans

- **Multi-line Text Areas** with word wrap and scrolling
- **Tree View Widgets** for hierarchical data
- **Table/Grid Components** with sortable columns
- **Color Picker Widget** with HSV/RGB support
- **File Dialog System** with filtering and preview
- **Drag & Drop Support** for enhanced interactivity
- **Animation Framework** for smooth transitions
- **Custom Font Support** with TTF loading
- **Theme System** with multiple built-in themes

---

## 📖 Example

See `main.cpp` for a comprehensive demo featuring:
- Modern sidebar navigation
- Horizontal tabs within content areas
- All widget types with proper interaction
- Image loading and display
- Modal dialogs and menus
- Automatic layout management

---

**NovaGUI** makes it easy to create professional, modern desktop applications with C++. The library handles the complex OpenGL rendering while providing a simple, intuitive API for building user interfaces.

Perfect for:
- **Desktop Applications** - Settings panels, configuration tools
- **Development Tools** - IDEs, editors, debugging interfaces  
- **Games** - In-game menus, HUDs, configuration screens
- **Prototyping** - Quick UI mockups and interactive demos

**Get started today and build beautiful GUIs with just a few lines of code!** 🚀
