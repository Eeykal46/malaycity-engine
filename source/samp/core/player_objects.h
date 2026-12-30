// C++, source/samp/core/player_objects.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S12c objek pada tulang pemain: SetPlayerAttachedObject 113 (open.mp NetCode object.hpp: u16 pemain, u32 slot 0-9,
// bit cipta, [u32 model, u32 tulang SA-MP 1-18, vec3 offset, vec3 putaran, vec3 skala, u32 warna 1, u32 warna 2]).
// Teras simpan slot (pemain sendiri + pemain lain dalam strim); jambatan (game_mobile/player_object_gta.cpp) cipta
// objek GTA dan letak setiap frame di matriks tulang ped selepas CRenderer::PreRender (pintu #44, macam client lama
// CWorld::ProcessPedsAfterPreRender). S12d: warna bahan 1 + 2 = bahan 0 + 1 (jambatan material_gta.cpp).
#pragma once

#include <cstddef>
#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
constexpr int PlayerObjectSlots = 10;  // MAX_PLAYER_ATTACHED_OBJECTS

struct PlayerObject
{
    int32_t model = 0;  // model GTA dipakai (tiada maklumat / ped / kenderaan = tanda soal 18631)
    int32_t server_model = 0;  // model dari server (S13: OnPlayerEditAttachedObject mesti sama dengan slot server)
    int bone = 0;       // tulang SA-MP 1-18
    int gta_bone = 0;   // tag tulang GTA (BONETAG_*)
    float offset[3] = {0.0f, 0.0f, 0.0f};
    float rot[3] = {0.0f, 0.0f, 0.0f};   // darjah, diputar paksi tempatan X, Y, Z (RwMatrixRotate PRECONCAT)
    float scale[3] = {1.0f, 1.0f, 1.0f};
    uint32_t color[2] = {0, 0};          // warna bahan 1 + 2 dari server (ABGR), 0 = warna asal
    uint32_t version = 0;                // bertambah setiap kali slot ditukar (jambatan cipta semula objek)
};

struct PlayerObjectRef
{
    uint16_t player;
    int slot;
    const PlayerObject *object;
};

void register_player_object_rpcs(RakClientInterface *k);

// Semua slot yang ada sekarang (turutan pemain, slot). Pulangkan bilangan ditulis ke out (paling banyak max).
size_t player_objects_list(PlayerObjectRef *out, size_t max);
size_t player_objects_count();
// S13 editor (EditAttachedObject): slot untuk diubah (offset / putaran / skala dibaca jambatan setiap frame, versi
// kekal = objek GTA tak dicipta semula). NULL = slot kosong.
PlayerObject *player_object_slot(uint16_t player, int slot);
// Pemain lain keluar strim / keluar server: slot dia dibuang (server hantar semula bila stream masuk, macam open.mp
// ObjectComponent::onPlayerStreamIn).
void player_objects_clear(uint16_t player);
// Putus / gmx: semua dibuang.
void player_objects_reset();

// Tulang SA-MP 1-18 -> tag tulang GTA (client lama GetInternalBoneIDFromSampID, disahkan dengan jadual GTA
// ConvertPedNode2BoneTag). 0 = tulang tak sah.
int samp_bone_to_gta(int bone);
const char *samp_bone_name(int bone);
}  // namespace mcsamp
