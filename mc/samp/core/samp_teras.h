// C++, mc/samp/core/samp_teras.h, semua platform.
// Fungsi dalaman teras SA-MP (tiada kod GTA) untuk mc/samp/game_mobile.
#pragma once

#include "mc_samp.h"

namespace mcsamp
{
// Nama pemain dari launcher ("" kalau tiada).
const char *nama_pemain();

// Proses mesej UI mcui yang beratur (mc_ui_terima). Dipanggil thread game, setiap frame.
void proses_ui();

// Keadaan untuk UI mcui sekarang (kad menyambung): dihantar semula setiap kali mcui hantar "ready".
void hantar_keadaan_ui();
}  // namespace mcsamp
