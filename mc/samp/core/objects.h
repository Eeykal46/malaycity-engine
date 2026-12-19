// C++, mc/samp/core/objects.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S12a objek server: CreateObject 44, SetObjectPosition 45, SetObjectRotation 46, DestroyObject 47, MoveObject 99,
// StopObject 122. Teras simpan keadaan + kira gerakan (garis lurus ikut laju, putaran slerp ikut jarak macam SA-MP);
// kerja GTA lewat game:: (game_mobile/object_gta.cpp). S12b: objek dilekat (CreateObject ke kenderaan / objek,
// AttachObjectToPlayer 75) + surfing objek (surfing.cpp). S12d bahan (SetObjectMaterial 84 + dalam CreateObject),
// S12e teks bahan (dilukis material_text.cpp, 2 sebingkai). S12f jarak lukis CreateObject + kamera tembus (bait
// CreateObject + SetObjectNoCameraCol 169); RemoveBuildingForPlayer dalam buildings.cpp.
#pragma once

#include <cstddef>
#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
void register_object_rpcs(RakClientInterface *k);

// Setiap frame (selepas network_process): objek bergerak (MoveObject) dikemas kini, cipta yang gagal dicuba lagi.
void objects_process();
// Putus sambungan / gmx: semua objek dibuang (R5 CNetGame::ResetObjectPool).
void objects_reset();

size_t objects_count();
// S12b surfing: objek ni sedang bergerak / dilekat ke kenderaan / dilekat ke objek bergerak (client lama
// CObject::AttachedToMovingEntity). Hanya objek macam ni dihantar dalam sync on-foot (id + 2000).
bool object_surfable(uint16_t id);

// Matematik putaran (fungsi tulen, diuji tanpa game): darjah SA-MP -> paksi matriks GTA (CMatrix::SetRotate:
// right / forward / up), kuaternion (x, y, z, w) <-> paksi, slerp laluan terpendek.
struct ObjectAxes
{
    float right[3], forward[3], up[3];
};
ObjectAxes object_axes_from_degrees(float rx, float ry, float rz);
void object_quat_from_axes(const ObjectAxes &a, float q[4]);
ObjectAxes object_axes_from_quat(const float q[4]);
void object_quat_slerp(const float a[4], const float b[4], float t, float out[4]);
}  // namespace mcsamp
