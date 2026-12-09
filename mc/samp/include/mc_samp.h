// C/C++, mc/samp/include/mc_samp.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Antara muka client SA-MP (mc/samp) untuk lapisan platform. Pintu GTA (mc/pintu/*.patch) guna mc/pintu/mc_pintu.h.
// Fungsi "disediakan platform" ditulis sekali untuk setiap platform (iOS: platform/ios/platform/mc_ios_sistem.c,
// SDL_ios.cpp, MCUiLapisan.swift).
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Fasa kod SA-MP sekarang (docs/SAMP_FASA.md), untuk log dan teks status.
#define MC_SAMP_FASA "S1"

// Dipanggil platform sekali, selepas launcher (MAIN) dan sebelum enjin GTA mula: aktif = suis SA-MP dalam tetapan
// launcher (1 ON, 0 OFF = GTA asal tanpa SA-MP, untuk asingkan bug), nama = nama pemain dari launcher.
void mc_samp_sedia(int aktif, const char *nama);

// 1 kalau SA-MP ON untuk run ni. Tetap dari mc_samp_sedia sampai app ditutup.
int mc_samp_aktif(void);

// Server SA-MP (S1): dipanggil platform sekali selepas mc_samp_sedia, sebelum enjin GTA mula. host boleh IP atau nama
// domain (DNS dalam thread latar), versi = versi client dalam ClientJoin ("0.3.7"). Tak dipanggil / host kosong: tiada
// sambungan (kad mcui "belum ada server"). Sambungan berlaku dalam thread game (pintu setiap frame).
void mc_samp_server(const char *host, int port, const char *kata_laluan, const char *versi);

// Fasa S1 (uji): cari server SA-MP dalam WiFi yang sama pada port (server di laptop) dan sambung ke yang pertama jawab.
// Ganti mc_samp_server untuk ujian; server MALAYCITY sebenar (manifest launcher) hanya bila user setuju.
void mc_samp_server_lan(int port, const char *versi);

// Fail GTA yang SA-MP ganti dengan fail dalam SAMP/ (macam client Android lama: main.scm, script.img, gta.dat,
// peds.ide, vehicles.ide, handling.cfg, weapon.dat). nama = laluan yang game minta ('/' atau '\\', huruf apa pun,
// contoh "data/script/mainV1.scm"). SA-MP ON + perlu dialih: 1, dan laluan relatif folder data dalam keluar
// ("SAMP/main.scm"). Lain: 0.
int mc_samp_alih_fail(const char *nama, char *keluar, size_t saiz);

// 1 kalau fail dicari dalam folder data launcher dulu, baru fail APK (SA-MP ON: client Android lama baca folder
// files/ sahaja, jadi fail MALAYCITY yang dimuat turun menang atas fail APK asal). 0 = susunan GTA asal (APK dulu).
int mc_samp_data_dulu(void);

// Log bertanda "[SAMP] " (printf). Selamat dari mana-mana thread.
void mc_samp_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

// UI mcui (HTML, mc/ui/mcui) -> SA-MP: window.mcNative.send(ev, json). Platform panggil dari thread UI; diproses
// dalam thread game (frame seterusnya). args = tatasusunan JSON ("[]", "[1,\"a\"]").
void mc_ui_terima(const char *ev, const char *args);

// --- disediakan platform ---

// Satu baris ke log app (tanpa '\n' di hujung).
void mc_samp_platform_log(const char *baris);

// SA-MP -> UI mcui: MC.recv(ev, data). json = nilai JSON sah ("false", "\"teks\"", "{\"a\":1}"). Boleh dipanggil dari
// thread game; platform hantar ke thread UI. Tiada lapisan UI (SA-MP OFF): tiada apa-apa.
void mc_ui_hantar(const char *ev, const char *json);

// Tunjuk (1) atau sorok (0) seluruh lapisan UI mcui, contohnya masa menu GTA (jeda, peta, tetapan) terbuka. Boleh
// dipanggil dari thread game; platform tukar di thread UI. Bila tersorok, semua sentuhan terus ke game.
void mc_ui_tunjuk(int nampak);

#ifdef __cplusplus
}
#endif
