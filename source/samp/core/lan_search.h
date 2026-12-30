// C++, source/samp/core/lan_search.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Cari server SA-MP dalam WiFi yang sama (server ujian di laptop): query SA-MP 'i' (info) unicast ke setiap alamat
// subnet pada satu port. Bukan siaran (broadcast): iOS 14+ perlukan entitlement multicast untuk siaran, unicast LAN
// cuma perlukan izin "Rangkaian Setempat" (NSLocalNetworkUsageDescription). Thread latar, tak sekat thread game.
#pragma once

#include <cstdint>

namespace mcsamp
{
struct LanServer
{
    char ip[16] = {};      // "192.168.1.5"
    int port = 0;
    char name[128] = {};   // hostname server (cp1252)
    char gamemode[64] = {};     // teks gamemode
    int players = 0;
    int max_players = 0;
    bool password = false;
};

// Mula cari (sekali): imbas setiap 3 s sampai jumpa satu server. Pulang false kalau platform tiada sokongan.
bool lan_search_start(int port);

// true bila server dijumpai (sekali sahaja; panggilan seterusnya pulang false).
bool lan_search_result(LanServer &result);

// Keadaan imbasan terkini untuk notis mcui (teks English di network.cpp): Cari = sedang cari, NoWifi = tiada
// rangkaian setempat (WiFi/hotspot), NoPermission = semua query gagal dihantar (izin Rangkaian Setempat belum diberi),
// Gagal = soket UDP gagal / platform belum ada cari WiFi.
enum class LanState
{
    Searching,
    NoWifi,
    NoPermission,
    Failed
};
LanState lan_search_state();

// Teks keadaan. Penuh untuk log ("en0 192.168.1.20/24, 253/253 alamat port 7777, cubaan 3"), ringkas untuk kad mcui
// ("cubaan 3, 253 alamat", "izinkan Rangkaian Setempat ...").
void lan_search_status(char *out, unsigned size, bool brief = false);
}  // namespace mcsamp
