// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/launcher/GpuType.java, Android 5.0+ (API 21).
// Jenis tekstur GPU telefon (konteks EGL luar skrin), dengan pilihan yang sama macam game (batexdb_runtime.cpp): PVR, kemudian DXT
// (GPU ATC pun: ditukar dari DXT), kemudian ETC. Konteks ES 2 yang sama dengan game (os_video.inl). "" = tak diketahui.
package com.eeykal46.malaycity.launcher;

import android.opengl.EGL14;
import android.opengl.EGLConfig;
import android.opengl.EGLContext;
import android.opengl.EGLDisplay;
import android.opengl.EGLSurface;
import android.opengl.GLES20;

final class GpuType {
    private GpuType() {}

    static String detect() {
        EGLDisplay display = EGL14.eglGetDisplay(EGL14.EGL_DEFAULT_DISPLAY);
        EGLContext context = EGL14.EGL_NO_CONTEXT;
        EGLSurface surface = EGL14.EGL_NO_SURFACE;
        int[] version = new int[2], count = new int[1];
        if (!EGL14.eglInitialize(display, version, 0, version, 1)) return "";
        try {
            EGLConfig[] config = new EGLConfig[1];
            int[] wanted = {EGL14.EGL_RENDERABLE_TYPE, EGL14.EGL_OPENGL_ES2_BIT, EGL14.EGL_SURFACE_TYPE, EGL14.EGL_PBUFFER_BIT,
                    EGL14.EGL_NONE};
            if (!EGL14.eglChooseConfig(display, wanted, 0, config, 0, 1, count, 0) || count[0] == 0) return "";
            context = EGL14.eglCreateContext(display, config[0], EGL14.EGL_NO_CONTEXT,
                    new int[] {EGL14.EGL_CONTEXT_CLIENT_VERSION, 2, EGL14.EGL_NONE}, 0);
            surface = EGL14.eglCreatePbufferSurface(display, config[0],
                    new int[] {EGL14.EGL_WIDTH, 1, EGL14.EGL_HEIGHT, 1, EGL14.EGL_NONE}, 0);
            if (!EGL14.eglMakeCurrent(display, surface, surface, context)) return "";
            String ext = GLES20.glGetString(GLES20.GL_EXTENSIONS);
            if (ext == null || ext.isEmpty()) return "";
            if (ext.contains("GL_IMG_texture_compression_pvrtc")) return "pvr";
            if (ext.contains("GL_EXT_texture_compression_dxt1") || ext.contains("GL_EXT_texture_compression_s3tc")
                    || ext.contains("GL_AMD_compressed_ATC_texture")) return "dxt";
            return "etc";
        } catch (IllegalArgumentException e) {  // pemacu lama boleh menolak konfigurasi
            return "";
        } finally {
            // tiada eglTerminate: paparan lalai dikongsi dengan WebView
            EGL14.eglMakeCurrent(display, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_CONTEXT);
            if (surface != EGL14.EGL_NO_SURFACE) EGL14.eglDestroySurface(display, surface);
            if (context != EGL14.EGL_NO_CONTEXT) EGL14.eglDestroyContext(display, context);
        }
    }
}
