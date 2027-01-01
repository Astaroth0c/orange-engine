#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "core/Log.hpp"
#include "render/RenderBackend.hpp"
#include "render/gl/GLMin.h"

#include <string>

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

const char* vertexSource =
    "#version 330 core\n"
    "layout(location = 0) in vec2 position;\n"
    "void main() { gl_Position = vec4(position, 0.0, 1.0); }\n";

const char* fragmentSource =
    "#version 330 core\n"
    "out vec4 color;\n"
    "void main() { color = vec4(1.0, 0.5, 0.1, 1.0); }\n";

class OpenGLBackend final : public IRenderBackend {
public:
    ~OpenGLBackend() override {
        if (vbo_ != 0) glDeleteBuffers(1, &vbo_);
        if (vao_ != 0) glDeleteVertexArrays(1, &vao_);
        if (program_ != 0) glDeleteProgram(program_);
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

        GLuint vs = compileShader(GL_VERTEX_SHADER, vertexSource, error);
        if (vs == 0) return false;
        GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentSource, error);
        if (fs == 0) {
            glDeleteShader(vs);
            return false;
        }

        program_ = glCreateProgram();
        glAttachShader(program_, vs);
        glAttachShader(program_, fs);
        glLinkProgram(program_);
        glDeleteShader(vs);
        glDeleteShader(fs);

        GLint status = 0;
        glGetProgramiv(program_, GL_LINK_STATUS, &status);
        if (status == 0) {
            char infoLog[512] = {};
            GLsizei length = 0;
            glGetProgramInfoLog(program_, 512, &length, infoLog);
            error = std::string("program link error: ") + infoLog;
            return false;
        }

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

    void endFrame(GLFWwindow* window) override {
        glfwSwapBuffers(window);
        if (glGetError() != GL_NO_ERROR) error_ = true;
    }

    bool hasError() const override { return error_; }

private:
    GLuint program_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    bool error_ = false;
};

}

IRenderBackend* createOpenGLBackend() {
    return new OpenGLBackend();
}

}
