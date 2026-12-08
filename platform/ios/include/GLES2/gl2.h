// C/C++, platform/ios/include/GLES2/gl2.h, iOS arm64.
// Source GTA guna nama header Khronos (<GLES2/gl2.h>). Di iOS, OpenGL ES 2 datang dari OpenGLES.framework Apple.
#pragma once

#ifndef GLES_SILENCE_DEPRECATION
#define GLES_SILENCE_DEPRECATION 1
#endif

#include <OpenGLES/ES2/gl.h>

#ifndef GL_APIENTRY
#define GL_APIENTRY
#endif
#ifndef GL_APIENTRYP
#define GL_APIENTRYP GL_APIENTRY *
#endif
