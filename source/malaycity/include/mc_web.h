// C/C++, source/malaycity/include/mc_web.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Halaman web atas game: sistem cef (thread game) memberi arahan, platform memapar setiap halaman dalam WebView-nya sendiri.
//   Android  platform/android/.../web/WebPages.java
//   iOS      platform/ios/web/MCWebPages.swift
//   PC       platform/pc/cpp/mc_pc_web.cpp
// Setiap halaman mesti ada skrip cef/cef.js (assets app, source/malaycity/cef/page) sebelum skripnya sendiri yang pertama.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

enum McWebCommand
{
    MC_WEB_OPEN = 1,      // text = alamat. Halaman baru seluas skrin, lutsinar, tersorok sampai MC_WEB_SHOW
    MC_WEB_CLOSE = 2,
    MC_WEB_LOAD = 3,      // text = alamat lain dalam halaman yang sama
    MC_WEB_SHOW = 4,      // value 1 = nampak, 0 = tersorok
    MC_WEB_FOCUS = 5,     // value 1 = di atas sekali, dan semua sentuhan, tetikus dan kekunci masuk ke halaman ni; 0 = sentuhan tembus ke game
    MC_WEB_SCRIPT = 6,    // text = JavaScript untuk halaman tu
    MC_WEB_SHOW_ALL = 7,  // page 0. value 0 = sorok semua halaman (menu GTA terbuka), 1 = seperti biasa
    MC_WEB_TOOLS = 8,     // value 1 = alat pembangun halaman tu: tetingkap sendiri di PC; di telefon, komputer yang disambung boleh membukanya
    MC_WEB_ANSWER = 9     // value 1 = halaman boleh menggunakan apa yang dimintanya ("ask"), 0 = tidak
};

// Disediakan platform. Thread game; text UTF-8. page = nombor kita (1, 2, ...), tak pernah dipakai semula dalam satu run.
void mc_web_command(int command, int page, int value, const char *text);

// Platform -> sistem, dari mana-mana thread.
// Halaman siap dimuat: kod HTTP (200, 404, ...), 0 = tak dapat dimuat. Juga selepas MC_WEB_LOAD, dan selepas platform membukanya semula sendiri
// kerana proses web mati.
void mc_web_loaded(int page, int status);
// Mesej dari cef.js: "jenis\nnama\nteks". Dari platform sendiri: "ask\nmicrophone\nhttps://laman", jawapannya MC_WEB_ANSWER
void mc_web_said(int page, const char *message);

#ifdef __cplusplus
}
#endif
