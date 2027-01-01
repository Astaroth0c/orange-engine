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
inline constexpr GLenum GL_DYNAMIC_DRAW = 0x88E8;
inline constexpr GLenum GL_FLOAT = 0x1406;
inline constexpr GLenum GL_TEXTURE_2D = 0x0DE1;
inline constexpr GLenum GL_RGBA = 0x1908;
inline constexpr GLenum GL_UNSIGNED_BYTE = 0x1401;
inline constexpr GLenum GL_TEXTURE_MIN_FILTER = 0x2801;
inline constexpr GLenum GL_TEXTURE_MAG_FILTER = 0x2800;
inline constexpr GLenum GL_TEXTURE_WRAP_S = 0x2802;
inline constexpr GLenum GL_TEXTURE_WRAP_T = 0x2803;
inline constexpr GLenum GL_LINEAR = 0x2601;
inline constexpr GLenum GL_CLAMP_TO_EDGE = 0x812F;
inline constexpr GLenum GL_BLEND = 0x0BE2;
inline constexpr GLenum GL_SRC_ALPHA = 0x0302;
inline constexpr GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303;
inline constexpr GLenum GL_UNPACK_ALIGNMENT = 0x0CF5;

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
using PFNGLGENTEXTURESPROC = void (ORANGE_GL_API*)(GLsizei, GLuint*);
using PFNGLBINDTEXTUREPROC = void (ORANGE_GL_API*)(GLenum, GLuint);
using PFNGLTEXIMAGE2DPROC = void (ORANGE_GL_API*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
using PFNGLTEXPARAMETERIPROC = void (ORANGE_GL_API*)(GLenum, GLenum, GLint);
using PFNGLPIXELSTOREIPROC = void (ORANGE_GL_API*)(GLenum, GLint);
using PFNGLDELETETEXTURESPROC = void (ORANGE_GL_API*)(GLsizei, const GLuint*);
using PFNGLENABLEPROC = void (ORANGE_GL_API*)(GLenum);
using PFNGLBLENDFUNCPROC = void (ORANGE_GL_API*)(GLenum, GLenum);

}
