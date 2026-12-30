// source/samp/core/kill_feed.h - S9c kill feed (suapan bunuh): RPC 55 SendDeathMessage -> mcui (teras, tiada kod GTA)
#pragma once

#include <string>

class RakClientInterface;

namespace mcsamp
{
void register_kill_feed_rpcs(RakClientInterface *k);  // RPC 55 ScrDeathMessage
void kill_feed_reset();                                // InitGame: kiraan log baru setiap sambungan
void kill_feed_test();  // S19b /testdw (SA-MP PC): lapan baris contoh, tak perlu server

// mcui baru dimuat ("ready"): hantar fon ikon senjata gtaweap3.ttf (dari folder data, base64) kalau ada
void kill_feed_resend_ui();

// Jawapan mcui selepas cuba muat fon: "wfont_ok" [bait] / "wfont_err" [sebab]. Log sahaja.
void kill_feed_ui_event(const std::string &ev, const std::string &args);
}  // namespace mcsamp
