// C/C++, platform/android/cpp/mc_android.h, Android armeabi-v7a + arm64-v8a.
// Antara muka dalaman lapisan Android: OS wrapper GTA (SDL_android.cpp), JNI (mc_android_jni.cpp), log + crash
// (mc_android_system.c, mc_android_crash.c). Java: com.eeykal46.malaycity.Engine.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- SDL_android.cpp ---
// PLAY ditekan (mc_launcher_save dah dipanggil): cache, indeks fail, semak data. NULL = enjin boleh mula, kalau tak mesej.
const char *mc_android_prepare(void);

// --- mc_android_jni.cpp (panggil Java; mana-mana thread) ---
// Pasang WebView lutsinar mcui atas paparan game (SA-MP ON sahaja).
void mc_android_ui_install(void);
// Had FPS baru: pilih kadar skrin yang sepadan (WindowManager preferredDisplayModeId + Surface.setFrameRate).
void mc_android_request_fps(int fps);
// Kadar skrin tertinggi (Hz) yang telefon benarkan sekarang.
int mc_android_screen_hz(void);
// Tutup app (buang dari senarai app terbaru, kemudian proses). Tak pulang.
void mc_android_quit(void);
// Tunjuk mesej, kemudian buka semula launcher dalam proses baru. Tak pulang.
void mc_android_restart(const char *message);

// --- mc_android_system.c ---
// Thread yang memanggil ialah thread utama game (nama "main" dalam log, macam iOS).
void mc_android_name_game_thread(void);
// Sifat telefon (getprop), "" kalau tiada.
void mc_android_property(const char *name, char *out, size_t size);
// Fail dalam APK (AAssetManager, ditetapkan sekali oleh Engine.start).
struct AAssetManager;
void mc_android_set_assets(struct AAssetManager *manager);
long long mc_android_asset_size(const char *path);
FILE *mc_android_asset_open(const char *path);

#ifdef __cplusplus
}
#endif
