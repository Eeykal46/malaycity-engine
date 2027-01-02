// C++, source/samp/core/vehicle_sync.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S7b sync kenderaan tambahan (SENARAI_SAMP S7):
// - Sync 209 kenderaan tanpa pemandu: pemain sendiri hantar bila kenderaan kosong bergerak (ditolak / dilanggar) dan
//   dia pemain paling dekat, atau dia penumpang pertama kenderaan tanpa pemandu (client R5 ProcessUnoccupiedSync);
//   terima dari pemain lain = kenderaan tu ikut (StoreUnoccupiedSyncData).
// - Treler: RPC 148 AttachTrailerToVehicle / 149 DetachTrailerFromVehicle, treler dalam sync pemandu 200 (hantar +
//   terima), sync 210 treler (pemandu hantar setiap kali sync 200 dihantar, terima = treler pemain lain ikut).
// - RPC 167 DisableRemoteVehicleCollisions.
// Tiada kod GTA (game.h). Thread game sahaja.
#pragma once

#include <cstdint>

class RakClientInterface;
struct Packet;

namespace mcsamp
{
void register_vehicle_sync_rpcs(RakClientInterface *client);
bool vehicle_sync_packet(Packet *p);     // 209 + 210 dari server; true = paket diurus di sini
void vehicle_sync_process(uint32_t now);  // setiap frame bila pemain sendiri hidup (Active): hantar 209
// Sync 200 pemain sendiri (vehicles.cpp): id treler yang kenderaan ni tarik (0 = tiada, macam R5) dan hantar 210
// selepas paket 200 keluar.
uint16_t vehicle_sync_local_trailer(uint16_t cab);
void vehicle_sync_send_trailer(uint16_t cab, uint16_t trailer);
// Sync 200 pemain lain (vehicles.cpp): treler dalam paket (0 = tiada) = sambung / lepas treler kenderaan dia.
void vehicle_sync_remote_trailer(uint16_t player, uint16_t cab, uint16_t trailer);
void vehicle_sync_moved(uint16_t id);      // server memindahkannya: tempat lamanya dilupakan
void vehicle_sync_destroyed(uint16_t id);  // kenderaan GTA dibuang (StreamOut / bangkai / putus)
void vehicle_sync_disconnected();
}  // namespace mcsamp
