#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "core/Log.hpp"
#include "render/RenderBackend.hpp"
#include "render/gl/GLMin.h"

#include <cmath>
#include <string>
#include <vector>

namespace orange::render::gl {

PFNGLGETSTRINGPROC glGetString = nullptr;
PFNGLGETERRORPROC glGetError = nullptr;
PFNGLVIEWPORTPROC glViewport = nullptr;
PFNGLCLEARCOLORPROC glClearColor = nullptr;
PFNGLCLEARPROC glClear = nullptr;
PFNGLCREATESHADERPROC glCreateShader = nullptr;
PFNGLSHADERSOURCEPROC glShaderSource = nullptr;
PFNGLCOMPILESHADERPROC glCompileShader = nullptr;
PFNGLGETSHADERIVPROC glGetShaderiv = nullptr;
PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog = nullptr;
PFNGLDELETESHADERPROC glDeleteShader = nullptr;
PFNGLCREATEPROGRAMPROC glCreateProgram = nullptr;
PFNGLATTACHSHADERPROC glAttachShader = nullptr;
PFNGLLINKPROGRAMPROC glLinkProgram = nullptr;
PFNGLGETPROGRAMIVPROC glGetProgramiv = nullptr;
PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog = nullptr;
PFNGLUSEPROGRAMPROC glUseProgram = nullptr;
PFNGLDELETEPROGRAMPROC glDeleteProgram = nullptr;
PFNGLGENVERTEXARRAYSPROC glGenVertexArrays = nullptr;
PFNGLBINDVERTEXARRAYPROC glBindVertexArray = nullptr;
PFNGLDELETEVERTEXARRAYSPROC glDeleteVertexArrays = nullptr;
PFNGLGENBUFFERSPROC glGenBuffers = nullptr;
PFNGLBINDBUFFERPROC glBindBuffer = nullptr;
PFNGLBUFFERDATAPROC glBufferData = nullptr;
PFNGLDELETEBUFFERSPROC glDeleteBuffers = nullptr;
PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray = nullptr;
PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer = nullptr;
PFNGLDRAWARRAYSPROC glDrawArrays = nullptr;
PFNGLGENTEXTURESPROC glGenTextures = nullptr;
PFNGLBINDTEXTUREPROC glBindTexture = nullptr;
PFNGLTEXIMAGE2DPROC glTexImage2D = nullptr;
PFNGLTEXPARAMETERIPROC glTexParameteri = nullptr;
PFNGLPIXELSTOREIPROC glPixelStorei = nullptr;
PFNGLDELETETEXTURESPROC glDeleteTextures = nullptr;
PFNGLENABLEPROC glEnable = nullptr;
PFNGLBLENDFUNCPROC glBlendFunc = nullptr;

}

namespace orange::render {

namespace {

using namespace gl;

template <typename T>
bool loadOne(T& proc, const char* name) {
    proc = reinterpret_cast<T>(glfwGetProcAddress(name));
    return proc != nullptr;
}

bool loadAll() {
    bool ok = true;
    ok &= loadOne(glGetString, "glGetString");
    ok &= loadOne(glGetError, "glGetError");
    ok &= loadOne(glViewport, "glViewport");
    ok &= loadOne(glClearColor, "glClearColor");
    ok &= loadOne(glClear, "glClear");
    ok &= loadOne(glCreateShader, "glCreateShader");
    ok &= loadOne(glShaderSource, "glShaderSource");
    ok &= loadOne(glCompileShader, "glCompileShader");
    ok &= loadOne(glGetShaderiv, "glGetShaderiv");
    ok &= loadOne(glGetShaderInfoLog, "glGetShaderInfoLog");
    ok &= loadOne(glDeleteShader, "glDeleteShader");
    ok &= loadOne(glCreateProgram, "glCreateProgram");
    ok &= loadOne(glAttachShader, "glAttachShader");
    ok &= loadOne(glLinkProgram, "glLinkProgram");
    ok &= loadOne(glGetProgramiv, "glGetProgramiv");
    ok &= loadOne(glGetProgramInfoLog, "glGetProgramInfoLog");
    ok &= loadOne(glUseProgram, "glUseProgram");
    ok &= loadOne(glDeleteProgram, "glDeleteProgram");
    ok &= loadOne(glGenVertexArrays, "glGenVertexArrays");
    ok &= loadOne(glBindVertexArray, "glBindVertexArray");
    ok &= loadOne(glDeleteVertexArrays, "glDeleteVertexArrays");
    ok &= loadOne(glGenBuffers, "glGenBuffers");
    ok &= loadOne(glBindBuffer, "glBindBuffer");
    ok &= loadOne(glBufferData, "glBufferData");
    ok &= loadOne(glDeleteBuffers, "glDeleteBuffers");
    ok &= loadOne(glEnableVertexAttribArray, "glEnableVertexAttribArray");
    ok &= loadOne(glVertexAttribPointer, "glVertexAttribPointer");
    ok &= loadOne(glDrawArrays, "glDrawArrays");
    ok &= loadOne(glGenTextures, "glGenTextures");
    ok &= loadOne(glBindTexture, "glBindTexture");
    ok &= loadOne(glTexImage2D, "glTexImage2D");
    ok &= loadOne(glTexParameteri, "glTexParameteri");
    ok &= loadOne(glPixelStorei, "glPixelStorei");
    ok &= loadOne(glDeleteTextures, "glDeleteTextures");
    ok &= loadOne(glEnable, "glEnable");
    ok &= loadOne(glBlendFunc, "glBlendFunc");
    return ok;
}

GLuint compileShader(GLenum type, const char* source, std::string& error) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint status = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status == 0) {
        char infoLog[512] = {};
        GLsizei length = 0;
        glGetShaderInfoLog(shader, 512, &length, infoLog);
        error = std::string("shader compile error: ") + infoLog;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint linkProgram(const char* vertexSource, const char* fragmentSource, std::string& error) {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexSource, error);
    if (vs == 0) return 0;
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentSource, error);
    if (fs == 0) {
        glDeleteShader(vs);
        return 0;
    }
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint status = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    if (status == 0) {
        char infoLog[512] = {};
        GLsizei length = 0;
        glGetProgramInfoLog(program, 512, &length, infoLog);
        error = std::string("program link error: ") + infoLog;
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

const char* triangleVertexSource =
    "#version 330 core\n"
    "layout(location = 0) in vec2 position;\n"
    "void main() { gl_Position = vec4(position, 0.0, 1.0); }\n";

const char* triangleFragmentSource =
    "#version 330 core\n"
    "out vec4 color;\n"
    "void main() { color = vec4(1.0, 0.5, 0.1, 1.0); }\n";

const char* overlayVertexSource =
    "#version 330 core\n"
    "layout(location = 0) in vec2 position;\n"
    "layout(location = 1) in vec2 uv;\n"
    "layout(location = 2) in vec4 color;\n"
    "layout(location = 3) in float useTexture;\n"
    "out vec2 vUv;\n"
    "out vec4 vColor;\n"
    "out float vUseTexture;\n"
    "void main() {\n"
    "    vUv = uv;\n"
    "    vColor = color;\n"
    "    vUseTexture = useTexture;\n"
    "    gl_Position = vec4(position, 0.0, 1.0);\n"
    "}\n";

const char* overlayFragmentSource =
    "#version 330 core\n"
    "in vec2 vUv;\n"
    "in vec4 vColor;\n"
    "in float vUseTexture;\n"
    "out vec4 color;\n"
    "uniform sampler2D tex;\n"
    "void main() {\n"
    "    vec4 t = texture(tex, vUv);\n"
    "    color = mix(vColor, t * vColor, vUseTexture);\n"
    "}\n";

constexpr int floatsPerVertex = 9;

class OpenGLBackend final : public IRenderBackend {
public:
    ~OpenGLBackend() override {
        if (vbo_ != 0) glDeleteBuffers(1, &vbo_);
        if (vao_ != 0) glDeleteVertexArrays(1, &vao_);
        if (program_ != 0) glDeleteProgram(program_);
        if (overlayVbo_ != 0) glDeleteBuffers(1, &overlayVbo_);
        if (overlayVao_ != 0) glDeleteVertexArrays(1, &overlayVao_);
        if (overlayProgram_ != 0) glDeleteProgram(overlayProgram_);
    }

    const char* name() const override { return "OpenGL"; }

    bool initialize(GLFWwindow* window, std::string& error) override {
        glfwMakeContextCurrent(window);
        if (!loadAll()) {
            error = "failed to load OpenGL function pointers";
            return false;
        }

        const GLubyte* renderer = glGetString(GL_RENDERER);
        log(LogLevel::Info, std::string("OpenGL renderer: ") +
            (renderer != nullptr ? reinterpret_cast<const char*>(renderer) : "unknown"));

        program_ = linkProgram(triangleVertexSource, triangleFragmentSource, error);
        if (program_ == 0) return false;

        const float vertices[] = {
            -0.6f, -0.6f,
             0.6f, -0.6f,
             0.0f,  0.6f,
        };
        glGenVertexArrays(1, &vao_);
        glBindVertexArray(vao_);
        glGenBuffers(1, &vbo_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        overlayProgram_ = linkProgram(overlayVertexSource, overlayFragmentSource, error);
        if (overlayProgram_ == 0) return false;

        glGenVertexArrays(1, &overlayVao_);
        glBindVertexArray(overlayVao_);
        glGenBuffers(1, &overlayVbo_);
        glBindBuffer(GL_ARRAY_BUFFER, overlayVbo_);
        const GLsizei stride = floatsPerVertex * sizeof(float);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, nullptr);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (const void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride, (const void*)(4 * sizeof(float)));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride, (const void*)(8 * sizeof(float)));
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        if (glGetError() != GL_NO_ERROR) {
            error = "OpenGL error during initialization";
            return false;
        }
        return true;
    }

    void beginFrame(const ClearColor& color) override {
        GLFWwindow* window = glfwGetCurrentContext();
        int width = 0;
        int height = 0;
        if (window != nullptr) glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(color.r, color.g, color.b, color.a);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    void drawSmokeTriangle() override {
        glUseProgram(program_);
        glBindVertexArray(vao_);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }

    void beginOverlay(int width, int height) override {
        overlayWidth_ = width > 0 ? width : 1;
        overlayHeight_ = height > 0 ? height : 1;
        overlayVertices_.clear();
        batchTexture_ = 0;
    }

    void drawRect(float x, float y, float w, float h, const Color& color) override {
        pushQuad(x, y, w, h, 0.0f, 0.0f, 0.0f, 0.0f, color, 0.0f);
    }

    TextureHandle createTexture(int width, int height, const unsigned char* rgbaPixels) override {
        GLuint texture = 0;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgbaPixels);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        return texture;
    }

    void destroyTexture(TextureHandle texture) override {
        GLuint t = texture;
        glDeleteTextures(1, &t);
    }

    void drawTexturedRect(TextureHandle texture, float x, float y, float w, float h,
                          float u0, float v0, float u1, float v1) override {
        if (texture != batchTexture_ && !overlayVertices_.empty()) flushOverlay();
        if (overlayVertices_.empty()) batchTexture_ = texture;
        pushQuad(x, y, w, h, u0, v0, u1, v1, Color{1.0f, 1.0f, 1.0f, 1.0f}, 1.0f);
    }

    void drawTexturedRectRotated(TextureHandle texture, float cx, float cy, float w, float h,
                                 float rotationDeg, float u0, float v0, float u1, float v1) override {
        if (texture != batchTexture_ && !overlayVertices_.empty()) flushOverlay();
        if (overlayVertices_.empty()) batchTexture_ = texture;
        const float rad = rotationDeg * 3.14159265f / 180.0f;
        const float cosValue = std::cos(rad);
        const float sinValue = std::sin(rad);
        const float hw = w / 2.0f;
        const float hh = h / 2.0f;
        float xs[4];
        float ys[4];
        const float localX[4] = {-hw, hw, hw, -hw};
        const float localY[4] = {-hh, -hh, hh, hh};
        for (int i = 0; i < 4; ++i) {
            xs[i] = cx + localX[i] * cosValue - localY[i] * sinValue;
            ys[i] = cy + localX[i] * sinValue + localY[i] * cosValue;
        }
        const float us[4] = {u0, u1, u1, u0};
        const float vs[4] = {v0, v0, v1, v1};
        const int order[6] = {0, 1, 2, 0, 2, 3};
        const Color white{1.0f, 1.0f, 1.0f, 1.0f};
        for (int i = 0; i < 6; ++i) {
            const int idx = order[i];
            pushVertex(xs[idx], ys[idx], us[idx], vs[idx], white, 1.0f);
        }
    }

    void endFrame(GLFWwindow* window) override {
        flushOverlay();
        glfwSwapBuffers(window);
        if (glGetError() != GL_NO_ERROR) error_ = true;
    }

    bool hasError() const override { return error_; }

private:
    void pushVertex(float x, float y, float u, float v, const Color& color, float useTexture) {
        const float clipX = (x / (float)overlayWidth_) * 2.0f - 1.0f;
        const float clipY = 1.0f - (y / (float)overlayHeight_) * 2.0f;
        overlayVertices_.push_back(clipX);
        overlayVertices_.push_back(clipY);
        overlayVertices_.push_back(u);
        overlayVertices_.push_back(v);
        overlayVertices_.push_back(color.r);
        overlayVertices_.push_back(color.g);
        overlayVertices_.push_back(color.b);
        overlayVertices_.push_back(color.a);
        overlayVertices_.push_back(useTexture);
    }

    void pushQuad(float x, float y, float w, float h,
                  float u0, float v0, float u1, float v1, const Color& color, float useTexture) {
        pushVertex(x, y, u0, v0, color, useTexture);
        pushVertex(x + w, y, u1, v0, color, useTexture);
        pushVertex(x + w, y + h, u1, v1, color, useTexture);
        pushVertex(x, y, u0, v0, color, useTexture);
        pushVertex(x + w, y + h, u1, v1, color, useTexture);
        pushVertex(x, y + h, u0, v1, color, useTexture);
    }

    void flushOverlay() {
        if (overlayVertices_.empty()) return;
        glUseProgram(overlayProgram_);
        glBindVertexArray(overlayVao_);
        glBindBuffer(GL_ARRAY_BUFFER, overlayVbo_);
        glBufferData(GL_ARRAY_BUFFER,
                     (GLsizeiptr)(overlayVertices_.size() * sizeof(float)),
                     overlayVertices_.data(), GL_DYNAMIC_DRAW);
        if (batchTexture_ != 0) glBindTexture(GL_TEXTURE_2D, batchTexture_);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(overlayVertices_.size() / floatsPerVertex));
        overlayVertices_.clear();
        batchTexture_ = 0;
    }

    GLuint program_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint overlayProgram_ = 0;
    GLuint overlayVao_ = 0;
    GLuint overlayVbo_ = 0;
    int overlayWidth_ = 1;
    int overlayHeight_ = 1;
    std::vector<float> overlayVertices_;
    GLuint batchTexture_ = 0;
    bool error_ = false;
};

}

IRenderBackend* createOpenGLBackend() {
    return new OpenGLBackend();
}

}
