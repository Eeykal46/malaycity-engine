// C++, source/samp/core/camera_target.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S16c sasaran kamera (docs/SAMP_FASA.md S16): EnablePlayerCameraTarget (RPC 170) hidup = objek, kenderaan dan pemain
// yang berada di garis pandang kamera dilapor ke server (RPC 168: GetPlayerCameraTargetObject / Vehicle / Player / Actor).
// Tiada kod GTA. Thread game sahaja.
#pragma once

#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
void register_camera_target_rpcs(RakClientInterface *k);  // network.cpp
void camera_target_process(uint32_t now);                 // setiap frame selagi spawn (local_player_process)
void camera_target_reset();                               // putus / gmx
void camera_target_ids(uint16_t ids[4]);  // S19b /ctd: objek, kenderaan, pemain, aktor terakhir; 0xFFFF = tiada / RPC 170 mati

// Matematik (fungsi tulen, diuji tanpa game)
float camera_target_radius(float bound);  // jejari ujian: sfera kecil dibesarkan supaya boleh dipandang (PC)
// garis dari -> ke menyentuh sfera (macam CCollision::TestLineSphere)
bool camera_target_hit(const float from[3], const float to[3], const float centre[3], float radius);
}  // namespace mcsamp
