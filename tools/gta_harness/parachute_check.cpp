// C++, tools/gta_harness/parachute_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Payung terjun dari jatuh sampai mendarat: skrip PLAYER_PARACHUTE versi telefon yang SEBENAR (MC_SCRIPTS=<scriptv1.img>, data
// game: tak pernah masuk repo, jadi CI langkau ujian ni) dijalankan CRunningScript GTA atas ped, fizik dan butang GTA sebenar,
// dengan kod SA-MP kita dalam turutan frame yang sebenar. Model dan animasi buatan (people.h).
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/people.h"
#include "tools/gta_harness/touch.h"
#include "tools/gta_harness/weapons.h"
#include "tools/gta_harness/parachute.h"

#include "source/samp/core/game.h"
#include "source/samp/core/network.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Collision/ColPoint.h"
#include "Code/Control/script.h"
#include "Code/ModelInfo/ClumpModelInfo.h"
#include "Code/Objects/CutsceneObject.h"
#include "Code/Objects/Object.h"
#include "Code/Peds/copped.h"
#include "Code/Pipes/CustomBuildingRenderer.h"
#include "Code/Vehicles/WaterLevel.h"

#include <chrono>
#include <vector>

namespace game = mcsamp::game;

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
bool CWaterLevel::GetWaterLevelNoWaves(float, float, float, float *, float *, float *)
{
    return false;
}
// ---- benda yang tiada di sini: bunyi, kesan, tekstur
void CAudioEngine::ReportCollision(CEntity *, CEntity *, UInt8, UInt8, CVector &, CVector *, float, float, Bool8, Bool8)
{
}
void CAudioEngine::ReportWeaponEvent(int32, eWeaponType, CPhysical *)
{
}
void CAudioEngine::ReportMissionAudioEvent(UInt16, CVector &)
{
}
void CAudioEngine::ReportMissionAudioEvent(UInt16, CPhysical *, float, float)
{
}
void CAnimManager::AddAnimBlockRef(int32)
{
}
void CAnimManager::RemoveAnimBlockRef(int32)
{
}
void CBaseModelInfo::AddTexDictionaryRef()
{
}
RwBool CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic *)
{
    return FALSE;
}
RwObject *CClumpModelInfo::CreateInstance()  // payung: klump kosong satu tulang
{
    return (RwObject *)new_clump();
}

static const float FloorTop = 20.0f, Roof = 320.0f;
static uint16_t Keys;
static void frame()
{
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += FrameMs;
    CTimer::m_FrameCounter++;
    mcsamp::OnFoot d;
    Keys = game::local_onfoot(d) ? d.keys : 0;
    T::Clear();
    run_parachute_script(FrameMs);
    CWorld::Process();
    game::buttons_after_process();
    T::Update();
    draw_parachutes();
    fingers_after_frame();
}

int main()
{
    LogShown = getenv("MC_LOG") != NULL;
    if (!load_parachute_script())
    {
        printf("skipped: MC_SCRIPTS is not a script archive (scriptv1.img of the phone game)\n");
        return 0;
    }
    start_game();
    start_weapons();
    make_buttons();
    CModelInfo::AddAtomicModel(3005)->SetColModel(box_model(CVector(-400.0f, -400.0f, -1.0f), CVector(400.0f, 400.0f, 1.0f)), false);
    CBuilding *ground = new CBuilding();
    ground->SetModelIndexNoCreate(3005);
    ground->SetPosition(CVector(100.0f, 100.0f, FloorTop - 1.0f));
    CWorld::Add(ground);
    make_parachute_models();

    CPlayerPed::SetupPlayerPed(0);
    Own = CWorld::Players[0].pPed;
    Own->m_nHealth = 100.0f;
    Own->GiveWeapon(WEAPONTYPE_PARACHUTE, 1, true);
    make_floor(100.0f, 100.0f, Roof);
    Own->SetPosition(CVector(100.0f, 100.0f, Roof + 1.0f));
    start_parachute_script(Own);

    for (int i = 0; i < 250; ++i)  // GTA mula mengesan "di udara" paling lewat 3 s selepas ped dicipta
        frame();
    Own->SetPosition(CVector(100.0f, 111.0f, Roof + 1.0f));  // melangkah keluar dari tepi bumbung
    // jatuh bebas, tekan butang payung pada ketinggian 160 m, meluncur, mendarat
    std::vector<int> states;
    float fall = 0.0f, glide = 0.0f, ahead = 0.0f, opened_at = 0.0f;
    int button = 0, ms = 0;
    for (; ms < 60000; ms += FrameMs)
    {
        const int state = global(2899);
        const float height = Own->GetPosition().z - FloorTop - 1.0f, down = -Own->m_vecMoveSpeed.z * 50.0f;
        if (states.empty() || states.back() != state)
        {
            states.push_back(state);
            printf("     %5.1f s: script state %d, %.0f m up, falling %.1f m/s, health %.0f\n", ms / 1000.0f, state, height, down,
                   Own->m_nHealth);
            if (state == 3)
                opened_at = height;
        }
        if (state == 1)
        {
            fall = down > fall ? down : fall;
            button = alpha(T::WIDGET_PARACHUTE) > button ? alpha(T::WIDGET_PARACHUTE) : button;
        }
        if (state == 3 && Script.Locals[0] == 6 && height > 10.0f)  // payung kembang penuh
        {
            glide = down;
            ahead = Own->m_vecMoveSpeed.Magnitude2D() * 50.0f;
        }
        if (state == 0 && states.size() > 2)
            break;
        Fingers[0].at = place(AttackSpot.x, AttackSpot.y);
        Fingers[0].down = state == 1 && height < 160.0f && height > 154.0f;
        frame();
    }
    check(button == 255 && fall > 25.0f, "free fall: %.0f m/s, the parachute button is on screen (%d)", fall, button);
    check(states.size() > 2 && states[2] == 3 && opened_at > 140.0f, "one tap opens the parachute (%.0f m up)", opened_at);
    check(glide > 4.0f && glide < 7.0f && ahead > 4.0f, "it glides: %.1f m/s down, %.1f m/s ahead", glide, ahead);
    check(Own->m_nHealth == 100.0f && Own->GetIsStanding(), "he lands on his feet, unhurt (health %.0f)", Own->m_nHealth);
    check(states.back() == 0 && !Own->DoWeHaveWeaponAvailable(WEAPONTYPE_PARACHUTE),
          "%.1f s after he stepped off: the script is done and the parachute is used up", ms / 1000.0f);
    printf("%d failed\n", Failed);
    return Failed != 0;
}
