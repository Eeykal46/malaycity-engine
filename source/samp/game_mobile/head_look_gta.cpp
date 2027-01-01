// C++, source/samp/game_mobile/head_look_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// Kepala pemain ikut arah pandangan (audit S0-S14, 22 Dis 2026; SAMP_TERTINGGAL.md C2). Cara SA-MP PC (R5 CLocalPlayer / CRemotePlayer:
// "FollowPedSA") dan client Android lama (CPlayerPed::ProcessHeadLook): titik 20 m di hadapan kamera (pemain sendiri: kamera GTA; pemain
// lain: depan kamera dalam aim 203 terakhir dia), dan setiap 200 ms IKChainManager_c::LookAt ke titik tu. GTA sendiri hadkan: ped hidup,
// di skrin, dalam 20 m dari kamera, bukan sedang minum / merokok; leher ada had sudut. Bukan semasa edit objek. /headmove matikan /
// hidupkan (macam PC).
// Lain dari PC (1 Jan 2027, video dia atas motosikal): PC memusingkan kepala pemain lain hanya semasa dia berjalan kaki, sedangkan di skrinnya
// sendiri kepalanya berpusing atas motosikal dan dalam kereta juga. Di sini semua orang nampak yang sama. Client PC tak menghantar 203
// semasa memandu: aim yang lama (dari masa dia berjalan kaki) tak dipakai dalam kenderaan.
#include "../core/client_settings.h"
#include "../core/local_player.h"
#include "../core/network.h"
#include "../core/object_edit.h"
#include "../core/weapons.h"
#include "remote_gta.h"

#include "Code/Core/Camera.h"
#include "Code/Core/player.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Ragdoll/IKChain.h"

#include <cmath>

namespace
{
constexpr int Slots = 1004;  // MAX_PLAYERS 0.3.7
constexpr uint32_t AimMs = 300, LookMs = 200;  // PC: 1000, kepala tersentak-sentak sekali sesaat
constexpr uint32_t SeatedFresh = 2500;        // pemandu dan penumpang menghantar 203 setiap 0.3 - 1 s
constexpr float Ahead = 20.0f;

struct Look
{
    bool aimed = false;
    uint32_t aimed_at = 0, looked_at = 0;
    CVector offset = CVector(0.0f, 0.0f, 0.0f);
};
Look Looks[Slots], Mine;
char Name[] = "FollowPedSA";

void look(Look &l, CPed *ped, const CVector &front, uint32_t now, int32 time)
{
    if (!l.aimed || now - l.aimed_at > AimMs)
    {
        if (!std::isfinite(front.x) || !std::isfinite(front.y) || !std::isfinite(front.z) || front.MagnitudeSqr() < 0.0001f)
            return;
        l.offset = front * Ahead;
        l.aimed = true;
        l.aimed_at = now;
    }
    if (now - l.looked_at <= LookMs)
        return;
    l.looked_at = now;
    const CVector at = ped->GetPosition() + l.offset;
    RwV3d target = {at.x, at.y, at.z};
    g_ikChainMan.LookAt(Name, ped, NULL, time, -1, &target, false, 0.1f, 500, 3, false);
}
}  // namespace

namespace mcsamp
{
namespace game
{
void head_look_local(uint32_t now)
{
    CPlayerPed *ped = FindPlayerPed(-1);
    if (!ped || !client_settings().head_move || !local_player_spawned() || object_editing() || !ped->GetRwObject())
        return;
    look(Mine, ped, TheCamera.Cams[TheCamera.ActiveCam].Front, now, 2000);
}

void head_look_remote(uint16_t id, CPed *ped, uint32_t now)
{
    float front[3];
    if (id >= Slots || !client_settings().head_move || player(id).npc || !ped->GetRwObject() ||
        !remote_aim_front(id, front, ped->m_nPedFlags.bInVehicle ? SeatedFresh : 0))
        return;
    look(Looks[id], ped, CVector(front[0], front[1], front[2]), now, 1000);
}

void head_look_reset(uint16_t id)
{
    if (id < Slots)
        Looks[id] = Look();
}
}  // namespace game
}  // namespace mcsamp
