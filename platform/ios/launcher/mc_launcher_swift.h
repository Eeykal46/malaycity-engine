// C, platform/ios/launcher/mc_launcher_swift.h, iOS arm64.
// Fungsi C yang launcher Swift panggil (swiftc -import-objc-header, platform/ios/CMakeLists.txt). Definisi:
// mc_log_text dalam platform/shared/system/mc_log.c, mc_launcher_save + mc_launcher_save_address dalam platform/shared/launcher/mc_launcher.c,
// mc_ui_receive dalam source/samp/core/samp_core.cpp, mc_samp_config_* dalam source/samp/core/client_settings.cpp. Mikrofon (MCMicrophone.swift):
// mc_microphone_samples dalam platform/shared/microphone/mc_microphone.cpp.
#pragma once

#include "../../shared/include/mc_microphone.h"

// Satu baris teks ke Documents/log.txt.
void mc_log_text(const char *text);

// MAIN ditekan: folder data launcher, nama pemain dan server dari manifest, suis SA-MP (1 ON, 0 OFF). Disimpan dalam
// memori sahaja.
void mc_launcher_save(const char *data_folder, const char *name, const char *host, int port, const char *password,
                        const char *server_version, int samp);

// S20: alamat server awam dari tab SA-MP ("host:port"), kosong = tiada
void mc_launcher_save_address(const char *address);

// S20: satu nilai SAMP/sa-mp.cfg (mc_samp.h)
int mc_samp_config_get(const char *path, const char *key, int missing);
int mc_samp_config_set(const char *path, const char *key, int value);

// UI mcui (platform/MCUiOverlay.swift) -> SA-MP: window.mcNative.send(ev, json). args = tatasusunan JSON.
void mc_ui_receive(const char *ev, const char *args);

// Halaman dari server (web/MCWebPages.swift) -> sistem cef: source/malaycity/include/mc_web.h
void mc_web_loaded(int page, int status);
void mc_web_said(int page, const char *message);
