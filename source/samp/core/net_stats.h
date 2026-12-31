// C++, source/samp/core/net_stats.h, semua platform (PC sahaja yang ada kekunci F5).
// Nombor yang SA-MP PC tunjuk selagi F5 ditahan ("Client Network Stats", docs/KAJIAN_R5.md): kelajuan, ping, paket hilang, apa yang ada di
// sekeliling pemain, kadar sync, memori dan FPS. Dibaca dua kali sesaat walaupun kotaknya tertutup, supaya semuanya ada sebaik F5 ditekan.
// Keluar: mcui "stats" {fps, ping (-1 = belum tahu), loss %, down / up KB sesaat, near pemain, veh + vmod model, obj, lag 0..2, rate ms + car,
// st / sm memori strim MB, mem MB}, null = F5 dilepaskan. Tiada kod GTA. Thread game sahaja.
#pragma once

namespace mcsamp
{
void net_stats_show(bool on);
void net_stats_process();  // setiap frame
}  // namespace mcsamp
