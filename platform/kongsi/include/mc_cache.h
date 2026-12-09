// C/C++, platform/kongsi/include/mc_cache.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Cache muat GTA (MODELS\MINFO.BIN dan CINFO.BIN) ikut suis SA-MP dan cop data. Kod: platform/kongsi/cache/mc_cache.cpp.
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Dipanggil platform sekali selepas launcher (folder data dan suis SA-MP dah diketahui), SEBELUM fail data diindeks
// dan enjin GTA mula. akar = folder data launcher, samp = suis SA-MP (1 ON, 0 OFF). Cache mod ni dibuang kalau cop data
// berubah atau belum ada (GTA bina semula masa muat). laporan = satu baris untuk log.
void mc_cache_semak(const char *akar, int samp, char *laporan, size_t saiz);

// Dipanggil OS_FileOpen platform untuk setiap fail yang game buka (baca DAN tulis). SA-MP ON + fail cache GTA: 1, dan
// laluan relatif folder data dalam keluar ("mc_cache/samp_minfo.bin"). Lain: 0, guna laluan asal.
int mc_cache_alih(const char *nama, char *keluar, size_t saiz);

#ifdef __cplusplus
}
#endif
