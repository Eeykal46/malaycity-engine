// C++, source/samp/game_mobile/remote_swim_gta.cpp, semua platform (source GTA 2.10: iOS, Android, PC)
// Pemain lain di dalam air (1 Jan 2027, "check sync berenang dan selam pastikan semua platform nampak sama"). Task renang GTA
// (CTaskSimpleSwim) ada dua kawalan: pemain (kayu, butang renang, butang selam, kamera) dan orang jalanan, yang hanya tahu gaya dada
// di permukaan. Ped pemain lain memakai kawalan orang jalanan, jadi di sini keadaannya ditulis semula setiap frame ikut apa yang main
// di skrin dia (body_animation_gta.cpp): terapung, gaya dada, gaya bebas, terjun, mengayuh, meluncur, melompat keluar. Percikan
// terjun, riak dan gelembung keluar sendiri dari task yang sama.
// Condong badan = CTaskSimpleSwim::ProcessControlInput: sudut selam dari paket (client kita), atau dari arah lajunya (PC); senget dan
// pinggang dari laju dia berpusing, sama untuk kayu bedik dan tetikus. SA-MP PC menyebut animasi yang terakhir dimulakan: bila dia
// berhenti berenang atau naik ke permukaan tiada animasi baru, jadi kayu dan kedalamannya disemak juga.
#include "../core/game.h"
#include "mc_doors.h"
#include "remote_gta.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Core/General.h"
#include "Code/Core/Stats.h"
#include "Code/Core/Timer.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Task/TaskPlayer.h"
#include "Code/Vehicles/WaterLevel.h"

#include <algorithm>
#include <cmath>

namespace
{
using mcsamp::OnFoot;

constexpr int Slots = 1004;  // MAX_PLAYERS 0.3.7
constexpr uint16_t KeySprint = 8;
constexpr float UnderWater = 0.95f, BackToSurface = 0.7f;   // m: permukaan air ke tengah badan (terapung = 0.2 - 0.55)
constexpr uint8_t OldMobileByte = 4;                        // client mobile lama: selalu "swim_tread", apa pun gayanya
constexpr float Steepest = 80.0f * 3.14159265f / 180.0f;    // SWIM_MAX_DIVE_ANGLE_DEG
constexpr float FloatUp = 0.0075f;                          // SWIM_UWATER_FLOAT_UP
constexpr float Follows = 0.3f;                             // bahagian beza yang dikejar setiap 20 ms
// kadar setiap 20 ms, TaskPlayer.cpp
constexpr float PitchRate = 0.02f, TurnRate = 0.03f, RollRate = 0.04f, TorsoRoll = 0.08f, TorsoPitch = 0.08f, SurfacePitch = 0.04f;
constexpr float RollReturn = 0.95f, TorsoReturn = 0.92f, GoVertical = 0.001f;
constexpr float CrawlFastest = 1.3f, StrokeFastest = 2.0f;  // PLAYER_SPRINT_SET: ketukan paling laju
constexpr float SprintThreshold = 5.0f;                     // PLAYER_SPRINT_THRESHOLD

struct Swimmer
{
    uint32 frame = 0;
    int style = SWIM_IDLE;
    bool under = false, jump = false, strokes = false;
    float facing = 0.0f;  // arah mukanya, dilicinkan: bezanya = kayu ke sisi
    float angle = 0.0f, roll = 0.0f, torso_roll = 0.0f, torso_pitch = 0.0f;
    float speed = 0.0f;   // purata lajunya, untuk kelajuan kayuhan
    float pace = 1.0f;
    float breath = -1.0f;
};
Swimmer Swimmers[Slots];

float within(float v, float most)
{
    return std::min(std::max(v, -most), most);
}

// m_moveBlendRatio di permukaan air: yang terapung mula bergerak hanya bila kayu ditolak ke hadapan
float stroke(const OnFoot &d, bool idle)
{
    const float x = (float)(int16_t)d.lr / 128.0f, y = (float)(int16_t)d.ud / 128.0f;
    return idle ? -y : std::hypot(x, y) - std::max(y, 0.0f);
}

// gaya renangnya sekarang
int style_of(Swimmer &s, const OnFoot &d, const mcsamp::game::HisAnimation &his, int by_ai)
{
    // PC: kayu dilepaskan di permukaan = dia terapung; kayu ditolak tanpa nama baru selepas menyelam = dia masih di bawah air
    const bool forward = his.ours || stroke(d, s.style == SWIM_IDLE) > 0.5f, sure = his.ours || (int16_t)d.lr || (int16_t)d.ud;
    float surface = 0.0f;
    const float depth = CWaterLevel::GetWaterLevel(d.x, d.y, d.z, &surface, true, NULL) ? surface - d.z : 0.0f;
    switch (his.partial)
    {
    case ANIM_SWIM_BREAST:
        return forward ? SWIM_BREAST : SWIM_IDLE;
    case ANIM_SWIM_CRAWL:
        return forward || (sure && (d.keys & KeySprint)) ? SWIM_CRAWL : SWIM_IDLE;
    case ANIM_SWIM_DIVE:
        return SWIM_DIVE;
    case ANIM_SWIM_UWATER:
    case ANIM_SWIM_UWATER_IDLE:
        s.strokes = his.partial == ANIM_SWIM_UWATER;
        return sure || depth > BackToSurface ? SWIM_UNDERWATER : SWIM_IDLE;
    case ANIM_SWIM_JUMP:
    case ANIM_STD_CLIMB_GRAB:  // sudah melompat, tangannya mencari tepi
        return SWIM_JUMP;
    default:
        if (his.swims && his.extra != OldMobileByte)
            return SWIM_IDLE;
    }
    // bot dan client lain: kedalaman, laju dan kekunci sahaja
    if (depth > (s.under ? BackToSurface : UnderWater))
    {
        s.strokes = (d.keys & KeySprint) != 0;
        return SWIM_UNDERWATER;
    }
    return by_ai == SWIM_JUMP ? SWIM_IDLE : by_ai;
}

// kelajuan animasi ikut ketukan butang renang, dari purata lajunya
void measure_pace(Swimmer &s, CPed *ped, int style)
{
    const AnimationId id = style == SWIM_UNDERWATER ? ANIM_SWIM_UWATER : ANIM_SWIM_CRAWL;
    const float most = style == SWIM_UNDERWATER ? StrokeFastest : CrawlFastest;
    CAnimBlendAssociation *a = (style == SWIM_UNDERWATER && s.strokes) || style == SWIM_CRAWL
                                         ? RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), id)
                                         : NULL;
    const float own = a && a->GetBlendAmount() > 0.95f ? mcsamp::game::ground_speed(a) : 0.0f;
    if (own <= 0.5f)
    {
        s.speed = 0.0f;
        s.pace = 1.0f;
        return;
    }
    s.pace = s.speed > 0.0f ? std::min(std::max(s.speed / own, 1.0f), most) : 1.0f;
    if (s.pace < 1.05f)
        s.pace = 1.0f;
}

void tilt(Swimmer &s, const OnFoot &d, const mcsamp::game::HisAnimation &his, CPed *ped, CTaskSimpleSwim *swim, int style)
{
    const float step = CTimer::GetTimeStep(), follow = std::min(Follows * step, 1.0f);
    const float turned = CGeneral::LimitRadianAngle(ped->m_fDesiredHeading - s.facing) * follow;
    s.facing = CGeneral::LimitRadianAngle(s.facing + turned);
    const float side = within(-turned / (TurnRate * step), 1.0f);
    if (style == SWIM_UNDERWATER)
    {
        // GTA menunggu animasi masuk air habis, lalu menetapkan sudut -35 (dia menyelam) atau 80 darjah (dia terjatuh ke dalam air)
        if (swim->m_fDiveSurfaceSpeed < 0.0f || swim->m_nSwimAnim == ANIM_SWIM_DIVE)
            s.angle = his.ours ? his.angle : swim->m_fDiveAngle;
        const float flat = std::hypot(d.vx, d.vy), up = d.vz - FloatUp;
        float want = s.angle + GoVertical * step;
        if (his.ours)
            want = his.angle;
        else if (std::hypot(flat, up) > 0.02f)
            want = within(std::atan2(up, flat), Steepest);
        const float pitched = (want - s.angle) * follow;
        s.angle += pitched;
        s.roll += RollRate * side * step;
        s.torso_roll += TorsoRoll * side * step;
        s.torso_pitch -= within(within(pitched / (PitchRate * step), 1.0f) - side * TorsoPitch * within(s.roll * 2.0f, 1.0f), 1.0f) * TorsoPitch * step;
    }
    else
    {
        s.torso_roll += TorsoRoll * side * step;
        if (style == SWIM_BREAST)
            s.torso_pitch += std::fabs(side) * SurfacePitch * step;
        s.angle *= std::pow(RollReturn, step);
        if (style == SWIM_CRAWL)
        {
            s.roll += RollRate * side * step;
            float front = 0.0f, back = 0.0f;
            const CVector at = ped->GetPosition(), way = ped->GetMatrix().GetForward();
            if (CWaterLevel::GetWaterLevel(at.x + way.x, at.y + way.y, at.z + way.z, &front, true, NULL) &&
                CWaterLevel::GetWaterLevel(at.x - way.x, at.y - way.y, at.z - way.z, &back, true, NULL))
                s.angle = std::atan2(front - back, 2.0f);  // badannya ikut ombak
        }
    }
    s.roll *= std::pow(RollReturn, step);
    const float back = std::pow(style == SWIM_DIVE || style == SWIM_JUMP ? RollReturn : TorsoReturn, step);
    s.torso_roll *= back;
    s.torso_pitch *= back;
    if (style != SWIM_UNDERWATER || swim->m_fDiveSurfaceSpeed >= 0.0f)
        swim->m_fDiveAngle = s.angle;
    swim->m_fRollAngle = s.roll;
    swim->m_fRollTorso = s.torso_roll;
    swim->m_fPitchTorso = s.torso_pitch;
}
}  // namespace

namespace mcsamp
{
namespace game
{
void remote_swim_reset(uint16_t id)
{
    if (id < Slots)
        Swimmers[id] = Swimmer();
}

// KEY_JUMP baru ditekan di permukaan air: CTaskSimpleSwim lompat dan cari tepi (dermaga, bot) untuk dipanjat
void remote_swim_jump(uint16_t id)
{
    if (id < Slots)
        Swimmers[id].jump = true;
}

// kayuhan (GetButtonSprintResults) dan nafas (gelembung) untuk data pemain yang dipinjam
void remote_swim_data(uint16_t id, CPlayerPedData &data)
{
    const Swimmer &s = Swimmers[id];
    data.m_fSprintControlCounter = !s.strokes ? 0.0f : s.pace > 1.0f ? SprintThreshold * s.pace : 1.0f;
    data.m_fBreath = std::max(s.breath, 0.0f);
}
}  // namespace game
}  // namespace mcsamp

// Selepas CTaskSimpleSwim::ProcessControlAI (yang set semula gaya renang setiap frame). 1 = dia di dalam air: task menganggapnya
// pemain (MC_SAMP_AS_PLAYER) sebab kayuhan hanya ada untuk pemain
extern "C" int mc_samp_swim(void *ped, void *task)
{
    if (!task || !mc_samp_remote_ped(ped))
        return 0;
    CPed *p = (CPed *)ped;
    const int32_t id = mcsamp::game::remote_id_of(p);
    const OnFoot *d = mcsamp::game::remote_sync((uint16_t)id);
    if (!d || !p->GetRwObject())
        return 0;
    CTaskSimpleSwim *swim = (CTaskSimpleSwim *)task;
    Swimmer &s = Swimmers[id];
    const mcsamp::game::HisAnimation his = mcsamp::game::his_animation(*d);
    if (CTimer::m_FrameCounter - s.frame > 2)
    {
        // baru masuk air, atau baru masuk strim kita
        const bool jump = s.jump;
        s = Swimmer();
        s.jump = jump;
        s.facing = p->m_fDesiredHeading;
    }
    s.frame = CTimer::m_FrameCounter;
    const float step = CTimer::GetTimeStep(), most = CStats::GetFatAndMuscleModifier(STAT_MODIFIER_BREATH_UNDERWATER);
    int style = style_of(s, *d, his, swim->m_nSwimState);
    if (s.jump && style != SWIM_UNDERWATER && style != SWIM_DIVE)
        style = SWIM_JUMP;
    s.jump = false;
    s.style = style;
    s.under = style == SWIM_UNDERWATER;
    const float speed = std::hypot(std::hypot(d->vx, d->vy), s.under ? d->vz - FloatUp : 0.0f) * 50.0f;
    s.speed = s.speed > 0.0f ? s.speed + (speed - s.speed) * std::min(0.03f * step, 1.0f) : speed;
    measure_pace(s, p, style);
    if (s.breath < 0.0f)
        s.breath = most;
    s.breath = s.under ? std::max(s.breath - step * (s.strokes ? 2.0f : 1.0f), 0.0f) : std::min(s.breath + 2.0f * step, most);
    swim->m_nSwimState = (int16)style;
    if (style == SWIM_CRAWL)
        swim->SetSwimSpeed(1.0f + s.pace);
    else if (style == SWIM_BREAST)
    {
        const float push = stroke(*d, false);
        swim->SetSwimSpeed(push > 0.0f ? std::min(std::max(push, 0.5f), 1.0f) : 1.0f);
    }
    tilt(s, *d, his, p, swim, style);
    return s.under ? 1 : 0;
}
