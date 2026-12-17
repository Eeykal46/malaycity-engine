// mc/samp/core/vehicle_weapons.h - S9g senjata kenderaan udara pemain lain (teras, tiada kod GTA)
#pragma once

#include <cstdint>

namespace mcsamp
{
// Sync 200 pemandu: kekunci pad PC -> senapang / roket / flare / peluru berpandu (Hunter, Seasparrow, RC Baron, Rustler,
// Hydra). Dipanggil setiap paket 200 dari vehicles.cpp.
void remote_vehicle_weapons(uint16_t id, uint16_t vehicle, int model, uint16_t keys);
void remote_vehicle_weapons_reset(uint16_t id);  // pemain keluar / strim keluar
bool vehicle_air_weapons(int model);             // model ada senjata kenderaan udara
}  // namespace mcsamp
