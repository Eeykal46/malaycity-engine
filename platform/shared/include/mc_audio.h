// C/C++, platform/shared/include/mc_audio.h. Antara muka bunyi game (OpenAL Soft 1.15.1 game + backend SDL:
// platform/shared/openal) dengan lapisan platform. Fungsi "disediakan platform" ditulis sekali untuk setiap platform
// (iOS: MCAudioSession.swift, Android: mc_android_jni.cpp + GameActivity.java).
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Dipanggil platform dari thread utama SEBELUM enjin GTA mula (sebelum OpenAL pertama kali dipakai): log OpenAL ke log
// app, subsistem bunyi SDL.
void mc_audio_setup(void);

// Keadaan bunyi untuk baris status log: "main, 120 campur, puncak 35%", "dijeda", "belum dibuka". Kiraan campur dan
// puncak bermula semula selepas setiap panggilan.
void mc_audio_status(char *buf, size_t size);

// Mungkin ada pembesar suara atau fon kepala sekarang (lost = 0), atau peranti SDL yang sedang dipakai hilang (lost = nombornya). Mana-mana
// thread, pulang terus. PC: SDL_AUDIODEVICEADDED / REMOVED. Telefon: app kembali ke depan (dibuka semasa panggilan telefon). Bertukar antara
// peranti yang ada: SDL sendiri mengikut yang lalai.
void mc_audio_outputs_changed(unsigned int lost);

// Bunyi tambahan atas bunyi game (voice chat SA-MP): dipanggil thread bunyi selepas OpenAL siap campur, sebelum penimbal ke SDL.
// stereo = penimbal 16-bit yang sama (tambah, jangan ganti), rate = kadar peranti OpenAL (44100). NULL = tiada.
typedef void (*mc_audio_mixer)(short *stereo, int frames, int rate);
void mc_audio_set_mixer(mc_audio_mixer mix);

// helpers.c OpenAL Soft (patch War Drum) salin log ke __android_log_print; config.h alih ke sini.
void mc_audio_android_log(int prio, const char *tag, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

// --- disediakan platform ---

// Satu baris ke log app.
void mc_audio_log(const char *text);

// Peranti bunyi SDL baru dibuka (dari thread yang buat konteks OpenAL). iOS: kategori sesi audio, log laluan bunyi.
void mc_audio_device_opened(void);

#ifdef __cplusplus
}
#endif
