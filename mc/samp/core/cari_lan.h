// C++, mc/samp/core/cari_lan.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Cari server SA-MP dalam WiFi yang sama (server ujian di laptop): query SA-MP 'i' (info) unicast ke setiap alamat
// subnet pada satu port. Bukan siaran (broadcast): iOS 14+ perlukan entitlement multicast untuk siaran, unicast LAN
// cuma perlukan izin "Rangkaian Setempat" (NSLocalNetworkUsageDescription). Thread latar, tak sekat thread game.
#pragma once

#include <cstdint>

namespace mcsamp
{
struct ServerLan
{
    char ip[16] = {};      // "192.168.1.5"
    int port = 0;
    char nama[128] = {};   // hostname server (cp1252)
    char mod[64] = {};     // teks gamemode
    int pemain = 0;
    int maks = 0;
    bool kata_laluan = false;
};

// Mula cari (sekali): imbas setiap 3 s sampai jumpa satu server. Pulang false kalau platform tiada sokongan.
bool cari_lan_mula(int port);

// true bila server dijumpai (sekali sahaja; panggilan seterusnya pulang false).
bool cari_lan_hasil(ServerLan &hasil);

// Keadaan imbasan terkini untuk notis mcui (teks English di rangkaian.cpp): Cari = sedang cari, TiadaWifi = tiada
// rangkaian setempat (WiFi/hotspot), TiadaIzin = semua query gagal dihantar (izin Rangkaian Setempat belum diberi),
// Gagal = soket UDP gagal / platform belum ada cari WiFi.
enum class KeadaanLan
{
    Cari,
    TiadaWifi,
    TiadaIzin,
    Gagal
};
KeadaanLan cari_lan_keadaan();

// Teks keadaan. Penuh untuk log ("en0 192.168.1.20/24, 253/253 alamat port 7777, cubaan 3"), ringkas untuk kad mcui
// ("cubaan 3, 253 alamat", "izinkan Rangkaian Setempat ...").
void cari_lan_status(char *keluar, unsigned saiz, bool ringkas = false);
}  // namespace mcsamp
