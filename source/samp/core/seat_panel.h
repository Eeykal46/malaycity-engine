// C++, source/samp/core/seat_panel.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S6c butang G (pilihan user 3b1 "panel tab gaya launcher + ikon stereng / kerusi user", 14 Dis 2026): ganti kekunci
// G SA-MP PC untuk skrin sentuh. Kenderaan server terdekat yang boleh dinaiki: titik pintu sahaja bila 8-15 m, panel
// kerusi bila < 8 m (jarak butang G client Android lama GbuttonEnterVehicleAsPassenger): nama kenderaan, kerusi
// penumpang kosong, baris "Driver seat" + "Passenger seat". Ketik baris = task naik GTA dengan animasi (client R5
// CPlayerPed::EnterVehicle); RPC 26 dihantar vehicles.cpp bila task bermula (sama laluan butang kereta GTA). Semasa naik
// panel tunjuk "Entering..." pada kenderaan sasaran (termasuk naik dengan butang kereta GTA), hilang bila duduk.
// mcui: "gp" = keadaan panel (JSON, null = sorok), "gq" = titik pintu [x, y] pecahan skrin (null = luar skrin).
// Tiada kod GTA (game.h). Thread game sahaja.
#pragma once

#include <cstdint>

namespace mcsamp
{
void seat_panel_process(uint32_t now);    // setiap frame bila pemain spawn + hidup (local_player_process)
void seat_panel_hide();                  // tak spawn / mati / putus: panel + titik disorok
void seat_panel_tap(const char *args);   // mcui "gseat" [id kenderaan, 1 penumpang / 0 pemandu]
void seat_panel_nearest_passenger();     // kekunci G papan kekunci PC / gamepad: kenderaan terdekat < 8 m, tanpa panel
void seat_panel_resend_ui();             // mcui "ready" (WebView dimuat semula): keadaan dihantar semula
void seat_panel_disconnected();
}  // namespace mcsamp
