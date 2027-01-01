// C++, source/samp/core/vehicle_mods.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S8a mod kenderaan (SENARAI_SAMP S8):
// - StreamInVehicle 164: warna (bait warna + warna badan i32 di hujung, 0-255), 14 komponen, paintjob. Siren (addsiren)
//   dipasang masa kenderaan dicipta (game::VehicleSpawn::siren).
// - RPC 96 ScmEvent dari server: paintjob (1), komponen (2), warna (3), pemain lain masuk / keluar bengkel mod (4: kita
//   penumpang kenderaan dia = interior bengkel + kawalan mati, macam R5).
// - RPC 57 RemoveVehicleComponent (juga bila skrip server tolak komponen dalam OnVehicleMod, open.mp).
// - RPC 96 ke server: event skrip SA-MP 09C6 dalam bengkel mod (carmod1 dalam SAMP/script.img): paintjob, komponen,
//   warna, masuk / keluar (OnVehiclePaintjob / OnVehicleMod / OnVehicleRespray / OnEnterExitModShop).
// - Setiap frame: warna server dikekalkan pada kenderaan GTA kecuali pemandu kita dalam bengkel mod (R5
//   CVehicle::UpdateColor).
// Tiada kod GTA (game.h). Thread game sahaja.
#pragma once

#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
// Mod dalam StreamInVehicle (open.mp StreamInVehicle: Mods, Paintjob, Colour1 / 2, BodyColour1 / 2, Siren)
struct VehicleModsSpawn
{
    uint8_t mods[14] = {};                 // komponen - 999 (0 = slot kosong)
    uint8_t paintjob = 0;                  // 0 = tiada, 1..3 = paintjob 0..2
    uint8_t color1 = 0xFF, color2 = 0xFF;  // bait warna (0xFF = warna asal GTA)
    int32_t body1 = -1, body2 = -1;        // warna badan dari ChangeVehicleColor (-1 = tiada)
    bool siren = false;                    // addsiren (sudah dipasang masa dicipta, untuk log)
};

void register_vehicle_mods_rpcs(RakClientInterface *client);
void vehicle_mods_created(uint16_t id, const VehicleModsSpawn &m);  // vehicles.cpp lepas vehicle_create (StreamIn)
void vehicle_mods_destroyed(uint16_t id);  // vehicles.cpp sebelum kenderaan GTA dibuang (StreamOut / ganti / putus)
void vehicle_mods_process(uint32_t now);   // setiap frame bila disambung: warna server dikekalkan, bengkel mod yang ditinggalkan
void vehicle_mods_disconnected();

// Pintu skrip SA-MP 09C6 (game_mobile/vehicle_mods_gta.cpp): event bengkel mod kenderaan yang kita pandu. type 1
// paintjob (a1 = paintjob, -1 buang), 2 komponen (a1), 3 warna (a1, a2), 4 masuk (a1 = 1, a2 = kedai 1..3) / keluar
// (a1 = 0). Hantar RPC 96 (R5 GameProcessOutgoingEvent) + kesan pada kenderaan sendiri (warna, dalam bengkel).
void vehicle_mods_script_event(uint32_t type, uint16_t id, uint32_t a1, uint32_t a2);

// Komponen sah untuk model kenderaan (vehicle_components.cpp, jadual open.mp SDK)
bool valid_component(int32_t model, int32_t component);
}  // namespace mcsamp
