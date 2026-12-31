// C++, source/samp/core/client_settings.h, semua platform (tiada kod GTA)
// Tetapan client SA-MP (S19b + S20). Disimpan dalam SAMP/sa-mp.cfg folder data dengan nama kunci + makna yang sama macam SA-MP
// PC 0.3.7. Ditukar oleh arahan client (client_commands.cpp), dan fpslimit juga dalam tab SA-MP launcher. Tiga kunci voice* + micvolume kita
// sendiri: tab Voice launcher.
// Kunci PC yang tiada kesan di telefon dikekalkan dalam fail sahaja: ime (papan kekunci telefon buat sendiri), multicore,
// directmode, audioproxyoff, nohudscalefix, logurls.
#pragma once

#include <string>

namespace mcsamp
{
#ifdef _WIN32
constexpr int MinFps = 20, MaxFps = 90;  // SA-MP PC
#else
constexpr int MinFps = 20, MaxFps = 120;  // telefon 120 Hz (iPhone Pro)
#endif
constexpr int MinPage = 5, MaxPage = 20;  // PC 10..20; lalai telefon 9 baris

struct ClientSettings
{
    int fps_limit = 60;          // fpslimit (lalai PC 48)
#ifdef _WIN32
    int page_size = 10;          // pagesize: baris log chat yang nampak (lalai PC)
#else
    int page_size = 9;
#endif
    bool timestamp = false;      // timestamp: [HH:MM:SS] di depan setiap baris log chat
    int font_size = 0;           // fontsize -3..5: saiz tulisan log chat
    bool nametag_status = true;  // nonametagstatus (terbalik): ikon AFK di sebelah nametag
    bool audio_messages = true;  // audiomsgoff (terbalik): notifikasi tajuk lagu audio stream
    bool head_move = true;       // disableheadmove (terbalik): kepala pemain ikut arah kamera
    bool font_normal = false;    // fontweight=1: tulisan log chat biasa, bukan tebal
    std::string font_face;       // fontface="Courier New": fon log chat (kosong = asal)
    bool voice_chat = true;      // voicechat: 0 = tak dengar sesiapa dan mikrofon mati; server tetap nampak plugin voice
    int voices_volume = 100;     // voicevolume 0..100: suara pemain lain
    int microphone_volume = 100; // micvolume 0..200: suara kita di telinga pemain lain
};
ClientSettings &client_settings();

// Baca sa-mp.cfg (sekali, masa app mula, SA-MP ON). Fail tiada = dicipta dengan fpslimit, macam PC.
void client_settings_load();
// Tukar satu kunci sa-mp.cfg (contoh "timestamp", 1): simpan ke fail + beritahu mcui. false = kunci tak dikenali / luar had.
bool client_setting_change(const char *key, int value);
// Rupa log chat untuk mcui (mesej "chat_opts"): bila ditukar, dan bila halaman mcui (semula) dimuat
void client_settings_send_ui();
}  // namespace mcsamp
