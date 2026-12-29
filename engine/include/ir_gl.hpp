#ifndef IR_GL_HPP
#define IR_GL_HPP

#if defined(__ANDROID__)
#include <GLES3/gl3.h>
#define IR_GLES 1
#else
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES 1
#endif
#include <GL/gl.h>
#include <GL/glext.h>
#define IR_GLES 0
#endif

#endif
