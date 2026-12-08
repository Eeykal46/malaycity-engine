// C/C++, platform/ios/platform/mc_ios_fail.h, iOS arm64.
// Indeks fail data game dalam Documents/gamedata (keputusan 8 Dis 2026: tiada OBB, tiada muat turun; pemain salin
// fail lepas sendiri). Dicari tanpa kira huruf besar/kecil, macam ZIPFile::Find (OBB) dan FindFileName (APK) asal.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Imbas gamedata sekali masa mula (sebelum thread game). gamedata berakhir dengan '/'.
//   assets/         fail APK GTA
//   main*/ patch*/  isi OBB yang dah diextract (folder "main", "patch", atau nama asal "main.8...", "patch.8...")
//   lain-lain       isi OBB yang digabung terus dalam gamedata (pilihan, keutamaan paling rendah)
void mc_ios_fail_indeks(const char *gamedata);

// Laluan penuh fail APK (relatif kepada assets/), atau NULL.
const char *mc_ios_fail_asset(const char *relatif);

// Laluan penuh fail data OBB, atau NULL. Kalau fail sama ada di beberapa tempat: main dulu, kemudian patch, kemudian
// akar gamedata (susunan ZIPFile::FindFromStorage asal: arkib main didaftar dulu dalam CFileMgr::Initialise).
const char *mc_ios_fail_data(const char *relatif);

unsigned int mc_ios_fail_bilangan_asset(void);
unsigned int mc_ios_fail_bilangan_data(void);

// Tulis ke log: bilangan + saiz setiap tempat, folder salinan "Keep Both", fail sama nama; senarai penuh ke fail.
void mc_ios_fail_lapor(const char *senarai);

// Laluan relatif kepada gamedata (untuk log), atau laluan asal kalau di luar gamedata.
const char *mc_ios_fail_relatif(const char *laluan);

// 1 kali pertama kunci ni dilihat (log sekali sahaja untuk setiap fail), kemudian 0.
int mc_ios_fail_kali_pertama(const char *kunci);

#ifdef __cplusplus
}
#endif
