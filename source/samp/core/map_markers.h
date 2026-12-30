// C++, source/samp/core/map_markers.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC; tiada kod GTA)
// S14b checkpoint: SetCheckpoint (RPC 107: vec3, float saiz), DisableCheckpoint (37), SetRaceCheckpoint (38: u8 jenis,
// vec3, vec3 seterusnya, float saiz), DisableRaceCheckpoint (39). Masuk / keluar dikira server dari kedudukan sync, jadi
// tiada RPC balik. Silinder merah / terowong lumba + penanda merah radar dilukis GTA, macam SA-MP PC.
// S14c peta: SetPlayerMapIcon (56: u8 slot 0-99, vec3, u8 ikon 0-63, u32 warna RGBA untuk ikon 0, u8 gaya), Remove (144:
// u8 slot), OnPlayerClickMap (119 ke server: vec3) bila pemain letak penanda destinasi atas peta GTA.
#pragma once

#include <cstddef>

class RakClientInterface;

namespace mcsamp
{
void register_map_marker_rpcs(RakClientInterface *k);
void map_markers_process();  // setiap frame (pintu #1, sebelum CSpecialFX::Update): silinder checkpoint, slot radar penuh
void map_markers_reset();    // putus / gmx
size_t map_icons();          // bilangan slot ikon dipakai

// Jambatan (pintu #51 dalam PlaceRedMarker) / peta MALAYCITY nanti: pemain letak penanda destinasi di titik peta ni.
void map_clicked(float x, float y);
}  // namespace mcsamp
