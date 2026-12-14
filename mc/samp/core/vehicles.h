// C++, mc/samp/core/vehicles.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S6a kenderaan: StreamIn / StreamOut (RPC 164 / 165), RPC kenderaan dari server (159 kedudukan, 160 sudut, 91 laju,
// 147 nyawa, 70 PutPlayerInVehicle, 71 RemovePlayerFromVehicle), pemain sendiri: masuk / keluar (RPC 26 / 154 ke
// server), sync pemandu 200 + penumpang 211. Pemain lain dalam kenderaan (terima 200 / 211, RPC 26 / 154 dari server,
// animasi masuk / keluar) = S6b. Tiada kod GTA (game.h). Thread game sahaja.
#pragma once

#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
constexpr int MaxVehicles = 2000;  // MAX_VEHICLES 0.3.7
constexpr uint16_t NoVehicle = 0xFFFF;

void register_vehicle_rpcs(RakClientInterface *k);
void vehicles_connected();     // InitGame: keadaan pemain sendiri bermula semula
void vehicles_disconnected();  // putus / gmx: semua kenderaan dibuang
// Pemain sendiri setiap frame (Active): notis masuk / keluar; true = duduk dalam kenderaan (sync 200 / 211 dihantar di
// sini, on-foot 207 berhenti).
bool vehicles_local_process(uint32_t now);
bool vehicles_local_driver();  // pemain sendiri pemandu kenderaan server (untuk kadar aim 203)
bool vehicle_streamed(uint16_t id);
}  // namespace mcsamp
