// C/C++, platform/ios/platform/mc_ios_sistem.h, iOS arm64.
// Fungsi iOS yang perlukan header Apple (CoreFoundation, dyld, mach). Dalam unit C sendiri (mc_ios_sistem.c) supaya
// makro header Apple tak bertembung dengan header GTA dalam unity build OS wrapper.
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Folder rumah app (bekas sandbox, yang ada Documents/). 0 kalau gagal.
int mc_ios_folder_rumah(char *buf, size_t size);

// stderr + stdout ke fail log (ditulis semula setiap kali app dibuka), baris pengenalan (model, versi iOS, alamat
// muat binari), dan pengendali crash yang tulis isyarat + backtrace ke log yang sama.
void mc_ios_log_mula(const char *path);

// Tindanan isyarat ganti untuk thread semasa, supaya crash sebab stack penuh pun sempat ditulis ke log.
void mc_ios_tangkap_crash_thread(void);

// Model peranti (contoh "iPhone14,2").
const char *mc_ios_model(void);

#ifdef __cplusplus
}
#endif
