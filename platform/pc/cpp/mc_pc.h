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
// Tamatkan proses terus. Thread lukisan, bunyi dan rangkaian masih jalan, jadi tiada pemusnah statik (macam _exit di telefon).
void mc_pc_exit(int code) __attribute__((noreturn));
// Nama GPU dan versi pemacu untuk kepala log.
void mc_pc_log_gpu(void);

// --- mc_pc_crash.c ---

// Nama thread yang crash, bila ditanya oleh thread yang sedang menulis laporannya. NULL = tiada crash.
const char *mc_pc_crashed_thread(void);

// --- SDL_pc.cpp ---

// Tetingkap game: 0 x 0 = seluruh skrin tanpa bingkai. Sebelum enjin mula.
void mc_pc_window_size(int w, int h);

// --- launcher/pc_main.cpp ---

// Dari baris arahan dan malaycity.ini ke hasil PLAY (mc_launcher_save). -1 = teruskan ke game, selain tu kod keluar program.
int mc_pc_launcher(int argc, char **argv);
// Mesej untuk pemain bila data tak lengkap.
void mc_pc_message(const char *text);

#ifdef __cplusplus
}
#endif
