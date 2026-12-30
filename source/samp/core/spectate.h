// C++, source/samp/core/spectate.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S16b spectate SA-MP 0.3.7 (docs/SAMP_FASA.md S16): TogglePlayerSpectating (RPC 124), PlayerSpectatePlayer (126),
// PlayerSpectateVehicle (127) dan sync penonton (paket 212). Tiada kod GTA. Thread game sahaja.
#pragma once

#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
void register_spectate_rpcs(RakClientInterface *k);  // network.cpp
bool spectating();  // server suruh menonton (sudah spawn atau belum: kamera log masuk server RP pun guna mod ni)
// Setiap frame selagi menonton (local_player_process): sync 212, badan sendiri disimpan atas kamera, pandangan dipasang.
// body = badan sendiri boleh diurus (false = GTA masih jalankan aliran mati).
void spectate_process(uint32_t now, bool body);
void spectate_view_lost();   // spawn / SetCameraBehindPlayer semasa menonton: pandangan dipasang semula
void spectate_view_taken();  // InterpolateCamera: kamera skrip pegang pandangan
void spectate_view_attached();  // AttachCameraToObject: sama, arah pandang bebas (kamera terbang)
void spectate_view_placed();  // SetPlayerCameraLookAt: sama, tapi hanya bila tiada sasaran
void spectate_player_quit(uint16_t id);
// Ped / kenderaan GTA dibuang atau diganti. Kalau kamera sedang di situ: dipasang semula pada yang baru dalam frame sama
// (server buang + cipta semula dia masa spawn / respawn), atau tiada sasaran kalau dia tak dicipta semula.
void spectate_player_removed(uint16_t id);
void spectate_vehicle_removed(uint16_t id);  // ServerQuit pemain yang ditonton = berhenti menonton (PC)
void spectate_stop(const char *why);     // berhenti tanpa spawn (mati semasa menonton: local_player.cpp urus)
void spectate_reset();                   // putus / gmx
const char *spectate_status();           // garis debug: "spectating player 3", "" kalau tidak
}  // namespace mcsamp
