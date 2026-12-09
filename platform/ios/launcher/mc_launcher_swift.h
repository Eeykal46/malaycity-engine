// C, platform/ios/launcher/mc_launcher_swift.h, iOS arm64.
// Fungsi C yang launcher Swift panggil (swiftc -import-objc-header, platform/ios/CMakeLists.txt). Definisi:
// mc_ios_log_teks dalam platform/mc_ios_sistem.c, mc_launcher_simpan dalam platform/mc_ios_launcher.c, mc_ui_terima
// dalam mc/samp/core/samp_teras.cpp.
#pragma once

// Satu baris teks ke Documents/log.txt.
void mc_ios_log_teks(const char *teks);

// MAIN ditekan: folder data launcher, nama pemain dan server dari manifest, suis SA-MP (1 ON, 0 OFF). Disimpan dalam
// memori sahaja.
void mc_launcher_simpan(const char *folder_data, const char *nama, const char *host, int port, const char *kata_laluan,
                        const char *versi_server, int samp);

// UI mcui (platform/MCUiLapisan.swift) -> SA-MP: window.mcNative.send(ev, json). args = tatasusunan JSON.
void mc_ui_terima(const char *ev, const char *args);
