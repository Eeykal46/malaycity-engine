// C/C++, platform/pc/cpp/mc_pc.h, Windows (PC). Antara bahagian lapisan PC. Semua laluan UTF-8 dengan '/' (app.manifest: halaman kod
// UTF-8, jadi fopen dan fungsi Windows ...A terima laluan yang sama).
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- mc_pc_system.c ---

// Baris pertama main: fail dibuka tanpa tukar baris baru (macam telefon), jam tepat, tetingkap tak ditanda "Not Responding" semasa memuat.
void mc_pc_start(void);
// Folder malaycity.exe dan <folder tu>/assets, dengan '/' di hujung.
const char *mc_pc_app_folder(void);
const char *mc_pc_assets_folder(void);
// %LOCALAPPDATA%/MALAYCITY/ : tempat menulis bila folder exe tak boleh ditulis. Folder WebView2 (simpanan halaman) di dalamnya.
const char *mc_pc_local_folder(void);
const char *mc_pc_browser_folder(void);
// Tamatkan proses terus. Thread lukisan, bunyi dan rangkaian masih jalan, jadi tiada pemusnah statik (macam _exit di telefon).
void mc_pc_exit(int code) __attribute__((noreturn));
// Pintasan Windows yang menutup game (SHIFT lima kali, NUM LOCK / SHIFT kanan ditahan): mati selagi tetingkap game di depan, 0 = pulih.
void mc_pc_shortcuts(int game_in_front);
// Nama GPU dan versi pemacu untuk kepala log.
void mc_pc_log_gpu(void);
// Nama thread untuk Windows (Task Manager, penyahpepijat, laporan game beku). thread = HANDLE.
void mc_pc_name_thread(void *thread, const char *name);
void mc_pc_thread_name(void *thread, char *out, size_t size);  // kosong = tiada nama

// --- mc_pc_crash.c ---

// Nama untuk baris log thread laporan: thread yang crash, atau "watch" (menunggu, menjaga frame). NULL = bukan thread laporan.
const char *mc_pc_crashed_thread(void);
// Satu frame sampai ke skrin. Tiada frame lama = game beku: log dapat apa yang setiap thread sedang buat.
void mc_pc_frame(void);
// Langkah yang sepatutnya sekejap (membuka tetingkap, halaman) bermula, NULL = siap. Terlalu lama: log dapat laporan yang sama.
void mc_pc_step(const char *what);

// --- SDL_pc.cpp ---

// Tetingkap game, sebelum enjin mula: saiznya, dan sama ada ia bermula sebagai seluruh skrin (tanpa bingkai).
void mc_pc_window_size(int w, int h, int full_screen);
void mc_pc_window_switch(void);  // ALT+ENTER: seluruh skrin <-> tetingkap. Thread tetingkap

// --- key_bindings.cpp ---

// Kekunci yang pemain tukar (key_bindings.h). input = SDL_Scancode, atau MC_PC_MOUSE + butang SDL (SDL_BUTTON_LEFT ...).
#define MC_PC_MOUSE 1000
int mc_pc_key_meaning(int input);        // yang ditekan -> kekunci asal yang kerjanya ia buat
int mc_pc_key_source(int usual);         // songsangnya: apa yang perlu ditekan
int mc_pc_key_meaning_vk(int vk);        // sama, kod kekunci maya Windows (voice chat); 0 = kerjanya sekarang butang tetikus
int mc_pc_key_vk(int input);             // kod kekunci maya Windows, 0 = tetikus
int mc_pc_key_windows(int input);        // kod imbasan Windows (0x100 = kekunci lanjutan), 0 = tetikus
const char *mc_pc_key_label(int input);  // "W", "MOUSE 4", ...
const char *mc_pc_control_key(const char *control);  // kekunci pemain untuk kawalan GTA ("PED_FIREWEAPON"), NULL = tiada (source/controls/pc_keys.cpp)

// --- mc_pc_ui.cpp ---

// Lapisan UI dalam game. Semuanya dari thread tetingkap, kecuali mc_pc_ui_draw.
// Selepas tetingkap game wujud, sebelum GTA memuat: pulang bila halaman siap, atau PC ni tak boleh. window = HWND.
void mc_pc_ui_open(void *window, int width, int height);
void mc_pc_ui_size(int width, int height);
void mc_pc_ui_focus(void);  // tetingkap game kembali di depan
void mc_pc_ui_frame(void);  // setiap pusingan gelung acara
union SDL_Event;
int mc_pc_ui_mouse(const union SDL_Event *event);  // 1 = acara tetikus ni milik halaman
int mc_pc_ui_pointer(int game_looks);              // 1 = halaman perlukan penunjuk walaupun tiada panel; game_looks = GTA mahu tetikus untuk kamera
// 1 = bukan untuk GTA (chat, ESC, F8, pilih kelas, huruf sejurus selepas T). input = yang ditekan, meaning = kerjanya (mc_pc_key_meaning)
int mc_pc_ui_key(int input, int meaning, int down);
void mc_pc_ui_text(const char *utf8);              // aksara yang ditaip pada tetingkap game
int mc_pc_ui_typing(void);                         // 1 = T baru ditekan: huruf yang menyusul milik chat yang sedang dibuka
int mc_pc_ui_escape(void);                         // 1 sekali = ESC tadi tak dipakai halaman: milik GTA
// Thread lukisan, sejurus sebelum frame dihantar.
void mc_pc_ui_draw(int width, int height);

// --- mc_pc_microphone.cpp ---

// Mikrofon yang Windows nampak sekarang, satu nama setiap kali. Boleh ambil masa: bukan thread tetingkap.
void mc_pc_microphones(void (*found)(void *user, const char *name), void *user);
void mc_pc_microphone_choose(const char *name);  // tab Voice launcher; kosong, atau sudah dicabut = yang lalai dalam Windows

// --- mc_pc_picture.cpp ---

void mc_pc_picture_ask(void);  // F8: simpan frame seterusnya
void mc_pc_picture_frame(int width, int height);  // thread lukisan, sejurus sebelum setiap frame dihantar

// --- launcher/pc_main.cpp ---

// Launcher sampai pemain tekan PLAY, atau terus dari baris arahan, ke hasil PLAY (mc_launcher_save). -1 = teruskan ke game, selain tu kod
// keluar program.
int mc_pc_launcher(int argc, char **argv);
// Game tak boleh mula (data tak lengkap): balik ke launcher, atau mesej kalau tiada launcher. Pulangan sama.
int mc_pc_launcher_again(const char *why);
// Halaman game dah ada: tetingkap launcher, yang masih terbuka sejak PLAY, ditutup.
void mc_pc_launcher_close(void);
// Pemain menarik tetingkap atau menekan ALT+ENTER, dan saiznya sudah tetap: simpan untuk kali seterusnya.
void mc_pc_window_changed(int w, int h, int full_screen);
// Mesej untuk pemain dalam kotak Windows.
void mc_pc_message(const char *text);
// Program ni sekali lagi dengan baris arahan yang sama, dan yang ni tamat terus. Mana-mana thread.
#define MC_PC_AGAIN_GRAPHICS 1  // peranti grafik hilang: launcher memberitahu pemain
void mc_pc_start_again(int why) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif
