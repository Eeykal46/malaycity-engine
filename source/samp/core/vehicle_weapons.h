// source/samp/core/vehicle_weapons.h - S9g senjata kenderaan udara + S9h turret pemain lain (teras, tiada kod GTA)
#pragma once

#include <cstdint>

namespace mcsamp
{
// Sync 200 pemandu: kekunci pad PC -> senapang / roket / flare / peluru berpandu (Hunter, Seasparrow, RC Baron, Rustler,
// Hydra, bot Predator). Dipanggil setiap paket 200 dari vehicles.cpp. before = kekunci dalam paket dia sebelum ni: dalam kenderaan yang
// baru, hanya yang tak ditekan di situ ialah tekanan baru (hon hidraulik yang sampai bersama kenderaannya pun dikira, macam SA-MP PC).
void remote_vehicle_weapons(uint16_t id, uint16_t vehicle, int model, uint16_t keys, uint16_t before);
void remote_vehicle_weapons_reset(uint16_t id);  // pemain keluar / strim keluar
bool vehicle_air_weapons(int model);             // model ada senjata kenderaan udara
// S9h turret: R5 CVehicle::HasTurret (Rhino 432, RC Tiger 564, bomba 407, SWAT 601). Pemandu sendiri hantar aim 203
// setiap kitaran sync 200 (arah turret = depan kamera); pemain lain: kekunci 200 (remote_vehicle_weapons) + aim 203 ni.
bool vehicle_has_turret(int model);
void remote_vehicle_weapons_aim(uint16_t id, uint8_t cam_mode, float fx, float fy, float fz);  // setiap aim 203
}  // namespace mcsamp
