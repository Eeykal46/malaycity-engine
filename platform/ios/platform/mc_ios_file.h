// C/C++, platform/ios/platform/mc_ios_file.h, iOS arm64.
// Indeks fail data game (keputusan user 8 Dis 2026, arahan baru): sama macam Android.
//   - fail APK GTA (Fonts, Text, Textures, data, audio, scache*, assetfile.txt) dibundle dalam MalayCity.app/assets/
//   - data lain (texdb, models, anim, audio, data, SAMP ...) ialah fail lepas yang launcher muat turun ke Documents/
//     ikut manifest.json, macam folder files/ Android. Tiada OBB.
// Dicari tanpa kira huruf besar/kecil, macam FindFileName (APK) dan ZIPFile::Find (OBB) asal.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Imbas sekali masa mula (sebelum thread game). Kedua-dua folder berakhir dengan '/'.
//   apk_folder   MalayCity.app/assets/ (folder launcher/ di dalamnya diabaikan); boleh tiada
//   data_folder  folder data launcher (Documents/), yang juga folder fail user macam Android. Diabaikan di akar:
//                save/ dan gamedata/ (cara lama), Inbox/, dan nama bermula '.' (.mc_index.json, .mc_manifest.json)
void mc_ios_file_index(const char *apk_folder, const char *data_folder);

// Buang indeks (sebelum imbas semula, contohnya selepas kembali ke launcher).
void mc_ios_file_clear(void);

// Laluan penuh fail APK (relatif kepada apk_folder), atau NULL.
const char *mc_ios_file_asset(const char *relative);

// Laluan penuh fail data (relatif kepada data_folder), atau NULL.
const char *mc_ios_file_data(const char *relative);

unsigned int mc_ios_file_asset_count(void);
unsigned int mc_ios_file_data_count(void);

// Tulis ke log: bilangan + saiz setiap tempat, folder yang diabaikan, fail sama nama; senarai penuh ke fail.
void mc_ios_file_report(const char *list);

// Laluan untuk log: relatif kepada data_folder ("texdb/...", "save/..."), atau "assets/..." untuk fail dalam app.
const char *mc_ios_file_relative(const char *path);

// 1 kali pertama kunci ni dilihat (log sekali sahaja untuk setiap fail), kemudian 0.
int mc_ios_file_first_time(const char *key);

#ifdef __cplusplus
}
#endif
