#pragma once

#include <cstddef>

#if defined(_WIN32)
#define ORANGE_GL_API __stdcall
#else
#define ORANGE_GL_API
#endif

namespace orange::render::gl {

using GLenum = unsigned int;
using GLboolean = unsigned char;
using GLbitfield = unsigned int;
using GLint = int;
using GLsizei = int;
using GLuint = unsigned int;
using GLfloat = float;
using GLchar = char;
using GLubyte = unsigned char;
using GLsizeiptr = std::ptrdiff_t;

inline constexpr GLboolean GL_FALSE = 0;
inline constexpr GLenum GL_NO_ERROR = 0;
inline constexpr GLenum GL_TRIANGLES = 0x0004;
inline constexpr GLbitfield GL_COLOR_BUFFER_BIT = 0x00004000;
inline constexpr GLenum GL_RENDERER = 0x1F01;
inline constexpr GLenum GL_VERSION = 0x1F02;
inline constexpr GLenum GL_VERTEX_SHADER = 0x8B31;
inline constexpr GLenum GL_FRAGMENT_SHADER = 0x8B30;
inline constexpr GLenum GL_COMPILE_STATUS = 0x8B81;
inline constexpr GLenum GL_LINK_STATUS = 0x8B82;
inline constexpr GLenum GL_ARRAY_BUFFER = 0x8892;
inline constexpr GLenum GL_STATIC_DRAW = 0x88E4;
inline constexpr GLenum GL_FLOAT = 0x1406;

using PFNGLGETSTRINGPROC = const GLubyte* (ORANGE_GL_API*)(GLenum);
using PFNGLGETERRORPROC = GLenum (ORANGE_GL_API*)();
using PFNGLVIEWPORTPROC = void (ORANGE_GL_API*)(GLint, GLint, GLsizei, GLsizei);
using PFNGLCLEARCOLORPROC = void (ORANGE_GL_API*)(GLfloat, GLfloat, GLfloat, GLfloat);
using PFNGLCLEARPROC = void (ORANGE_GL_API*)(GLbitfield);
using PFNGLCREATESHADERPROC = GLuint (ORANGE_GL_API*)(GLenum);
using PFNGLSHADERSOURCEPROC = void (ORANGE_GL_API*)(GLuint, GLsizei, const GLchar* const*, const GLint*);
using PFNGLCOMPILESHADERPROC = void (ORANGE_GL_API*)(GLuint);
using PFNGLGETSHADERIVPROC = void (ORANGE_GL_API*)(GLuint, GLenum, GLint*);
using PFNGLGETSHADERINFOLOGPROC = void (ORANGE_GL_API*)(GLuint, GLsizei, GLsizei*, GLchar*);
using PFNGLDELETESHADERPROC = void (ORANGE_GL_API*)(GLuint);
using PFNGLCREATEPROGRAMPROC = GLuint (ORANGE_GL_API*)();
using PFNGLATTACHSHADERPROC = void (ORANGE_GL_API*)(GLuint, GLuint);
using PFNGLLINKPROGRAMPROC = void (ORANGE_GL_API*)(GLuint);
using PFNGLGETPROGRAMIVPROC = void (ORANGE_GL_API*)(GLuint, GLenum, GLint*);
using PFNGLGETPROGRAMINFOLOGPROC = void (ORANGE_GL_API*)(GLuint, GLsizei, GLsizei*, GLchar*);
using PFNGLUSEPROGRAMPROC = void (ORANGE_GL_API*)(GLuint);
using PFNGLDELETEPROGRAMPROC = void (ORANGE_GL_API*)(GLuint);
using PFNGLGENVERTEXARRAYSPROC = void (ORANGE_GL_API*)(GLsizei, GLuint*);
using PFNGLBINDVERTEXARRAYPROC = void (ORANGE_GL_API*)(GLuint);
using PFNGLDELETEVERTEXARRAYSPROC = void (ORANGE_GL_API*)(GLsizei, const GLuint*);
using PFNGLGENBUFFERSPROC = void (ORANGE_GL_API*)(GLsizei, GLuint*);
using PFNGLBINDBUFFERPROC = void (ORANGE_GL_API*)(GLenum, GLuint);
using PFNGLBUFFERDATAPROC = void (ORANGE_GL_API*)(GLenum, GLsizeiptr, const void*, GLenum);
using PFNGLDELETEBUFFERSPROC = void (ORANGE_GL_API*)(GLsizei, const GLuint*);
using PFNGLENABLEVERTEXATTRIBARRAYPROC = void (ORANGE_GL_API*)(GLuint);
using PFNGLVERTEXATTRIBPOINTERPROC = void (ORANGE_GL_API*)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
using PFNGLDRAWARRAYSPROC = void (ORANGE_GL_API*)(GLenum, GLint, GLsizei);

}
