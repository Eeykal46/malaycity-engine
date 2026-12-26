// C, tools/android_check/old_phone/main.c: muat pustaka Android macam System.loadLibrary.
//   main <libmalaycity.so>                   muat pustaka app sebenar: setiap simbol mesti ada dalam Android ni
//   main <libmalaycity.so> <folder> <jenis>  crash_cases.c: jalankan satu cara crash
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int count, char **arg)
{
    void *library = dlopen(arg[1], RTLD_NOW);
    if (!library)
    {
        printf("NOT LOADED: %s\n", dlerror());
        return 1;
    }
    if (count > 3)
        ((void (*)(const char *, int))dlsym(library, "run_case"))(arg[2], atoi(arg[3]));
    else
        printf("loaded: SDL_main %s, JNI_OnLoad %s\n", dlsym(library, "SDL_main") ? "found" : "MISSING", dlsym(library, "JNI_OnLoad") ? "found" : "MISSING");
    fflush(stdout);
    _exit(0);
}
