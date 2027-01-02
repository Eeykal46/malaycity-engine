// C++17, server/plugin/cef/old_names.h, plugin server open.mp.
// Nama CEF lama MALAYCITY (eeykal46.inc dan plugin Android lama) di atas halaman yang sama dengan cef_...: skrip lama, .amx pun, jalan tanpa diubah.
//   CefCreateBrowser, CefEmitEvent, CefDestroyBrowser, CefDestroyAllBrowsers, CefSetBrowserTouchable, CefNavigate, CefBringToFront,
//   CEF_GetPlatform
//   OnCefEvent(playerid, browserid, event[], args[])      OnCefPlatformDetected(playerid, platform): 1 telefon, 2 PC
// Halamannya memakai eeykal46_cef_unified.js, yang membungkus cef.js: event "__cef_<event>" membawa "<halaman>|<json>", dan "__cef_in" membawa
// "<halaman>|<event>|<json>" balik.
#pragma once

#include "../core/plugin.h"

#include <string>
#include <vector>

namespace malaycity
{
const std::vector<AMX_NATIVE_INFO> &old_natives();
void old_names_start(Host &host);

// App seorang pemain sudah menjawab. true = skrip ni sudah diberitahu dengan cara lama, OnCefInitialize tak patut dipanggil
bool old_player_answered(IPawnScript &script, int player);
void old_player_left(int player);

// Event dari halaman. false = bukan dari halaman lama, atau tiada skrip yang mendengarnya
bool old_event(int player, const std::string &event, const std::string &arguments);
}  // namespace malaycity
