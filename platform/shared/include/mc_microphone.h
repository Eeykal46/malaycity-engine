// C/C++, platform/shared/include/mc_microphone.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Mikrofon untuk voice chat SA-MP (M4b) dan ujian mikrofon dalam launcher (tab Voice): 48000 Hz, mono, 16-bit.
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
// 1 = peranti sudah betul-betul ditutup (stop pulang sebelum itu)
int mc_microphone_closed(void);

// --- ujian mikrofon (platform/shared/microphone/mc_microphone_test.cpp) ---
// Dengar 4 saat lewat jalan yang sama dengan voice chat dalam game, kemudian mainkan balik: yang kedengaran di sini, kedengaran di sana.

enum
{
    MC_MICROPHONE_TEST_OFF,
    MC_MICROPHONE_TEST_LISTENING,
    MC_MICROPHONE_TEST_PLAYING,
    MC_MICROPHONE_TEST_FAILED  // mikrofon tak dapat dibuka
};
// Dari thread ujian, ~20 kali sesaat; level = kuat suara sekarang 0..100. Yang terakhir selalu OFF atau FAILED.
typedef void (*mc_microphone_test_report)(void *user, int state, int level);
// volume = Microphone Volume 0..200 %. Pulang terus; ujian yang sedang jalan dihentikan dulu.
void mc_microphone_test_start(int volume, mc_microphone_test_report report, void *user);
// wait = 1: pulang selepas laporan terakhir (paling lama ~0.1 s), jadi user boleh dimusnahkan. Bukan dari dalam report.
void mc_microphone_test_stop(int wait);

// --- disediakan platform: platform/ios/platform/MCMicrophone.swift, Android Microphone.java, platform/pc/cpp/mc_pc_microphone.cpp ---
// Mikrofon yang pemain pilih dalam tab Voice disimpan oleh platform; kosong, atau sudah dicabut = yang lalai dalam sistem.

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
int mc_microphone_device_open(void);  // 1 = merakam
void mc_microphone_device_close(void);
void mc_microphone_samples(const short *samples, int count);

// Mainkan rakaman ujian, thread ujian sahaja. samples kekal sampai stop.
int mc_microphone_playback_start(const short *samples, int count);  // 1 = sedang dimainkan
int mc_microphone_playback_position(void);                          // sampel yang sudah kedengaran; >= count = habis (atau peranti hilang)
void mc_microphone_playback_stop(void);

#ifdef __cplusplus
}
#endif
