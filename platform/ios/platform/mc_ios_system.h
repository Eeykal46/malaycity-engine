// C/C++, platform/ios/platform/mc_ios_system.h, iOS arm64.
// Fungsi iOS yang perlukan header Apple (CoreFoundation, dyld, mach, Objective-C runtime). Dalam unit C sendiri (mc_ios_system.c) supaya
// makro header Apple tak bertembung dengan header GTA dalam unity build OS wrapper.
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Folder rumah app (bekas sandbox, yang ada Documents/). 0 kalau gagal.
int mc_ios_home_folder(char *buf, size_t size);

// Folder sumber MalayCity.app (di iOS: akar bundle, yang ada assets/), tanpa '/' di hujung. 0 kalau gagal.
int mc_ios_folder_app(char *buf, size_t size);

// stderr + stdout ke fail log (ditulis semula setiap kali app dibuka; log lama disimpan sebagai previous_path, supaya
// crash run lepas tak hilang), baris pengenalan (model, versi iOS, RAM, alamat muat binari), dan pengendali crash yang
// tulis isyarat + backtrace ke log yang sama.
void mc_ios_log_start(const char *path, const char *previous_path);

// Satu baris log: "[saat-sejak-mula nama-thread] mesej". Baris baru ditambah sendiri. Berhenti tulis selepas 64 MB.
void mc_ios_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

// __android_log_print game (include/android/log.h) lalu ke sini.
void mc_ios_log_android(int prio, const char *tag, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

// Satu baris teks tanpa format (launcher Swift: mcLog).
void mc_ios_log_text(const char *text);

// Memori app yang iOS kira untuk had (phys_footprint), dan baki sebelum iOS bunuh app (os_proc_available_memory), MB.
unsigned int mc_ios_memory_mb(void);
unsigned int mc_ios_memory_free_mb(void);

// Tindanan isyarat ganti untuk thread semasa, supaya crash sebab stack penuh pun sempat ditulis ke log.
void mc_ios_catch_crash_thread(void);

// Jalankan call(argument) dalam thread UI, kemudian (tak tunggu).
void mc_ios_on_main_thread(void (*call)(void *), void *argument);

// S20: [EAGLContext presentRenderbuffer:afterMinimumDuration:] pada konteks GL thread ni: papar renderbuffer, frame sebelumnya
// kekal sekurang-kurangnya seconds. Jadi 60 FPS atas skrin 120 Hz (dan 30 atas 60) sekata. 0 = gagal.
int mc_ios_present_after(unsigned int renderbuffer, double seconds);

// Model peranti (contoh "iPhone14,2").
const char *mc_ios_model(void);

#ifdef __cplusplus
}
#endif
