#include "detail/render_device.h"

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>

namespace tinygui::detail {
namespace {
#ifdef _WIN32
#define NOVA_GL_CALL __stdcall
#else
#define NOVA_GL_CALL
#endif

constexpr GLenum vertexShader = 0x8B31, fragmentShader = 0x8B30;
constexpr GLenum compileStatus = 0x8B81, linkStatus = 0x8B82, infoLogLength = 0x8B84;
constexpr GLenum arrayBuffer = 0x8892, elementBuffer = 0x8893, streamDraw = 0x88E0;
constexpr GLenum red8 = 0x8229, clampToEdge = 0x812F, texture0 = 0x84C0;
constexpr GLenum timeElapsed = 0x88BF, queryAvailable = 0x8867, queryResult = 0x8866;

template<typename T>
bool load(T& pointer, const char* name) {
    pointer = reinterpret_cast<T>(glfwGetProcAddress(name));
    return pointer != nullptr;
}

#define NOVA_CORE_GL(X) \
    X(GLuint, CreateShader, GLenum) \
    X(void, ShaderSource, GLuint, GLsizei, const char* const*, const GLint*) \
    X(void, CompileShader, GLuint) \
    X(void, GetShaderiv, GLuint, GLenum, GLint*) \
    X(void, GetShaderInfoLog, GLuint, GLsizei, GLsizei*, char*) \
    X(void, DeleteShader, GLuint) \
    X(GLuint, CreateProgram) \
    X(void, AttachShader, GLuint, GLuint) \
    X(void, LinkProgram, GLuint) \
    X(void, GetProgramiv, GLuint, GLenum, GLint*) \
    X(void, GetProgramInfoLog, GLuint, GLsizei, GLsizei*, char*) \
    X(void, DeleteProgram, GLuint) \
    X(void, UseProgram, GLuint) \
    X(GLint, GetUniformLocation, GLuint, const char*) \
    X(void, Uniform1i, GLint, GLint) \
    X(void, Uniform2f, GLint, GLfloat, GLfloat) \
    X(void, GenVertexArrays, GLsizei, GLuint*) \
    X(void, BindVertexArray, GLuint) \
    X(void, DeleteVertexArrays, GLsizei, const GLuint*) \
    X(void, GenBuffers, GLsizei, GLuint*) \
    X(void, BindBuffer, GLenum, GLuint) \
    X(void, DeleteBuffers, GLsizei, const GLuint*) \
    X(void, BufferData, GLenum, std::ptrdiff_t, const void*, GLenum) \
    X(void, EnableVertexAttribArray, GLuint) \
    X(void, VertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void*) \
    X(void, ActiveTexture, GLenum)

#define NOVA_TIMER_GL(X) \
    X(void, GenQueries, GLsizei, GLuint*) \
    X(void, BeginQuery, GLenum, GLuint) \
    X(void, EndQuery, GLenum) \
    X(void, DeleteQueries, GLsizei, const GLuint*) \
    X(void, GetQueryObjectiv, GLuint, GLenum, GLint*) \
    X(void, GetQueryObjectui64v, GLuint, GLenum, std::uint64_t*)

#define DECLARE(result, name, ...) result (NOVA_GL_CALL* name)(__VA_ARGS__) = nullptr;
#define LOAD(result, name, ...) if (!load(name, "gl" #name)) return false;

struct CoreGl {
    NOVA_CORE_GL(DECLARE)
    bool initialize() { NOVA_CORE_GL(LOAD) return true; }
};

struct TimerGl {
    NOVA_TIMER_GL(DECLARE)
    bool initialize() { NOVA_TIMER_GL(LOAD) return true; }
};

#undef DECLARE
#undef LOAD
#undef NOVA_CORE_GL
#undef NOVA_TIMER_GL
#undef NOVA_GL_CALL

struct GlTexture final : TextureStorage {
    GLFWwindow* context = nullptr;

    void destroy() {
        if (id && glfwGetCurrentContext() == context) glDeleteTextures(1, &id);
        id = 0;
    }
    ~GlTexture() override { destroy(); }
};

class PixelUnpack {
public:
    PixelUnpack() {
        for (std::size_t i = 0; i < names.size(); ++i) {
            glGetIntegerv(names[i], &previous[i]);
            glPixelStorei(names[i], i == 0 ? 1 : 0);
        }
    }
    ~PixelUnpack() {
        for (std::size_t i = 0; i < names.size(); ++i) glPixelStorei(names[i], previous[i]);
    }
private:
    static constexpr std::array<GLenum, 4> names{
        GL_UNPACK_ALIGNMENT, GL_UNPACK_ROW_LENGTH, GL_UNPACK_SKIP_PIXELS, GL_UNPACK_SKIP_ROWS
    };
    std::array<GLint, names.size()> previous{};
};

void scissor(Rect clip, FrameSize size) {
    const float sx = size.pixelWidth / size.width, sy = size.pixelHeight / size.height;
    const int left = static_cast<int>(std::floor(clip.x * sx));
    const int right = static_cast<int>(std::ceil((clip.x + clip.width) * sx));
    const int top = static_cast<int>(std::floor(clip.y * sy));
    const int bottom = static_cast<int>(std::ceil((clip.y + clip.height) * sy));
    glScissor(left, size.pixelHeight - bottom, right - left, bottom - top);
}

class GlDevice final : public RenderDevice {
public:
    explicit GlDevice(bool useCore) : core(useCore), context(glfwGetCurrentContext()) {}

    bool initialize() {
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
        if (core && (!gl.initialize() || !initializeCore())) return false;
        const bool supportsTimers = core || glfwExtensionSupported("GL_ARB_timer_query")
            || glfwGetWindowAttrib(context, GLFW_CONTEXT_VERSION_MAJOR) > 3
            || (glfwGetWindowAttrib(context, GLFW_CONTEXT_VERSION_MAJOR) == 3
                && glfwGetWindowAttrib(context, GLFW_CONTEXT_VERSION_MINOR) >= 3);
        if (supportsTimers && timer.initialize()) {
            timer.GenQueries(static_cast<GLsizei>(queries.size()), queries.data());
        }
        return true;
    }

    ~GlDevice() override {
        for (auto& [id, weak] : textures) {
            if (const auto texture = weak.lock()) texture->destroy();
        }
        if (glfwGetCurrentContext() != context) return;
        if (queries[0]) timer.DeleteQueries(static_cast<GLsizei>(queries.size()), queries.data());
        if (buffers[0] || buffers[1]) gl.DeleteBuffers(2, buffers.data());
        if (vao) gl.DeleteVertexArrays(1, &vao);
        if (program) gl.DeleteProgram(program);
    }

    Texture allocate(int width, int height, TextureFormat format, const unsigned char* data) override {
        if (width > maxTextureSize || height > maxTextureSize || glfwGetCurrentContext() != context) return {};
        auto texture = std::make_shared<GlTexture>();
        texture->context = context;
        texture->width = width;
        texture->height = height;
        texture->format = format;
        glGenTextures(1, &texture->id);
        if (!texture->id) return {};
        PixelUnpack unpack;
        glBindTexture(GL_TEXTURE_2D, texture->id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, clampToEdge);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, clampToEdge);
        const GLint internal = format == TextureFormat::Rgba ? GL_RGBA8 : core ? red8 : GL_ALPHA8;
        glTexImage2D(GL_TEXTURE_2D, 0, internal, width, height, 0, uploadFormat(format), GL_UNSIGNED_BYTE, data);
        if (glGetError() != GL_NO_ERROR) return {};
        textures[texture->id] = texture;
        if (++allocations % 128 == 0) std::erase_if(textures, [](const auto& entry) { return entry.second.expired(); });
        return texture;
    }

    bool update(const Texture& texture, int x, int y, int width, int height,
        const unsigned char* pixels) override {
        if (glfwGetCurrentContext() != context) return false;
        PixelUnpack unpack;
        glBindTexture(GL_TEXTURE_2D, texture->id);
        glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, uploadFormat(texture->format),
            GL_UNSIGNED_BYTE, pixels);
        return glGetError() == GL_NO_ERROR;
    }

    void submit(const DrawLayers& layers, FrameSize size, Color background,
        bool profile, RendererStats& stats) override {
        if (profile) stats.liveTextures = std::count_if(textures.begin(), textures.end(), [](const auto& p){return !p.second.expired();});
        const bool timing = profile && beginTimer(stats);
        glViewport(0, 0, size.pixelWidth, size.pixelHeight);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_STENCIL_TEST);
        glClearColor(background.r, background.g, background.b, background.a);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_SCISSOR_TEST);

        if (core) submitCore(layers, size, stats);
        else submitLegacy(layers, size, stats);

        glDisable(GL_SCISSOR_TEST);
        if (timing) {
            timer.EndQuery(timeElapsed);
            pending[timerIndex] = true;
            timerIndex = (timerIndex + 1) % queries.size();
        }
    }

private:
    GLenum uploadFormat(TextureFormat format) const {
        return format == TextureFormat::Rgba ? GL_RGBA : core ? GL_RED : GL_ALPHA;
    }

    GLuint compile(GLenum type, const char* source) {
        const GLuint shader = gl.CreateShader(type);
        if (!shader) return 0;
        gl.ShaderSource(shader, 1, &source, nullptr);
        gl.CompileShader(shader);
        GLint ok = 0;
        gl.GetShaderiv(shader, compileStatus, &ok);
        if (ok) return shader;
        GLint length = 0;
        gl.GetShaderiv(shader, infoLogLength, &length);
        std::string log(std::max(length, 1), '\0');
        gl.GetShaderInfoLog(shader, length, nullptr, log.data());
        std::fprintf(stderr, "NovaGUI shader compilation failed: %s\n", log.c_str());
        gl.DeleteShader(shader);
        return 0;
    }

    bool initializeCore() {
        const char* vertex = R"GLSL(#version 330 core
layout(location = 0) in vec2 position;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 color;
layout(location = 3) in float vertexMaterial;
uniform vec2 logicalSize;
out vec2 texCoord;
out vec4 tint;
flat out int material;
void main() {
    vec2 p = position / logicalSize;
    gl_Position = vec4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);
    texCoord = uv;
    tint = color;
    material = int(vertexMaterial);
}
)GLSL";
        const char* fragment = R"GLSL(#version 330 core
in vec2 texCoord;
in vec4 tint;
flat in int material;
uniform sampler2D image;
out vec4 outputColor;
void main() {
    if (material == 0) outputColor = tint;
    else {
        vec4 sampleColor = texture(image, texCoord);
        outputColor = material == 1 ? tint * sampleColor : vec4(tint.rgb, tint.a * sampleColor.r);
    }
}
)GLSL";
        const auto vs = compile(vertexShader, vertex), fs = compile(fragmentShader, fragment);
        if (vs && fs) {
            program = gl.CreateProgram();
            if (program) {
                gl.AttachShader(program, vs);
                gl.AttachShader(program, fs);
                gl.LinkProgram(program);
            }
        }
        if (vs) gl.DeleteShader(vs);
        if (fs) gl.DeleteShader(fs);
        if (!program) return false;
        GLint linked = 0;
        gl.GetProgramiv(program, linkStatus, &linked);
        if (!linked) {
            GLint length = 0;
            gl.GetProgramiv(program, infoLogLength, &length);
            std::string log(std::max(length, 1), '\0');
            gl.GetProgramInfoLog(program, length, nullptr, log.data());
            std::fprintf(stderr, "NovaGUI shader linking failed: %s\n", log.c_str());
            return false;
        }

        logicalSize = gl.GetUniformLocation(program, "logicalSize");
        gl.UseProgram(program);
        gl.Uniform1i(gl.GetUniformLocation(program, "image"), 0);
        gl.UseProgram(0);
        gl.GenVertexArrays(1, &vao);
        gl.GenBuffers(2, buffers.data());
        if (!vao || !buffers[0] || !buffers[1]) return false;
        gl.BindVertexArray(vao);
        gl.BindBuffer(arrayBuffer, buffers[0]);
        gl.BindBuffer(elementBuffer, buffers[1]);
        attribute(0, 2, offsetof(Vertex, position));
        attribute(1, 2, offsetof(Vertex, uv));
        attribute(2, 4, offsetof(Vertex, color));
        attribute(3, 1, offsetof(Vertex, material));
        gl.BindVertexArray(0);
        return glGetError() == GL_NO_ERROR;
    }

    void attribute(GLuint index, int components, std::size_t offset) {
        gl.EnableVertexAttribArray(index);
        gl.VertexAttribPointer(index, components, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<const void*>(offset));
    }

    bool beginTimer(RendererStats& stats) {
        if (!queries[0]) return false;
        // Poll in submission order so a late frame never replaces a newer sample.
        for (std::size_t i = 0; i < queries.size(); ++i) {
            const auto index = (timerIndex + i) % queries.size();
            if (!pending[index]) continue;
            GLint available = 0;
            timer.GetQueryObjectiv(queries[index], queryAvailable, &available);
            if (!available) break;
            std::uint64_t elapsed = 0;
            timer.GetQueryObjectui64v(queries[index], queryResult, &elapsed);
            lastGpuMs = elapsed / 1'000'000.0;
            pending[index] = false;
        }
        stats.gpuMs = lastGpuMs;
        if (pending[timerIndex]) return false;
        timer.BeginQuery(timeElapsed, queries[timerIndex]);
        return true;
    }

    static void count(const DrawList& list, RendererStats& stats) {
        stats.vertices += list.vertices.size();
        stats.triangles += list.indices.size() / 3;
    }

    void submitCore(const DrawLayers& layers, FrameSize size, RendererStats& stats) {
        gl.UseProgram(program);
        gl.Uniform2f(logicalSize, size.width, size.height);
        gl.ActiveTexture(texture0);
        gl.BindVertexArray(vao);
        gl.BindBuffer(arrayBuffer, buffers[0]);
        for (const auto& list : layers) {
            if (list.commands.empty()) continue;
            const auto vertices = list.vertices.size() * sizeof(Vertex);
            const auto indices = list.indices.size() * sizeof(std::uint32_t);
            gl.BufferData(arrayBuffer, vertices, list.vertices.data(), streamDraw);
            gl.BufferData(elementBuffer, indices, list.indices.data(), streamDraw);
            stats.uploadedBytes += vertices + indices;
            count(list, stats);
            for (std::size_t i = 0; i < list.commands.size();) {
                const auto& first = list.commands[i++];
                auto texture = first.texture.get();
                auto indexCount = first.indexCount;
                while (i < list.commands.size()) {
                    const auto& next = list.commands[i];
                    const auto a = first.clip, b = next.clip;
                    if (a.x != b.x || a.y != b.y || a.width != b.width || a.height != b.height
                        || (texture && next.texture && texture != next.texture.get())) break;
                    if (!texture) texture = next.texture.get();
                    indexCount += next.indexCount;
                    ++i;
                }
                scissor(first.clip, size);
                glBindTexture(GL_TEXTURE_2D, texture ? texture->id : 0);
                glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indexCount), GL_UNSIGNED_INT,
                    reinterpret_cast<const void*>(first.firstIndex * sizeof(std::uint32_t)));
                ++stats.drawCalls;
            }
        }
        gl.BindVertexArray(0);
        gl.UseProgram(0);
    }

    static void submitLegacy(const DrawLayers& layers, FrameSize size, RendererStats& stats) {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, size.width, size.height, 0, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        for (const auto& list : layers) {
            count(list, stats);
            stats.drawCalls += list.commands.size();
            for (const auto& command : list.commands) {
                scissor(command.clip, size);
                if (command.texture) {
                    glEnable(GL_TEXTURE_2D);
                    glBindTexture(GL_TEXTURE_2D, command.texture->id);
                } else {
                    glDisable(GL_TEXTURE_2D);
                }
                glBegin(GL_TRIANGLES);
                for (const auto index : std::span(list.indices).subspan(command.firstIndex, command.indexCount)) {
                    const auto& v = list.vertices[index];
                    glColor4f(v.color.r, v.color.g, v.color.b, v.color.a);
                    glTexCoord2f(v.uv.x, v.uv.y);
                    glVertex2f(v.position.x, v.position.y);
                }
                glEnd();
            }
        }
        glDisable(GL_TEXTURE_2D);
    }

    bool core;
    GLFWwindow* context;
    CoreGl gl;
    TimerGl timer;
    GLint maxTextureSize = 0, logicalSize = -1;
    GLuint program = 0, vao = 0;
    std::array<GLuint, 2> buffers{};
    std::array<GLuint, 4> queries{};
    std::array<bool, 4> pending{};
    std::size_t timerIndex = 0, allocations = 0;
    double lastGpuMs = -1;
    std::map<GLuint, std::weak_ptr<GlTexture>> textures;
};
}

std::unique_ptr<RenderDevice> createOpenGlDevice(RendererBackend backend) {
    if (!glfwGetCurrentContext()) return {};
    auto device = std::make_unique<GlDevice>(backend == RendererBackend::Core);
    if (!device->initialize()) return {};
    return device;
}

void applyLegacyColor(const Color& color) { glColor4f(color.r, color.g, color.b, color.a); }
}
