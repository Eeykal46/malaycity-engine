// C++, source/samp/core/vehicle_state.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S7a keadaan kenderaan dari server, kerosakan, mati (SENARAI_SAMP S7):
// - RPC 24 SetVehicleParams (SetVehicleParamsEx / ForPlayer / CarDoors / CarWindows): enjin, lampu, penggera, kunci
//   pintu, bonet, but, objektif, siren, 4 pintu, 4 tingkap. RPC 161 (versi lama: objektif + kunci) juga diterima.
// - RPC 106 dua arah: SetVehicleDamageStatus (server -> client, panel / pintu / lampu / tayar) dan
//   OnVehicleDamageStatusUpdate (pemandu hantar kerosakan kenderaan sendiri bila berubah).
// - RPC 136 OnVehicleDeath: kenderaan musnah (nyawa 0) atau tenggelam dilapor sekali; bangkai dibuang 15 s kemudian.
// - RPC 123 SetVehicleNumberPlate, RPC 65 LinkVehicleToInterior.
// - Setiap frame (client R5 CVehiclePool::Process): enjin / lampu ikut params (mod manual / automatik), kenderaan
//   yang bukan dipandu kita kebal (kerosakan ikut sync pemandu), penanda objektif.
// - Kerosakan dalam StreamInVehicle (164) dipakai bila kenderaan dicipta.
// Tiada kod GTA (game.h). Thread game sahaja.
#pragma once

#include <cstdint>

#include "game.h"

class RakClientInterface;

namespace mcsamp
{
void register_vehicle_state_rpcs(RakClientInterface *client);
void vehicle_state_created(uint16_t id, const game::VehicleDamage &damage);  // vehicles.cpp lepas vehicle_create
void vehicle_state_destroyed(uint16_t id);  // vehicles.cpp sebelum kenderaan GTA dibuang (StreamOut / ganti / putus)
void vehicle_state_process(uint32_t now);   // setiap frame bila disambung
void vehicle_state_disconnected();
}  // namespace mcsamp
