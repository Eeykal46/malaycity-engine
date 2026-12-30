// C/C++, platform/shared/include/mc_loading.h, semua platform.
// Skrin muat MALAYCITY ("cip M", source/ui/mcui/loading.js) ganti gambar muat GTA, SA-MP ON dan OFF. GTA kira peratusnya macam biasa; pintu
// dalam CLoadingScreen (source/doors/Code/FrontEnd/loadingscreen.cpp.patch) menghantarnya ke sini, dan dari sini ke lapisan UI (event "ld").
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Enjin mula (os_run.inl): skrin muat keluar sebelum GTA ada apa-apa untuk ditunjuk.
void mc_loading_begin(void);

// CLoadingScreen::DisplayPCScreen: peratus GTA 0-100 dan nama langkah yang bermula (teks GTA, untuk log). Pulang 1 = GTA tak perlu lukis
// frame ni (skrin kita menutupnya; setiap frame yang ditunggu melambatkan muatan). Sekali-sekala 0, supaya penimbal skrin terus bertukar.
int mc_loading_progress(float percent, const unsigned short *step);

// 1 = skrin muat kita yang dipapar: GTA lukis hitam sahaja, tanpa gambar dan bar Rockstar.
int mc_loading_own(void);

// CLoadingScreen::Shutdown: dunia siap dimuat. SA-MP ON: skrin kekal sampai server menjawab. Tiada kesan sebelum GTA mula mengira.
void mc_loading_end(void);

// Menu utama GTA terbuka (SA-MP OFF): bukan memuat lagi.
void mc_loading_menu(void);

// Pemain tinggalkan app: masa muatan yang sedang berjalan tak boleh dijadikan contoh. Mana-mana thread.
void mc_loading_left(void);

#ifdef __cplusplus
}
#endif
