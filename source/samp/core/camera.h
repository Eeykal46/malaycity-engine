// C++, source/samp/core/camera.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S16a gerakan kamera dari server (docs/SAMP_FASA.md S16): InterpolateCameraPos / InterpolateCameraLookAt (RPC 82) dan
// AttachCameraToObject / AttachCameraToPlayerObject (RPC 81). SetPlayerCameraPos / LookAt / SetCameraBehindPlayer (157,
// 158, 162) kekal dalam local_player.cpp (S2). Tiada kod GTA. Thread game sahaja.
#pragma once

class RakClientInterface;

namespace mcsamp
{
void register_camera_rpcs(RakClientInterface *k);  // network.cpp
// 157 / 158 / 162 / spawn / pandangan spectate: kamera tak lagi ikut objek (PC: setiap fungsi kamera lupakan objek)
void camera_detach(const char *why);
// Pintu #139 (awal CCamera::Process, setiap frame): kamera diletak di objek yang diikut
void camera_follow();
void camera_reset();  // putus / gmx
}  // namespace mcsamp
