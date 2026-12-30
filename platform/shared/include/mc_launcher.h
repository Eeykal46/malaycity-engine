// C/C++, platform/shared/include/mc_launcher.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Launcher (HTML source/ui/launcher; iOS: platform/ios/launcher, Android: java/.../launcher) dibuka sebelum enjin GTA. Hasil PLAY
// disimpan dalam memori sahaja (platform/shared/launcher/mc_launcher.c): host, port dan kata laluan tak ditulis ke fail (cuma nama
// masuk SAMP/settings.ini, oleh launcher).
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// iOS (MCLauncher.swift): papar launcher pada main thread dan jalankan run loop sampai pemain tekan PLAY.
// 1 = PLAY ditekan (hasil boleh dibaca di bawah), 0 = launcher tak dapat dibuka. Android: launcher ialah activity sendiri.
int mc_launcher_run(void);

// Dipanggil launcher bila PLAY ditekan. samp = suis SA-MP dalam tetapan launcher (1 ON, 0 OFF = GTA asal).
void mc_launcher_save(const char *data_folder, const char *name, const char *host, int port, const char *password,
                        const char *server_version, int samp);

// S20: alamat server awam yang user taip dalam tab SA-MP launcher ("host:port"), kosong = tiada. Dipanggil masa PLAY ditekan.
void mc_launcher_save_address(const char *address);
const char *mc_launcher_address(void);

// Folder data launcher (fail lepas yang dimuat turun, tanpa '/' di hujung). "" sebelum PLAY.
const char *mc_launcher_folder_data(void);
// Nama pemain (sah ikut corak nama launcher).
const char *mc_launcher_name(void);
// Server SA-MP dari manifest.
const char *mc_launcher_host(void);
int mc_launcher_port(void);
const char *mc_launcher_password(void);
const char *mc_launcher_server_version(void);
// Suis SA-MP launcher: 1 ON (lalai), 0 OFF.
int mc_launcher_samp(void);

#ifdef __cplusplus
}
#endif
