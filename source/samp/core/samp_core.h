// C++, source/samp/core/samp_core.h, semua platform.
// Fungsi dalaman teras SA-MP (tiada kod GTA) untuk source/samp/game_mobile.
#pragma once

#include "mc_samp.h"

namespace mcsamp
{
// Nama pemain dari launcher ("" kalau tiada).
const char *player_name();

// Kekunci SA-MP sendiri (hotkeys.cpp, menus.cpp), kemudian mesej UI mcui yang beratur (mc_ui_receive). Thread game, setiap frame.
void process_ui();

// Keadaan untuk UI mcui sekarang (kad menyambung): dihantar semula setiap kali mcui hantar "ready".
void send_ui_state();

// Notis pulau sekejap (English; notis lain, chat lain). kind "ok" / "info" / "warn" / "err", title dan more UTF-8. Mana-mana thread.
void ui_note(const char *kind, const char *title, const char *more, int ms);

// Menu GTA dibuka / ditutup: lapisan mcui tersorok semasa ia terbuka (mc_samp_panel_open = 0).
void gta_menu(bool open);
}  // namespace mcsamp
