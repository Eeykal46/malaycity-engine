// C++, source/samp/game_mobile/remote_goggles_gta.cpp, semua platform (source GTA 2.10: iOS, Android, PC)
// Kaca mata malam dan haba (senjata 44, 45) di muka pemain lain. GTA: butang tembak = animasi memakainya (CTaskComplexUseGoggles, pemain
// sahaja), kemudian modelnya berpindah dari tangan ke muka dan skrin pemain itu bertukar warna. Di sini animasi dan modelnya sahaja: bendera
// kesan skrin GTA satu untuk seluruh permainan, jadi ia tak disentuh. Client kita memberitahu sama ada ia di mukanya (bait delta 207);
// SA-MP PC tidak, jadi setiap tekan butang tembak menukarnya, macam di skrin PC.
#include "../core/game.h"
#include "remote_gta.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Core/Timer.h"
#include "Code/Peds/Ped.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"

#include <algorithm>

namespace
{
constexpr int Slots = 1004;
constexpr uint16_t KeyFire = 4;
constexpr uint32 Longest = 2500;  // ms: animasi yang tak pernah habis (bloknya dibuang) tak menahan apa-apa

struct Goggles
{
    uint8_t type = WEAPONTYPE_NIGHTVISION;
    bool heard = false, on = false, key = false;
    uint32 until = 0;  // animasi memakai / menanggalkan masih main
};
Goggles All[Slots];
bool NoScreenEffect;

bool is_goggles(uint8_t weapon)
{
    return weapon == WEAPONTYPE_NIGHTVISION || weapon == WEAPONTYPE_INFRARED;
}

void play(CPed *ped, Goggles &g)
{
    const int32 block = CAnimManager::GetAnimationBlockIndex(CAnimManager::GetAnimBlockName(ANIM_ATTACK_GOGGLES));
    if (block < 0 || !CAnimManager::GetAnimationBlock(block)->m_loaded)
        return;
    CAnimBlendAssociation *a = CAnimManager::BlendAnimation((RpClump *)ped->GetRwObject(), ANIM_ATTACK_GOGGLES, ANIM_WEAPON_ATTACK, 4.0f);
    g.until = CTimer::GetTimeInMilliseconds() + std::min((uint32)(a->GetTotalTime() * 1000.0f), Longest);
}

// CPed::PutOnGoggles / TakeOffGoggles tanpa kesan skrin
void wear(CPed *ped, const Goggles &g, bool on)
{
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo((eWeaponType)g.type, WEAPONSKILL_STD);
    if (!wi || !mcsamp::game::require_model(wi->GetModelId()))
        return;
    if (on)
        ped->AddGogglesModel(wi->GetModelId(), &NoScreenEffect);
    else
        ped->RemoveGogglesModel();
    CWeapon *held = ped->GetWeapon();
    if (!is_goggles((uint8_t)held->m_eWeaponType) || held->m_bDontPlaceInHand == on)
        return;
    if (on)
        ped->RemoveWeaponModel(wi->GetModelId());
    held->m_bDontPlaceInHand = on;
    if (!on)
        ped->AddWeaponModel(wi->GetModelId());
}
}  // namespace

namespace mcsamp
{
namespace game
{
void remote_goggles(uint16_t id, CPed *ped, const OnFoot &d)
{
    if (id >= Slots || !ped->GetRwObject() || !ped->IsAlive())
        return;
    Goggles &g = All[id];
    const uint8_t weapon = d.weapon & 63;
    const HisAnimation his = his_animation(d);
    const bool key = (d.keys & KeyFire) != 0, pressed = key && !g.key && is_goggles(weapon) && g.heard;
    g.key = key;
    if (is_goggles(weapon))
        g.type = weapon;
    const uint32 now = CTimer::GetTimeInMilliseconds();
    const bool busy = g.until && now < g.until;
    if (pressed && !busy)
    {
        play(ped, g);
        if (!his.ours)
            g.on = !g.on;
    }
    if (his.ours && !his.swims)
        g.on = his.goggles;
    g.heard = true;
    if ((ped->m_pGogglesClump != NULL) != g.on && !(g.until && now < g.until))
        wear(ped, g, g.on);
}

void remote_goggles_reset(uint16_t id)
{
    if (id < Slots)
        All[id] = Goggles();
}
}  // namespace game
}  // namespace mcsamp
