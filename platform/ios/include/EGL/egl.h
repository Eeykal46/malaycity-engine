// C/C++, platform/ios/include/EGL/egl.h, iOS arm64.
// iOS tiada EGL (Apple guna EAGL, SDL uruskan). Header ni cuma jenis + fungsi yang unit GTA sebut
// (RQES2.h, RQES2State.cpp). Fungsi ditakrif dalam lapisan iOS (langkah 2), bukan di sini.
// Nilai EGL_* dari Khronos egl.h; CI semak lawan salinan Khronos dalam Android NDK (tools/ci/check_gl_tokens.py).
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t EGLint;
typedef unsigned int EGLBoolean;
typedef void *EGLDisplay;
typedef void *EGLContext;
typedef void *EGLSurface;
typedef void *EGLConfig;
typedef void *EGLNativeDisplayType;
typedef void (*__eglMustCastToProperFunctionPointerType)(void);

#define EGLAPI
#define EGLAPIENTRY
#define EGLAPIENTRYP EGLAPIENTRY *

#define EGL_DEFAULT_DISPLAY ((EGLNativeDisplayType)0)
#define EGL_NO_DISPLAY ((EGLDisplay)0)
#define EGL_NO_CONTEXT ((EGLContext)0)
#define EGL_NO_SURFACE ((EGLSurface)0)

#define EGL_FALSE 0
#define EGL_TRUE 1
#define EGL_VENDOR 0x3053
#define EGL_VERSION 0x3054
#define EGL_EXTENSIONS 0x3055

__eglMustCastToProperFunctionPointerType eglGetProcAddress(const char *procname);
EGLDisplay eglGetDisplay(EGLNativeDisplayType display_id);
const char *eglQueryString(EGLDisplay dpy, EGLint name);

#ifdef __cplusplus
}
#endif
