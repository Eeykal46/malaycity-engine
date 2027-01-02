// C++17, source/malaycity/cef/client_events.h, semua platform.
// Event yang app sendiri jawab, macam client samp-cef: halaman mengawal HUD GTA dan membaca nombor pemain tanpa melalui server.
//   game:hud:setComponentVisible (nama, nampak)   sorok / tunjuk satu bahagian HUD; kekal sampai ditukar atau server tiada lagi
//   game:data:pollPlayerStats (hidup, ms)         mula / henti game:data:playerStats, dan game:hud:newVisibleState terus dihantar
//   -> game:data:playerStats (nyawa, nyawa penuh, perisai, nafas, wanted, senjata, peluru dalam klip, semua peluru, wang, laju)
//   -> game:hud:newVisibleState (nampak)          seluruh HUD disorok / dipulangkan (F7, pilih kelas ...)
#pragma once

#include <string>

namespace malaycity
{
// values = teks hujah dipisah ruang, macam yang server terima. false = event biasa, milik server
bool client_event(const std::string &name, const std::string &values);
void client_events_frame();
void client_events_stop();  // server tiada lagi
}  // namespace malaycity
