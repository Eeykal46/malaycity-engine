// C/C++, platform/shared/include/mc_system.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Log app (log.txt), pengesan crash (crash.txt) dan maklumat peranti. Bahagian pertama ditulis sekali untuk semua platform
// (platform/shared/system/mc_log.c); bahagian kedua ("disediakan platform") ditulis oleh setiap platform:
//   iOS      platform/ios/platform/mc_ios_system.c
//   Android  platform/android/cpp/mc_android_system.c
//   PC       platform/pc/cpp/mc_pc_system.c, mc_pc_crash.c
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

// stderr + stdout ke folder/log.txt (ditulis semula setiap kali app dibuka; MC_OLD_LOGS run lepas disimpan: log_previous.txt =
// run sebelum ni, log_previous_2.txt = sebelum tu, ... supaya log crash tak hilang bila app dibuka beberapa kali), baris
// pengenalan (model, versi OS, RAM, alamat muat binari), dan pengendali crash yang tulis isyarat + backtrace ke log yang sama dan
// ke folder/crash.txt.
#define MC_OLD_LOGS 5
void mc_log_start(const char *folder);

// Satu baris log: "[saat-sejak-mula nama-thread] mesej". Baris baru ditambah sendiri. Berhenti tulis selepas 64 MB.
void mc_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

// __android_log_print game lalu ke sini (iOS: include/android/log.h, Android: mc_android_compat.h).
void mc_log_android(int prio, const char *tag, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

// Satu baris teks tanpa format (launcher Swift / Java).
void mc_log_text(const char *text);

// Crash di luar C++ (exception Java Android yang tiada siapa tangkap): teks (jenis + jejak) ke log.txt dan crash.txt dengan kepala dan
// konteks SA-MP yang sama macam crash lain.
void mc_log_crash_text(const char *text);

// Satu laporan crash ke log.txt dan crash.txt, dipanggil oleh pengendali crash. kind = jenis ("SIGSEGV (11)", "access violation
// (0xC0000005)"), context = daftar CPU platform. trace isi alamat pulang (paling baru dulu): dipanggil selepas bahagian pertama
// laporan (tempat + daftar CPU) selamat ditulis, sebab ia baca tindanan yang mungkin rosak.
void mc_log_crash(const char *kind, const void *address, void *context, int (*trace)(void *context, void **frames, int max));

// Pasang pengendali crash (mc_log_start). iOS + Android: system/mc_crash_posix.c, PC: platform/pc/cpp/mc_pc_crash.c.
void mc_crash_install(void);

// Tindanan ganti untuk thread semasa, supaya crash sebab stack penuh pun sempat ditulis ke log (sama dua fail di atas).
void mc_catch_crash_thread(void);

// Tulis teks ke fd dengan write sahaja (selamat dalam pengendali crash).
void mc_write_fd(int fd, const char *text);

// --- disediakan platform ---

// Nama platform dan versi OS untuk baris pertama log ("iOS", "17.5" / "Android", "14 (API 34)"), dan nombor build (run CI).
const char *mc_sys_name(void);
const char *mc_sys_os_version(void);
const char *mc_sys_build(void);

// Model peranti (contoh "iPhone14,2", "samsung SM-G991B").
const char *mc_sys_model(void);

// Nama thread semasa untuk baris log.
void mc_sys_thread_name(char *out, size_t size);

// Baris tambahan di kepala log.txt: alamat muat binari, memori.
void mc_sys_log_header(FILE *out);

// Salinan kedua setiap baris log ke log sistem (Android logcat). iOS: tiada apa-apa.
void mc_sys_log_line(const char *line);

// Memori yang app guna, dan baki sebelum OS bunuh app (iOS: had app; Android: memori bebas telefon), MB.
unsigned int mc_sys_memory_mb(void);
unsigned int mc_sys_memory_free_mb(void);

// Pengendali crash: alamat pulang (paling baru dulu), daftar CPU, nama fungsi setiap alamat. Dipanggil dalam pengendali isyarat:
// tanpa malloc.
int mc_sys_backtrace(void *context, void **frames, int max);
void mc_sys_crash_registers(int fd, void *context);
void mc_sys_write_frames(int fd, void *const *frames, int count);
// true kalau nama fungsi dalam laporan crash tepat (jadual simbol penuh ada dalam binari). sample = fungsi static yang patut
// dijumpai, name = nama yang dijumpai.
bool mc_sys_symbols_exact(const void *sample, char *name, size_t size);

#ifdef __cplusplus
}
#endif
