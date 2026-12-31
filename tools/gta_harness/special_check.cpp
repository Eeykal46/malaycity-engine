// C++, tools/gta_harness/special_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Aksi khas S5b atas ped GTA SEBENAR: aksi yang server beri mesti kekal sampai ia dihentikan (tangan ke atas, telefon, kencing),
// pada pemain sendiri (CPlayerPed + semua akalnya) dan pada pemain lain.
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/people.h"
#include "tools/gta_harness/weapons.h"

#include "source/samp/core/game.h"
#include "source/samp/core/network.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Peds/CivilianPed.h"
#include "Code/Peds/copped.h"

#include <chrono>

namespace game = mcsamp::game;
using mcsamp::game::LocalPed;
namespace special = mcsamp::game::special;

namespace std
{
namespace chrono
{
inline namespace _V2
{
steady_clock::time_point steady_clock::now() noexcept
{
    return time_point(duration((int64_t)CTimer::m_snTimeInMilliseconds * 1000000));
}
}  // namespace _V2
}  // namespace chrono
}  // namespace std

static mcsamp::ServerSettings Server;
namespace mcsamp
{
const ServerSettings &settings()
{
    return Server;
}
const Player &player(int)
{
    static Player p;
    return p;
}
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return 1;
}

static int FrameMs = 17;
static void frame()
{
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += FrameMs;
    CTimer::m_FrameCounter++;
    CTimer::ms_fTimeStep = 50.0f * FrameMs / 1000.0f;
    game::special_process();
    CWorld::Process();
}

int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    LogShown = getenv("MC_LOG") != NULL;
    if (getenv("MC_FRAME_MS"))
        FrameMs = atoi(getenv("MC_FRAME_MS"));
    start_game();
    start_weapons();
    make_floor(100.0f, 100.0f, 20.0f);
    CPlayerPed::SetupPlayerPed(0);
    Own = CWorld::Players[0].pPed;
    Own->m_nHealth = 100.0f;
    Own->SetPosition(CVector(100.0f, 100.0f, 21.0f));
    for (int i = 0; i < 120; ++i)
        frame();
    if (getenv("MC_JET"))
    {
        check(game::special_start(LocalPed, special::Jetpack), "jetpack");
        for (int i = 0; i < 8000 / FrameMs; ++i)
            frame();
        printf("     z %.1f\n", Own->GetPosition().z);
        game::clear_animation(LocalPed);
        game::special_stop(LocalPed, special::Jetpack);
        for (int i = 0; i < 4000 / FrameMs; ++i)
            frame();
        printf("     z %.1f\n", Own->GetPosition().z);
    }
    printf("---- hands up, our own player\n");
    check(game::special_start(LocalPed, special::HandsUp), "started");
    int kept = 0;
    for (; kept < 600; ++kept)
    {
        frame();
        if (kept < 12 && getenv("MC_TRACE"))
        {
            CTaskManager *m = Own->GetPedIntelligence()->GetTaskManager();
            printf("     frame %d:", kept);
            for (int i = 0; i < CTaskManager::TASK_PRIORITY_MAX; ++i)
                printf(" %d", m->m_tasks[i] ? m->m_tasks[i]->GetTaskType() : -1);
            for (ListLink *l = (*RPANIMBLENDCLUMPDATA(Own->GetRwObject()))->GetList()->pNext; l; l = l->pNext)
            {
                CAnimBlendAssociation *a = ANIMBLENDASSOC_FROM_LINK(l);
                printf("  anim %d amount %.2f delta %.1f", a->GetAnimId(), a->GetBlendAmount(), a->GetBlendDelta());
            }
            printf("\n");
        }
        if (kept > 1 && !game::special_has(LocalPed, special::HandsUp))
            break;
    }
    check(kept == 600, "still up after %.1f s", kept * FrameMs / 1000.0f);
    printf("%d failed\n", Failed);
    return Failed != 0;
}
