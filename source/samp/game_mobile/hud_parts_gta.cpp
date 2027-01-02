// C++, source/samp/game_mobile/hud_parts_gta.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// HUD GTA untuk halaman web server (game.h): bahagian yang disorok satu-satu, dan nombor yang HUD tunjukkan.
#include "../core/game.h"
#include "../core/player_state.h"

#include "mc_doors.h"

#include "Code/Core/Stats.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Peds/PlayerPed.h"

#include <algorithm>

namespace
{
uint32_t Hidden;

static_assert((int)mcsamp::game::HudPart::AreaName == MC_HUD_AREA_NAME && (int)mcsamp::game::HudPart::Radar == MC_HUD_RADAR &&
                  (int)mcsamp::game::HudPart::Clock == MC_HUD_CLOCK,
              "HudPart and McHudPart have the same order");
}  // namespace

extern "C" int mc_samp_hud_hidden(int part)
{
    return Hidden >> part & 1;
}

namespace mcsamp
{
namespace game
{
void hud_hide_parts(uint32_t parts)
{
    Hidden = parts;
}

bool hud_numbers(HudNumbers &n)
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p)
        return false;
    CWeapon *w = p->GetWeapon();
    n.health = p->m_nHealth;
    n.max_health = p->m_nMaxHealth;
    n.armour = p->m_nArmour;
    n.breath = std::min(p->GetPlayerData()->m_fBreath / CStats::GetFatAndMuscleModifier(STAT_MODIFIER_BREATH_UNDERWATER), 1.0f);
    n.wanted = wanted_level();
    n.weapon = (int32_t)w->m_eWeaponType;
    n.clip = (int32_t)w->GetWeaponAmmoInClip();
    n.ammo = (int32_t)w->m_nAmmoTotal;
    n.money = CWorld::Players[0].Score;
    n.speed = FindPlayerSpeed(-1).Magnitude();
    return true;
}
}  // namespace game
}  // namespace mcsamp
