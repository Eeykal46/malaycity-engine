// C++, source/samp/core/hotkeys.h, semua platform (PC sahaja yang ada kekuncinya).
// Kekunci yang SA-MP PC baca sendiri, bukan kawalan GTA (docs/KAJIAN_R5.md, dari samp.dll 0.3.7-R5): F4 pilih kelas lepas mati, F5 ditahan =
// statistik (net_stats.h), F7 mod chat, F9 kill feed, F10 ditahan = skrin bersih, anak panah + SHIFT dalam pilih kelas, dan kekunci bercakap
// yang server daftar.
// Chat, senarai pemain, F1 dan PAGE UP / DOWN = halaman mcui sahaja (source/ui/mcui/pc.js). Dua jalan masuk: mc_samp_key bila game memegang
// papan kekunci, mcui "hotkey" [nama, 1 / 0] bila panel (chat, dialog, ...) yang memegangnya. Halaman PC juga hantar "list" = senarai pemain
// terbuka (HUD GTA hilang) dan "graph" = ada graf F5. Tiada kod GTA. Thread game sahaja.
#pragma once

#include <string>

namespace mcsamp
{
bool hotkey(const char *name, bool down);  // true = pilih kelas memakainya, game tak patut menerimanya
void hotkey_ui(const char *args, const std::string &name);  // mcui "hotkey"
void hotkeys_process();                    // setiap frame
void hotkeys_resend_ui();
}  // namespace mcsamp
