// C/C++, platform/ios/platform/mc_ios_system.h, iOS arm64.
// Fungsi iOS yang perlukan header Apple (CoreFoundation, dyld, mach, Objective-C runtime). Dalam unit C sendiri (mc_ios_system.c) supaya
// makro header Apple tak bertembung dengan header GTA dalam unity build OS wrapper.
#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Folder rumah app (bekas sandbox, yang ada Documents/). 0 kalau gagal.
int mc_ios_home_folder(char *buf, size_t size);

// Folder sumber MalayCity.app (di iOS: akar bundle, yang ada assets/), tanpa '/' di hujung. 0 kalau gagal.
int mc_ios_folder_app(char *buf, size_t size);

// stderr + stdout ke folder/log.txt (ditulis semula setiap kali app dibuka; MC_OLD_LOGS run lepas disimpan: log_previous.txt =
// run sebelum ni, log_previous_2.txt = sebelum tu, ... supaya log crash tak hilang bila app dibuka beberapa kali), baris
// pengenalan (model, versi iOS, RAM, alamat muat binari), dan pengendali crash yang tulis isyarat + backtrace ke log yang sama.
#define MC_OLD_LOGS 5
void mc_ios_log_start(const char *folder);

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

// true: minta iOS biar thread rangkaian jalan sekejap lagi (~30 s) selepas app ditinggalkan. false: app dah balik.
// Thread utama sahaja (MCBackgroundTime.swift).
void mc_ios_background_time(bool wanted);

// Model peranti (contoh "iPhone14,2").
const char *mc_ios_model(void);

#ifdef __cplusplus
}
#endif
