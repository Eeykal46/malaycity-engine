// C/C++, platform/kongsi/include/mc_bunyi.h. Antara muka bunyi game (OpenAL Soft 1.15.1 game + backend SDL:
// platform/kongsi/openal) dengan lapisan platform. Fungsi "disediakan platform" ditulis sekali untuk setiap platform
// (iOS: platform/ios/platform/mc_ios_sistem.c dan MCBunyiSesi.swift).
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Dipanggil platform dari thread utama SEBELUM enjin GTA mula (sebelum OpenAL pertama kali dipakai): log OpenAL ke log
// app, subsistem bunyi SDL.
void mc_bunyi_sedia(void);

// Keadaan bunyi untuk baris status log: "main, 120 campur, puncak 35%", "dijeda", "belum dibuka". Kiraan campur dan
// puncak bermula semula selepas setiap panggilan.
void mc_bunyi_status(char *buf, size_t size);

// helpers.c OpenAL Soft (patch War Drum) salin log ke __android_log_print; config.h alih ke sini.
void mc_bunyi_android_log(int prio, const char *tag, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

// --- disediakan platform ---

// Satu baris ke log app.
void mc_bunyi_log(const char *teks);

// Peranti bunyi SDL baru dibuka (dari thread yang buat konteks OpenAL). iOS: kategori sesi audio, log laluan bunyi.
void mc_bunyi_peranti_dibuka(void);

#ifdef __cplusplus
}
#endif
