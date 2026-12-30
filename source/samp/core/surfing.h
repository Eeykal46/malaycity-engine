// C++, source/samp/core/surfing.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S8c surfing kenderaan (SENARAI_SAMP S8): pemain sendiri berdiri atas kenderaan SA-MP yang bergerak.
// - Setiap frame berjalan kaki: kenderaan yang dipijak ped (ada pemandu, atau gerabak keretapi 569 / 570, dalam 30 m) =
//   menumpang; masih jatuh ke atasnya = belum (SA-MP PC: benda yang dipijak). Kayu bedik dilepas = ped dikunci pada kenderaan (kedudukan ikut offset, laju ikut kenderaan); kayu bedik
//   ditekan = offset dikira semula (berjalan atas kenderaan). Lompat = henti.
// - Sync on-foot 207: id kenderaan + offset ped dalam ruang kenderaan (server: GetPlayerSurfingVehicleID).
// - Henti juga bila naik kenderaan, mati, SetPlayerPos / SetPlayerPosFindZ, kenderaan dibuang (macam R5).
// Ditulis semula dari client Android lama (net/localplayer.cpp ProcessSurfing + UpdateSurfing) dan client SA-MP 0.3.DL
// R5 (CLocalPlayer::ProcessSurfing / ApplySurfingPhysics / ClearSurfingState). Pemain lain menumpang: dipapar jambatan
// (remote_gta.cpp), log dalam remote_players.cpp. S12b: objek bergerak (id sync 2000 + id objek) sama macam kenderaan.
// Tiada kod GTA (game.h). Thread game sahaja.
#pragma once

#include <cstdint>

namespace mcsamp
{
struct OnFoot;

// Sebelum sync dibaca setiap frame berjalan kaki (client lama UpdateSurfing): true = ped dipindah ke atas kenderaan,
// baca semula kedudukan.
bool surf_local_lock(const OnFoot &d);
// Hujung fizik GTA setiap frame (pintu mc_samp_after_physics, tempat SA-MP PC letak dia): kenderaan sudah di tempat baru,
// ped yang dikunci diletak semula, kalau tidak dia nampak tertinggal satu frame (0.4 m pada 90 km/j).
void surf_after_physics();
// Lepas sync dibaca (client lama ProcessSurfing): cari kenderaan di bawah ped, isi surf_id + sx sy sz dalam sync.
void surf_local_fill(OnFoot &d);
void surf_local_reset(const char *why);   // henti menumpang (log sekali bila sedang menumpang)
// Benda yang sedang ditumpang: id surf sync (kenderaan 1..1999, objek 2000 + id), 0 = tak menumpang. Rosak dari benda tu
// dan rosak jatuh (54) masa menumpang dibatalkan tanpa RPC 115 (SA-MP 0.3.7, pintu rosak combat_gta.cpp).
uint16_t surf_local_surface();
void surf_vehicle_destroyed(uint16_t id);  // kenderaan dibuang (StreamOut / DestroyVehicle): henti kalau itu yang ditumpang
void surf_object_destroyed(uint16_t id);   // S12b: objek dibuang (DestroyObject / cipta semula / putus)
}  // namespace mcsamp
