// C++, source/samp/core/crash_trace.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Pengesan crash (16 Dis 2026, user: uji semua fasa sekali di server besar, jadi crash mesti tunjuk tempatnya). Jejak
// SA-MP terakhir disimpan dalam memori tetap: 48 RPC / paket masuk terakhir, 12 baris log SA-MP terakhir, peringkat
// bingkai yang sedang jalan (contoh "local player: vehicles"). Pengendali crash (platform/shared/system/mc_log.c) tulis
// semua ni ke crash.txt + log.txt lewat mc_samp_crash_report (mc_samp.h) bersama backtrace nama fungsi. Tiada kod GTA.
#pragma once

#include <cstdint>

namespace mcsamp
{
void trace_stage(const char *stage);  // teks tetap (literal), disimpan penunjuk sahaja
void trace_frame();                   // satu bingkai SA-MP (pintu #1)
void trace_packet(uint8_t id, uint16_t from);  // paket masuk; from = id pemain dalam paket sync, 0xFFFF = tiada
void trace_log_line(const char *line);         // salinan baris mc_samp_log
}  // namespace mcsamp
