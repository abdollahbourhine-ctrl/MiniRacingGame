// Minimal OpenGL 3.3 core loader (no GLAD/GLEW needed): functions are loaded through GLFW.
#pragma once
#include <cstddef>
#include <GLFW/glfw3.h>   // include with GLFW_INCLUDE_NONE defined first
#ifndef APIENTRY
#define APIENTRY
#endif

typedef unsigned int GLenum, GLbitfield, GLuint;
typedef int GLint, GLsizei;
typedef unsigned char GLboolean;
typedef char GLchar;
typedef float GLfloat;
typedef ptrdiff_t GLsizeiptr;

#define GL_COLOR_BUFFER_BIT 0x00004000
#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_DEPTH_TEST 0x0B71
#define GL_BLEND 0x0BE2
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_POLYGON_OFFSET_FILL 0x8037
#define GL_LINES 0x0001
#define GL_TRIANGLES 0x0004
#define GL_UNSIGNED_INT 0x1405
#define GL_FLOAT 0x1406
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_STATIC_DRAW 0x88E4
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82

#define GL_FUNCS(X) \
  X(void, glClear, (GLbitfield)) \
  X(void, glClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) \
  X(void, glEnable, (GLenum)) \
  X(void, glDisable, (GLenum)) \
  X(void, glBlendFunc, (GLenum, GLenum)) \
  X(void, glDrawArrays, (GLenum, GLint, GLsizei)) \
  X(void, glUniform2f, (GLint, GLfloat, GLfloat)) \
  X(void, glViewport, (GLint, GLint, GLsizei, GLsizei)) \
  X(void, glPolygonOffset, (GLfloat, GLfloat)) \
  X(void, glDrawElements, (GLenum, GLsizei, GLenum, const void*)) \
  X(GLuint, glCreateShader, (GLenum)) \
  X(void, glShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*)) \
  X(void, glCompileShader, (GLuint)) \
  X(void, glGetShaderiv, (GLuint, GLenum, GLint*)) \
  X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*)) \
  X(void, glDeleteShader, (GLuint)) \
  X(GLuint, glCreateProgram, ()) \
  X(void, glAttachShader, (GLuint, GLuint)) \
  X(void, glLinkProgram, (GLuint)) \
  X(void, glGetProgramiv, (GLuint, GLenum, GLint*)) \
  X(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*)) \
  X(void, glUseProgram, (GLuint)) \
  X(GLint, glGetUniformLocation, (GLuint, const GLchar*)) \
  X(void, glUniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat*)) \
  X(void, glUniform3f, (GLint, GLfloat, GLfloat, GLfloat)) \
  X(void, glGenVertexArrays, (GLsizei, GLuint*)) \
  X(void, glBindVertexArray, (GLuint)) \
  X(void, glGenBuffers, (GLsizei, GLuint*)) \
  X(void, glBindBuffer, (GLenum, GLuint)) \
  X(void, glBufferData, (GLenum, GLsizeiptr, const void*, GLenum)) \
  X(void, glEnableVertexAttribArray, (GLuint)) \
  X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*))

#define X(ret, name, args) inline ret (APIENTRY *name) args = nullptr;
GL_FUNCS(X)
#undef X

inline void loadGL() {
#define X(ret, name, args) name = (ret (APIENTRY *) args) glfwGetProcAddress(#name);
  GL_FUNCS(X)
#undef X
}
