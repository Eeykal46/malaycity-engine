// C/C++, platform/ios/platform/mc_ios_launcher.h, iOS arm64.
// Launcher (platform/ios/launcher, Swift + WKWebView) dibuka sebelum enjin GTA, macam LauncherActivity Android sebelum
// activity game. Hasil MAIN disimpan dalam memori sahaja, macam Intent extras SAMP.EXTRA_HOST/PORT/PASS/VER di Android:
// host, port dan kata laluan tak ditulis ke fail (cuma nama masuk SAMP/settings.ini, oleh launcher).
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// MCLauncher.swift: papar launcher pada main thread dan jalankan run loop sampai pemain tekan MAIN.
// 1 = MAIN ditekan (hasil boleh dibaca di bawah), 0 = launcher tak dapat dibuka.
int mc_launcher_run(void);

// Dipanggil MCLauncher.swift bila MAIN ditekan. samp = suis SA-MP dalam tetapan launcher (1 ON, 0 OFF = GTA asal).
void mc_launcher_save(const char *data_folder, const char *name, const char *host, int port, const char *password,
                        const char *server_version, int samp);

// S20: alamat server awam yang user taip dalam tab SA-MP launcher ("host:port"), kosong = tiada. Dipanggil masa PLAY ditekan.
void mc_launcher_save_address(const char *address);
const char *mc_launcher_address(void);

// Folder data launcher (fail lepas yang dimuat turun, tanpa '/' di hujung). "" sebelum MAIN.
const char *mc_launcher_folder_data(void);
// Nama pemain (sah ikut MCConfig.nickPattern).
const char *mc_launcher_name(void);
// Server SA-MP dari manifest.json (untuk mc/samp nanti).
const char *mc_launcher_host(void);
int mc_launcher_port(void);
const char *mc_launcher_password(void);
const char *mc_launcher_server_version(void);
// Suis SA-MP launcher: 1 ON (lalai), 0 OFF.
int mc_launcher_samp(void);

#ifdef __cplusplus
}
#endif
