// C++, mc/samp/core/client_settings.h, semua platform (tiada kod GTA)
// Tetapan client yang SA-MP PC simpan dalam sa-mp.cfg. S19: nilai lalai PC, ditukar arahan client (client_commands.cpp),
// hidup sampai app ditutup. S20 akan simpan + baca dari fail.
#pragma once

namespace mcsamp
{
struct ClientSettings
{
    bool timestamp = false;      // timestamp: [HH:MM:SS] di depan setiap baris log chat
    int font_size = 0;           // fontsize -3..5: saiz tulisan log chat
    bool nametag_status = true;  // nonametagstatus (terbalik): ikon AFK di sebelah nametag
    bool audio_messages = true;  // audiomsgoff (terbalik): notifikasi tajuk lagu audio stream
    bool head_move = true;       // disableheadmove (terbalik): kepala pemain ikut arah kamera
};
ClientSettings &client_settings();
// Tetapan yang mcui perlu (mesej "chat_opts"): bila ditukar, dan bila halaman mcui (semula) dimuat
void client_settings_send_ui();
}  // namespace mcsamp
