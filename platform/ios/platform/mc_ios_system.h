// C/C++, platform/ios/platform/mc_ios_system.h, iOS arm64.
// Fungsi khusus iOS yang perlukan header Apple (CoreFoundation, dispatch). Dalam unit C sendiri (mc_ios_system.c) supaya makro header
// Apple tak bertembung dengan header GTA dalam unity build OS wrapper. Log, crash, memori: mc_system.h (platform/shared).
#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Folder rumah app (bekas sandbox, yang ada Documents/). 0 kalau gagal.
int mc_ios_home_folder(char *buf, size_t size);

// Folder sumber MalayCity.app (di iOS: akar bundle, yang ada assets/), tanpa '/' di hujung. 0 kalau gagal.
int mc_ios_folder_app(char *buf, size_t size);

// Jalankan call(argument) dalam thread UI, kemudian (tak tunggu).
void mc_ios_on_main_thread(void (*call)(void *), void *argument);

// true: minta iOS biar thread rangkaian jalan sekejap lagi (~30 s) selepas app ditinggalkan. false: app dah balik.
// Thread utama sahaja (MCBackgroundTime.swift).
void mc_ios_background_time(bool wanted);

#ifdef __cplusplus
}
#endif
