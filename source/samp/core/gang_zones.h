// C++, source/samp/core/gang_zones.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC; tiada kod GTA)
// S15a zon geng di radar + peta menu jeda: GangZoneShow (RPC 108: i16 id 0-1023, min x, min y, maks x, maks y, warna
// bait R G B A), GangZoneHide (120: id), GangZoneFlash (121: id, warna), GangZoneStopFlash (85: id). Semua zon berkelip
// serentak, tukar warna setiap 500 ms (SA-MP PC). Teras simpan zon + potong segi empat pada kotak radar; jambatan
// game_mobile/gang_zone_gta.cpp lukis ikut turutan id dalam pintu #138 (atas gambar peta, bawah ikon).
#pragma once

#include <cstdint>
#include <map>

class RakClientInterface;

namespace mcsamp
{
struct GangZone
{
    float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;  // barat, selatan, timur, utara
    uint32_t color = 0, flash = 0;                      // RGBA; flash = color bila tak berkelip
};

void register_gang_zone_rpcs(RakClientInterface *k);
void gang_zones_reset();                         // putus / gmx
const std::map<uint16_t, GangZone> &gang_zones();  // ikut id: dilukis ikut turutan ni, id besar di atas
bool gang_zones_flash_on(uint32_t ms);           // fasa kelip pada masa ni: true = warna flash

// Segi empat zon dalam ruang radar (4 titik ikut keliling, dah dipusing ikut radar) dipotong pada kotak -1..1. Pulang
// bilangan titik poligon: 0 = di luar radar, atau 3..8. CRadar::ClipRadarPoly GTA tak dipakai: bahagian zon hilang pada
// sesetengah sudut (fixes.inc GangZoneCreate) dan zon terbalik boleh melimpah tatasusunan 8 titiknya.
int clip_to_radar(const float corner[4][2], float out[8][2]);
}  // namespace mcsamp
