#pragma once
#define GL_SILENCE_DEPRECATION

// Platform OpenGL headers (fixed-function pipeline)
#if defined(_WIN32)
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
  #include <GL/gl.h>
#elif defined(__APPLE__)
  #include <OpenGL/gl.h>
#else
  #include <GL/gl.h>
#endif

#include <GLFW/glfw3.h>

#include "novagui/design.h"
#include "novagui/semantics.h"
#include "novagui/accessibility.h"
#include "novagui/ime.h"
#include "novagui/layout.h"
#include "novagui/typography.h"
#include "novagui/detail/draw_list.h"
#include "novagui/detail/input_router.h"

// Include STB Image for loading image files
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <cstring>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <bit>
#include <array>
#include <map>
#include <string>
#include <vector>

namespace tinygui {

#include "novagui/detail/state.inl"
#include "novagui/detail/text_edit.inl"
#include "novagui/detail/window.inl"
#include "novagui/detail/semantic.inl"
#include "novagui/detail/drawing.inl"
#include "novagui/detail/images.inl"
#include "novagui/detail/widgets.inl"
#include "novagui/detail/text_widget.inl"
#include "novagui/detail/layout.inl"
#include "novagui/detail/menus.inl"
#include "novagui/detail/dialogs.inl"

} // namespace tinygui

#include "novagui/ui.h"
