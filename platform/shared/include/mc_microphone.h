// C/C++, platform/shared/include/mc_microphone.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Mikrofon telefon untuk voice chat SA-MP (M4b): 48000 Hz, mono, 16-bit.
// platform/shared/microphone/mc_microphone.cpp buka dan tutup peranti dalam thread sendiri (iPhone tukar sesi audio masa tu, boleh
// ambil setengah saat) dan simpan sampel sampai dibaca, jadi suara pemain lain tak tersekat bila butang TALK ditekan.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Mana-mana thread, semua pulang terus. 1 = sedang dibuka / terbuka
int mc_microphone_start(void);
// Berapa sampel dibaca, 0 = belum ada, -1 = tak dapat dibuka atau berhenti memberi bunyi (stop, kemudian start sekali lagi)
int mc_microphone_read(short *samples, int most);
void mc_microphone_stop(void);

// --- disediakan platform ---

enum
{
    MC_MICROPHONE_NONE,       // telefon tiada mikrofon
    MC_MICROPHONE_NOT_ASKED,  // pemain belum ditanya
    MC_MICROPHONE_DENIED,
    MC_MICROPHONE_ALLOWED
};
int mc_microphone_present(void);     // ada mikrofon; mana-mana thread, tanpa kerja berat
int mc_microphone_permission(void);  // MC_MICROPHONE_*; thread game
void mc_microphone_ask(void);        // soalan kebenaran telefon; jawapannya nampak dalam mc_microphone_permission

// Peranti: dipanggil thread mikrofon sahaja, boleh tersekat. Sampel dihantar ke mc_microphone_samples dari thread peranti.
// Android + PC: microphone/mc_microphone_sdl.c. iOS: platform/ios/platform/MCMicrophone.swift.
// mc_microphone_sdl.c sahaja: mikrofon yang pemain pilih (tab Voice launcher PC). Kosong, atau sudah dicabut = yang lalai dalam sistem.
void mc_microphone_choose(const char *name);
int mc_microphone_device_open(void);  // 1 = merakam
void mc_microphone_device_close(void);
void mc_microphone_samples(const short *samples, int count);

#ifdef __cplusplus
}
#endif
