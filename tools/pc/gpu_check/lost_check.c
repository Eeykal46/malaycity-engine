// C, tools/pc/gpu_check/lost_check.c, Windows. Apa yang ANGLE jawab bila pemacu GPU dimulakan semula: McPresent (platform/pc/cpp/SDL_pc.cpp)
// bergantung pada EGL_CONTEXT_LOST. Perlu libEGL.dll + libGLESv2.dll app, dan d3d11.dll ujian (d3d11.c), dalam folder yang sama.
#include <windows.h>
#include <stdio.h>

typedef void *Handle;
static HMODULE Egl;
#define EGL(name) ((Handle(WINAPI *)())(void *)GetProcAddress(Egl, name))
#define EGL_INT(name) ((int(WINAPI *)())(void *)GetProcAddress(Egl, name))

int main(void)
{
    Egl = LoadLibraryA("libEGL.dll");
    const HMODULE gl = LoadLibraryA("libGLESv2.dll");
    if (!Egl || !gl)
        return printf("FAIL no ANGLE here\n"), 1;
    const HWND window = CreateWindowExA(0, "STATIC", "lost_check", WS_POPUP | WS_VISIBLE, 0, 0, 320, 180, NULL, NULL, NULL, NULL);
    static const int pixel[] = {0x3033, 4, 0x3040, 4, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3038}, version[] = {0x3098, 2, 0x3038};
    Handle config = NULL;
    int count = 0;
    const Handle display = EGL("eglGetDisplay")(NULL);
    EGL_INT("eglInitialize")(display, NULL, NULL);
    EGL_INT("eglChooseConfig")(display, pixel, &config, 1, &count);
    const Handle surface = EGL("eglCreateWindowSurface")(display, config, window, NULL);
    const Handle context = EGL("eglCreateContext")(display, config, NULL, version);
    int (WINAPI *swap)(Handle, Handle) = (int(WINAPI *)(Handle, Handle))(void *)GetProcAddress(Egl, "eglSwapBuffers");
    void (WINAPI *clear)(unsigned) = (void(WINAPI *)(unsigned))(void *)GetProcAddress(gl, "glClear");
    int failed = !EGL_INT("eglMakeCurrent")(display, surface, surface, context);
    int good = 0;
    for (int i = 0; i < 30; ++i)
    {
        clear(0x4000);
        good += swap(display, surface) != 0;
    }
    printf("%s 30 pictures reach the window before (%d)\n", good == 30 ? "PASS" : "FAIL", good);
    failed += good != 30;

    const HANDLE lose = OpenEventA(EVENT_MODIFY_STATE, FALSE, "MALAYCITY-test-gpu-lost");
    if (!lose)
        return printf("FAIL the test d3d11.dll was not loaded\n"), 1;
    SetEvent(lose);
    int error = 0, pictures = 0;
    for (; pictures < 300 && !error; ++pictures)
    {
        clear(0x4000);
        if (!swap(display, surface))
            error = EGL_INT("eglGetError")();
        Sleep(10);
    }
    printf("%s the first picture after the driver was restarted: EGL_CONTEXT_LOST (%#x, after %d more)\n", error == 0x300E ? "PASS" : "FAIL", error, pictures);
    clear(0x4000);
    const int again = swap(display, surface), then = EGL_INT("eglGetError")();
    printf("%s and it stays lost (%#x)\n", !again && then == 0x300E ? "PASS" : "FAIL", then);
    failed += error != 0x300E || again || then != 0x300E;
    printf("%d failed\n", failed);
    return failed != 0;
}
