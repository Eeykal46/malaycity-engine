// C/C++, platform/shared/include/mc_files.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Indeks fail data game (keputusan user 8 Dis 2026: susunan app Android). Kod: platform/shared/files/mc_files.cpp.
//   - fail APK GTA (Fonts, Text, Textures, data, audio, scache*, assetfile.txt) duduk dalam app: iOS MalayCity.app/assets/,
//     Android assets/ dalam APK (dibaca terus dari APK, tak disalin keluar)
//   - data lain (texdb, models, anim, audio, data, SAMP ...) ialah fail lepas yang launcher muat turun ikut manifest: iOS
//     Documents/, Android files/. Tiada OBB.
// Dicari tanpa kira huruf besar/kecil, macam FindFileName (APK) dan ZIPFile::Find (OBB) asal. Dua fail beza huruf sahaja: yang terbaru.
#pragma once

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

// Laluan fail dalam APK Android (fail APK bukan fail biasa): "apk:/Text/american.gxt". Platform yang simpan fail APK dalam folder
// biasa (iOS, PC) tak guna ni.
#define MC_FILES_PACKAGE "apk:/"
typedef struct
{
    long long (*size)(const char *relative);  // saiz fail dalam pakej, -1 kalau tiada
    FILE *(*open)(const char *relative);  // baca sahaja; NULL kalau tiada
} mc_files_package;
void mc_files_set_package(const mc_files_package *package);

// Imbas sekali masa mula (sebelum thread game). Kedua-dua folder berakhir dengan '/'.
//   apk_folder   folder fail APK (folder launcher/ di dalamnya diabaikan), atau MC_FILES_PACKAGE; boleh tiada
//   data_folder  folder data launcher, yang juga folder fail user macam Android. Diabaikan di akar: save/ dan gamedata/ (cara
//                lama), Inbox/, dan nama bermula '.' (.mc_index.json, .mc_manifest.json)
void mc_files_index(const char *apk_folder, const char *data_folder);

// Buang indeks (sebelum imbas semula, contohnya selepas kembali ke launcher).
void mc_files_clear(void);

// Laluan penuh fail APK (relatif kepada apk_folder), atau NULL.
const char *mc_files_asset(const char *relative);

// Laluan penuh fail data (relatif kepada data_folder), atau NULL.
const char *mc_files_data(const char *relative);

// Buka fail yang dua fungsi di atas jumpa (baca sahaja): fail biasa, atau fail dalam APK.
FILE *mc_files_open(const char *path);

unsigned int mc_files_asset_count(void);
unsigned int mc_files_data_count(void);

// Tulis ke log: bilangan + saiz setiap tempat, folder yang diabaikan, fail sama nama; senarai penuh ke fail.
void mc_files_report(const char *list);

// Laluan untuk log: relatif kepada data_folder ("texdb/...", "save/..."), atau "assets/..." untuk fail dalam app.
const char *mc_files_relative(const char *path);

// 1 = kedua-dua fail cutscene cerita (anim/cuts.img = gambar, audio/streams/cutscene.osw = suara) ada dalam data. Untuk pintu
// CutsceneMgr_overlay.cpp (diisytihar juga dalam source/doors/mc_doors.h). 0 = tiada gambar: cutscene dilangkau; tiada suara: main senyap.
int mc_cutscene_files(void);

// 1 kali pertama kunci ni dilihat (log sekali sahaja untuk setiap fail), kemudian 0.
int mc_files_first_time(const char *key);

#ifdef __cplusplus
}
#endif
