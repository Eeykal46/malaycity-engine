// C++, source/samp/core/passenger_button.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S6c: naik kenderaan sebagai penumpang macam kekunci G SA-MP PC: kenderaan server yang paling dekat, bawah 8 m, lari ke pintu
// dengan animasi. PC, papan kekunci dan gamepad: kekunci G. Skrin sentuh: satu butang bulat gaya GTA dengan ikon kerusi di
// sebelah butang kereta GTA (pilihan user nombor 2, 31 Dis 2026, demo tools/demo/demo_g2.html); nampak bila kenderaan yang
// paling dekat tu ada kerusi penumpang kosong. Pemandu = butang kereta GTA sendiri, macam F / ENTER.
// (Panel "Driver seat / Passenger seat" dengan titik pintu, 14 - 31 Dis 2026, dibuang atas permintaan user.)
// RPC 26 dihantar vehicles.cpp bila task naik bermula. mcui: "pb" = [x, y, jejari] butang (pecahan lebar, tinggi, lebar skrin),
// null = sorok; "pseat" = butang ditekan. Tiada kod GTA (game.h). Thread game sahaja.
#pragma once

namespace mcsamp
{
void passenger_button_process();    // setiap frame bila pemain spawn + hidup (local_player_process)
void passenger_button_hide();       // tak spawn / mati / menonton / putus
void passenger_button_pressed();    // mcui "pseat"
void passenger_key_pressed();       // kekunci G papan kekunci PC / gamepad
void passenger_button_resend_ui();  // mcui "ready" (WebView dimuat semula)
void passenger_button_disconnected();
}  // namespace mcsamp
