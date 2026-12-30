// C++, source/samp/core/dialogs.h, semua platform.
// S10: dialog SA-MP (RPC 61 ShowDialog -> mcui "dlg", jawapan mcui -> RPC 62 DialogResponse) + ketik pemain dalam
// senarai pemain (RPC 23 ClickPlayer). Teras sahaja, tiada kod GTA: UI dalam mcui (gaya B bingkai launcher).
#pragma once

#include <string>

class RakClientInterface;

namespace mcsamp
{
void register_dialog_rpcs(RakClientInterface *k);  // RPC 61 ShowDialog (ShowPlayerDialog / HidePlayerDialog)

// Dialog server sedang terbuka (belum dijawab): PC tunggu sebelum mula pilih kelas.
bool dialog_is_open();

// Putus / gmx: dialog terbuka dilupakan (mcui tutup dialog sendiri bila "conn" 0), kiraan log baru.
void dialogs_reset();

// mcui baru dimuat ("ready"): papar semula dialog yang masih terbuka (server masih tunggu jawapan).
void dialogs_resend_ui();

// mcui "dlg_resp" [id, butang 1 / 0, item, "teks"]: args = JSON mentah, text = rentetan UTF-8 dari args.
// Dihantar sebagai RPC 62 (macam R5: item + teks item dikira dari teks dialog asal, teks tanpa kod warna).
void dialog_ui_response(const char *args, const std::string &text);

// mcui "sb_click" [id] (ketik baris senarai pemain) -> RPC 23 ClickPlayer, sumber 0 (papan skor, macam R5).
void scoreboard_ui_click(const char *args);
}  // namespace mcsamp
