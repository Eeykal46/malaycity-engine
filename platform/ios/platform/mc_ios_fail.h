// C/C++, platform/ios/platform/mc_ios_fail.h, iOS arm64.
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
//   folder_apk   MalayCity.app/assets/ (folder launcher/ di dalamnya diabaikan); boleh tiada
//   folder_data  folder data launcher (Documents/), yang juga folder fail user macam Android. Diabaikan di akar:
//                save/ dan gamedata/ (cara lama), Inbox/, dan nama bermula '.' (.mc_index.json, .mc_manifest.json)
void mc_ios_fail_indeks(const char *folder_apk, const char *folder_data);

// Buang indeks (sebelum imbas semula, contohnya selepas kembali ke launcher).
void mc_ios_fail_kosongkan(void);

// Laluan penuh fail APK (relatif kepada folder_apk), atau NULL.
const char *mc_ios_fail_asset(const char *relatif);

// Laluan penuh fail data (relatif kepada folder_data), atau NULL.
const char *mc_ios_fail_data(const char *relatif);

unsigned int mc_ios_fail_bilangan_asset(void);
unsigned int mc_ios_fail_bilangan_data(void);

// Tulis ke log: bilangan + saiz setiap tempat, folder yang diabaikan, fail sama nama; senarai penuh ke fail.
void mc_ios_fail_lapor(const char *senarai);

// Laluan untuk log: relatif kepada folder_data ("texdb/...", "save/..."), atau "assets/..." untuk fail dalam app.
const char *mc_ios_fail_relatif(const char *laluan);

// 1 kali pertama kunci ni dilihat (log sekali sahaja untuk setiap fail), kemudian 0.
int mc_ios_fail_kali_pertama(const char *kunci);

#ifdef __cplusplus
}
#endif
