// C11, tools/pc/setup_check/program.c, Windows: pengganti malaycity.exe dalam ujian pemasang (setup_check.py). Launcher sebenar akan memuat
// turun 2 GB dari hosting sebaik dibuka. Yang ni hanya menulis bagaimana ia dibuka ke started.txt, membuka tetingkap, dan tutup bila diminta.
#include <windows.h>

#include <stdio.h>

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_DESTROY)
        PostQuitMessage(0);
    return DefWindowProcA(window, message, w, l);
}

int WINAPI WinMain(HINSTANCE module, HINSTANCE before, LPSTR line, int show)
{
    char folder[MAX_PATH];
    WNDCLASSA c = {0};
    MSG message;
    (void)before;
    GetCurrentDirectoryA(sizeof(folder), folder);
    FILE *const f = fopen("started.txt", "w");
    if (f)
    {
        fprintf(f, "%s\n%s\n", folder, line);
        fclose(f);
    }
    c.lpfnWndProc = window_proc;
    c.hInstance = module;
    c.lpszClassName = "MALAYCITY launcher";
    RegisterClassA(&c);
    CreateWindowA(c.lpszClassName, "MALAYCITY", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 200, 200, 400, 200, NULL, NULL, module, NULL);
    (void)show;
    while (GetMessageA(&message, NULL, 0, 0) > 0)
        DispatchMessageA(&message);
    DeleteFileA("started.txt");
    return 0;
}
