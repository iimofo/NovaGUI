#pragma once
#include <GLFW/glfw3.h>
#include <cstdio>
#ifdef __APPLE__
#include <OpenGL/OpenGL.h>
#endif

inline bool desktopAvailable() {
    glfwSetErrorCallback([](int code, const char *message) {
        std::fprintf(stderr, "GLFW %d: %s\n", code, message);
    });
#ifdef __APPLE__
    // GLFW's NSGL backend requires NSOpenGLPFAAccelerated for both profiles.
    // Probe the OS independently so a NovaGUI initialization failure stays fatal.
    CGLPixelFormatAttribute attrs[] = {kCGLPFAAccelerated, CGLPixelFormatAttribute(0)};
    CGLPixelFormatObj format = nullptr;
    GLint count = 0;
    auto status = CGLChoosePixelFormat(attrs, &format, &count);
    if (format)
        CGLReleasePixelFormat(format);
    if (status == kCGLBadPixelFormat || (status == kCGLNoError && count == 0)) {
        std::fprintf(stderr, "No accelerated macOS OpenGL pixel format for GLFW NSGL\n");
        return false;
    }
#endif
    return true;
}
