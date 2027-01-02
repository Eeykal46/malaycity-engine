// C++, platform/shared/oswrapper/os_wrapper.inl, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Asal: port/linux/platform/OSWrapperLinux.cpp + SDL.cpp (Almamu, GPL-3). Unity build OS wrapper GTA: fail asal game (main loop,
// fail, thread, masa, sentuhan, lapisan LIB_) + lapisan SDL2 kita yang ganti nv_event, nv_util, nv_apk_file, nv_thread,
// war_gamepad, war_media dan papan kekunci Android. Pengganti Code/Android/OSWrapperInt.cpp.
//
// Fail ni di-#include sekali dalam unit OS wrapper setiap platform, diikuti lapisan platform sendiri:
//   iOS      platform/ios/platform/OSWrapperIOS.cpp     -> SDL_ios.cpp
//   Android  platform/android/cpp/OSWrapperAndroid.cpp  -> SDL_android.cpp
//   PC       platform/pc/cpp/OSWrapperPC.cpp            -> SDL_pc.cpp
// Jadi input, fail, kitar hayat, log status, semakan gambar dan urutan mula enjin ialah kod yang SAMA di semua platform; yang
// memang lain ditulis oleh platform sebagai fungsi Mc* di bawah.
#include "OSWrapper/OS_AND/ANDDebug.cpp"
#include "os_files.inl"  // ANDFile.cpp + log setiap fail + NvAPK*
#include "OSWrapper/OS_AND/ANDGamepad.cpp"
#include "OSWrapper/OS_AND/ANDLanguage.cpp"
#include "OSWrapper/OS_AND/ANDMain.cpp"
#include "OSWrapper/OS_AND/ANDMovie.cpp"
#ifndef MC_MOUSE  // PC: penunjuk game ialah tetikus (os_mouse.inl), bukan jari
#define OS_PointerLock UnusedPointerLock  // kosong dalam game asal; yang kita guna: os_input.inl
#include "OSWrapper/OS_AND/ANDPointing.cpp"
#undef OS_PointerLock
#endif
#include "OSWrapper/OS_AND/ANDSystem.cpp"
#include "mc_os_thread.inl"  // folder platform: ANDThread.cpp (iOS: dengan ganti semafor + gettid Darwin)
#include "OSWrapper/OS_AND/ANDTiming.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBZipFile.cpp"
#ifdef MC_MOUSE
#include "OSWrapper/OS_BASE/LIB/LIBInput.cpp"
#else
#define LIB_PointerGetCoordinates PointerCoordinates  // dibungkus dalam os_input.inl
#include "OSWrapper/OS_BASE/LIB/LIBInput.cpp"
#undef LIB_PointerGetCoordinates
#endif
#include "OSWrapper/OS_BASE/LIB/LIBStringUtils.cpp"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_file/nv_file.cpp"

#include <SDL.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <sys/stat.h>

#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_thread/nv_thread.h"
#include "mc_audio.h"
#include "mc_cache.h"
#include "mc_launcher.h"
#include "mc_loading.h"
#include "mc_samp.h"
#ifdef MC_MALAYCITY
#include "mc_malaycity.h"
#endif

#include "Code/skeleton/skeleton.h"

// --- ditulis oleh platform (SDL_ios.cpp, SDL_android.cpp, SDL_pc.cpp) ---

// Kadar skrin tertinggi (Hz).
static int McScreenHz();
// Flag tetingkap SDL, dan saiznya kalau bukan seluruh skrin (w, h masuk = saiz skrin landskap). Telefon: sentiasa skrin penuh.
static Uint32 McWindowFlags(int *w, int *h);
// Tetingkap + konteks GL baru wujud (konteks masih terikat pada thread ni). iOS: framebuffer paparan UIKit; semua: pasang mcui.
static void McWindowReady();
// Ikat konteks GL kepada thread ni (SDL_GL_MakeCurrent; Android: tunggu tetingkap kalau Android dah ambil balik).
static void McMakeCurrent();
// Hantar frame ke skrin (SDL_GL_SwapWindow).
static void McPresent();
// App ditinggalkan (thread GL dah diparkir) / app balik ke depan.
static void McAppLeft();
static void McAppBack();
// Telefon dah buang konteks GL semasa app ditinggalkan (SDL cipta yang baru, kosong): semua tekstur game hilang.
static void McGraphicsLost();
// Maklumat Build Android yang game tanya: 0 pengeluar, 1 produk, 2 model (untuk kenal Amazon / NVIDIA sahaja).
static const char *McBuildInfo(int index);

#include "os_video.inl"
#include "os_input.inl"
#ifdef MC_MOUSE
#include "os_mouse.inl"  // folder platform (PC): tetikus dan mod papan kekunci PC
static void McWindowFollow();
#endif
#include "os_events.inl"
#include "os_thread.inl"
#include "os_device.inl"
#include "os_run.inl"
