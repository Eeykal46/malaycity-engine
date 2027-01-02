// C++, tools/gta_harness/two_phones_looks.h (disertakan oleh two_phones.cpp). Linux x86_64.
// Apa yang NAMPAK, bukan tempat sahaja: animasi yang dimainkan badan (jalan, lari, pecut, renang, duduk ...), arah kepala, gaya dan
// condong renang, roda (bergolek, berpusing di tempat, terkunci), hendal dan condong. Dirakam setiap frame di telefon sendiri dan di
// telefon orang lain, kemudian dibanding dengan kelonggaran masa.
#pragma once

#include "Code/Ragdoll/IKChain.h"
#include "Code/Renderer/HierarchyIds.h"
#include "Code/Renderer/glass.h"
#include "Code/Task/TaskJumpFall.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Bike.h"
#include "Code/Vehicles/Bmx.h"

#include <map>

struct Play  // satu animasi yang sedang main
{
    int16_t id;
    int8_t group;
    uint8_t blend;  // 255 = penuh
    uint32_t key;   // nama animasinya: kumpulan gaya yang lain boleh memakai animasi yang sama
};
struct BodyLooks
{
    Play plays[14];
    uint8_t count;
    float pace;  // laju animasi kaki yang paling kuat
    bool head;   // kepala sedang mengikut pandangan
    CVector head_way;
    int8_t swim;  // eSwimStates, -1 = tak berenang
    float dive, roll, waist_roll, waist_pitch;
    bool jet;  // jetpack: api, muncung dan ayunan kaki
    int8_t thrust, hover;
    float strafe, nozzle, leg_fwd, leg_side;
};
struct CarLooks
{
    uint8_t wheels;  // bilangan roda
    uint8_t state[4];  // tWheelState
    float spin[4];     // pusingan roda setiap frame GTA
    float steer, lean, rider_left, rider_fwd;
    float gas, brake;
    bool hand;
    uint8_t part[MAX_CAR_NODES];  // VEHICLE_ATOMIC_*: 0 tiada, 1 elok, 2 rosak
    int flown;                    // bahagian yang terbang dari kereta ni
    float door[6];                // 0 tertutup, 1 terbuka penuh (bonet, but, depan kiri, depan kanan, belakang kiri, belakang kanan)
    int wake;                     // bot: titik buih di belakangnya
    float gun_turn, gun_up;       // meriam Rhino, pancutan lori bomba dan SWAT: darjah
    bool water;                   // air sedang memancut
    int nozzle;                   // Hydra: muncung jet; kereta berhidraulik: 1 rendah, 2 terangkat; kapal terbang berasap: 1 ada asap
    int arm;                      // garpu forklift, bilah jentolak, bak dumper ...: 0 - 20
    bool nitro;
};

// ---- arah kepala: GTA sebenar memutar leher, di sini hanya sasarannya dicatat
static CVector HeadWay[2];
static double HeadUntil[2];
static CPed *body_of(int id);
void IKChainManager_c::LookAt(char *, CPed *ped, CEntity *, int32 time, int32, RwV3d *at, bool8, float, int32, int32, bool8)
{
    for (int i = 0; i < 2; ++i)
        if (at && ped == body_of(i))
        {
            HeadWay[i] = CVector(at->x, at->y, at->z) - ped->GetPosition();
            HeadWay[i].Normalise();
            HeadUntil[i] = line::Now + time;
        }
}

// ---- bahagian kereta: model ujian tiada atomik, jadi apa yang GTA sorok, tukar jadi rosak atau terbangkan dicatat di sini
static std::map<const RwFrame *, uint8_t> Parts;
static std::map<const CVehicle *, int> Flown;
void CVehicle::SetComponentVisibility(RwFrame *frame, uint32 flag)
{
    if (flag == VEHICLE_ATOMIC_DAMAGED)
        m_nVehicleFlags.bIsDamaged = true;
    Parts[frame] = (uint8_t)flag;
}
CPhysical *CAutomobile::SpawnFlyingComponent(int32, uint32)
{
    ++Flown[this];
    return NULL;
}
void CAutomobile::Fix()  // badan asal tanpa klump
{
    Damage.ResetDamageStatus();
    m_nVehicleFlags.bIsDamaged = false;
    for (RwFrame *f : m_aCarNodes)
        Parts.erase(f);
    for (int i = 0; i < 4; ++i)
        Damage.SetWheelStatus(i, DT_WHEEL_INTACT);
    for (int i = 0; i < 3; ++i)
        BouncingPanels[i].m_nComponentIndex = -1;
}
void CGlass::CarWindscreenShatters(CVehicle *v, bool)
{
    ++Flown[v];
}
static const char *part_name(int node)
{
    switch (node)
    {
    case CAR_BUMPFRONT: return "front bumper";
    case CAR_BUMPREAR: return "rear bumper";
    case CAR_WING_LF: return "left wing";
    case CAR_WING_RF: return "right wing";
    case CAR_BONNET: return "bonnet";
    case CAR_BOOT: return "boot";
    case CAR_WINDSCREEN: return "windscreen";
    case CAR_DOOR_LF: return "front left door";
    case CAR_DOOR_RF: return "front right door";
    case CAR_DOOR_LR: return "rear left door";
    case CAR_DOOR_RR: return "rear right door";
    default: return "part";
    }
}
static const char *part_state(int state)
{
    return state == VEHICLE_ATOMIC_NONE ? "gone" : state == VEHICLE_ATOMIC_DAMAGED ? "dented" : "fine";
}

template <typename Tag, typename Tag::type Member>
struct Reach  // medan peribadi GTA (cara source/samp/game_mobile/private_member.h)
{
    friend typename Tag::type reach(Tag) { return Member; }
};
#define REACH(tag, kind, field)                    \
    struct tag                                     \
    {                                              \
        typedef kind CTaskSimpleJetPack::*type;    \
        friend type reach(tag);                    \
    };                                             \
    template struct Reach<tag, &CTaskSimpleJetPack::field>;
REACH(JetThrust, int8, m_nThrustFwd)
REACH(JetHover, int8, m_nThrustStop)
REACH(JetStrafe, float, m_fThrustStrafe)
REACH(JetAngle, float, m_fThrustAngle)
REACH(JetLegFwd, float, m_fLegSwingFwd)
REACH(JetLegSide, float, m_fLegSwingSide)

static bool whole_body(int id)
{
    return (id >= ANIM_STD_KO_FRONT && id <= ANIM_STD_HIGHIMPACT_RIGHT && id != ANIM_STD_CHOKING_GAS) || (id >= ANIM_STD_HIT_FRONT && id <= ANIM_STD_HIT_BEHIND) ||
           (id >= ANIM_STD_CRAWLOUT_LHS && id <= ANIM_STD_CLIMB_VAULTFINISH) || id == ANIM_STD_BIKE_FALLOFF || id == ANIM_STD_BIKE_FALLBACK ||
           id == ANIM_STD_IDLE_TIRED;
}

static void film_body(int who, CPed *p, BodyLooks &l)
{
    memset((void *)&l, 0, sizeof(l));
    l.swim = -1;
    if (!p->GetRwObject())
        return;
    float best = 0.0f;
    int fallen = 0;
    bool moves_all[14] = {};
    for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation((RpClump *)p->GetRwObject()); a; a = RpAnimBlendGetNextAssociation(a))
    {
        const float blend = a->GetBlendAmount();
        if (blend < 0.04f || l.count >= sizeof(l.plays) / sizeof(*l.plays) || a->IsFlagSet(ABA_FLAG_FACIAL) ||
            (a->GetAnimId() >= ANIM_STD_FACIAL_SURPRISEPANIC && a->GetAnimId() <= ANIM_STD_FACIAL_CHEWING))  // muka sahaja
            continue;
        // separa yang menggerakkan punca badan (tumbukan, angkat tangan): seluruh badan, kaki di bawahnya tak nampak
        moves_all[l.count] = a->IsFlagSet(ABA_FLAG_ISPARTIAL) && a->IsFlagSet(ABA_FLAG_CANEXTRACTVELOCITY);
        l.plays[l.count++] = {(int16_t)a->GetAnimId(), (int8_t)a->GetAnimGrp(), (uint8_t)(std::min(blend, 1.0f) * 255.0f), a->GetAnimHashKey()};
        // habis melompat keluar dari kereta dan masih terbaring: sama dengan orang yang terbaring meniarap
        if (a->GetAnimGrp() >= ANIM_VEH_STD && (a->GetAnimId() == ANIM_VEH_JUMPOUT_LHS || a->GetAnimId() == ANIM_VEH_JUMPOUT_RHS) && a->GetCurrentTime() >= 0.95f * a->GetTotalTime())
        {
            Play &p = l.plays[l.count - 1];
            p.id = ANIM_STD_FALL_ONFRONT, p.group = ANIM_STD_PED, p.key = CAnimManager::GetAnimAssociation(ANIM_STD_PED, ANIM_STD_FALL_ONFRONT)->GetAnimHashKey();
        }
        if (whole_body(l.plays[l.count - 1].id) && l.plays[l.count - 1].group == ANIM_STD_PED)
            fallen = std::max(fallen, (int)l.plays[l.count - 1].blend);
        if (blend > best && a->GetAnimId() <= ANIM_STD_RUNFAST)
            best = blend, l.pace = a->IsFlagSet(ABA_FLAG_ISPLAYING) ? a->GetSpeed() : 0.0f;
    }
    // jatuh, mendarat, bangun: animasi separa yang menggerakkan seluruh badan, yang di bawahnya tak nampak
    for (int i = 0; i < l.count; ++i)
        if (!(l.plays[i].group == ANIM_STD_PED && whole_body(l.plays[i].id)))
            l.plays[i].blend = (uint8_t)(l.plays[i].blend * (255 - fallen) / 255);
    // animasi naik / turun kenderaan, dan animasi bernama (tari, payung terjun), menggerakkan seluruh badan: kaki di bawahnya tak nampak
    int whole = 0;
    const auto covers = [&](int i) { return l.plays[i].group >= ANIM_VEH_STD || l.plays[i].group < 0 || moves_all[i]; };
    for (int i = 0; i < l.count; ++i)
        if (covers(i))
            whole = std::max(whole, (int)l.plays[i].blend);
    for (int i = 0; i < l.count; ++i)
        if (!covers(i))
            l.plays[i].blend = (uint8_t)(l.plays[i].blend * (255 - whole) / 255);
    l.head = line::Now < HeadUntil[who];
    l.head_way = HeadWay[who];
    if (const CTaskSimpleJetPack *jet = (CTaskSimpleJetPack *)p->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_JETPACK))
    {
        l.jet = true;
        l.thrust = jet->*reach(JetThrust());
        l.hover = jet->*reach(JetHover());
        l.strafe = jet->*reach(JetStrafe());
        l.nozzle = jet->*reach(JetAngle());
        l.leg_fwd = jet->*reach(JetLegFwd());
        l.leg_side = jet->*reach(JetLegSide());
    }
    if (const CTaskSimpleSwim *swim = p->GetPedIntelligence()->GetTaskSwim())
    {
        l.swim = (int8_t)swim->m_nSwimState;
        l.dive = swim->m_fDiveAngle;
        l.roll = swim->m_fRollAngle;
        l.waist_roll = swim->m_fRollTorso;
        l.waist_pitch = swim->m_fPitchTorso;
    }
}

static void film_car(CVehicle *v, CarLooks &l)
{
    memset((void *)&l, 0, sizeof(l));
    l.gas = v->GetGasPedal();
    l.brake = v->GetBrakePedal();
    l.hand = v->GetIsHandbrakeOn();
    l.steer = v->GetSteerAngle();
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_BOAT)
    {
        l.wake = ((CBoat *)v)->m_nNumWakeCoords;
        if (getenv("LOOKS_WAKE") && (int)(line::Now / 1000.0) != (int)((line::Now - 16.0) / 1000.0))
            printf("WAKE %6.0f %s: %d points at (%.1f, %.1f), speed %.1f, newest %.0f left\n", line::Now, line::Me ? "Bob" : "Ali", l.wake, v->GetPosition().x, v->GetPosition().y, v->m_vecMoveSpeed.Magnitude() * 50.0f, ((CBoat *)v)->m_fWakePtCounters[0]);
    }
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        CBike *b = (CBike *)v;
        l.wheels = 2;
        for (int i = 0; i < 2; ++i)
            l.state[i] = (uint8_t)b->m_aWheelState[i], l.spin[i] = b->m_aWheelAngularVelocity[i];
        l.steer = b->RideAnimData.m_fBarSteerAngle;
        l.lean = b->RideAnimData.m_fLeanAngle + (v->GetVehicleType() == VEHICLE_TYPE_BMX ? ((CBmx *)v)->m_fSprintLeanAngle : 0.0f);
        l.rider_left = b->RideAnimData.m_fAnimLeanLeft;
        l.rider_fwd = b->RideAnimData.m_fAnimLeanFwd;
    }
    else if (v->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
    {
        CAutomobile *a = (CAutomobile *)v;
        l.wheels = 4;
        const bool flies = v->GetVehicleType() == VEHICLE_TYPE_PLANE || v->GetVehicleType() == VEHICLE_TYPE_HELI;  // keadaan rodanya tak didengar atau dilukis
        for (int i = 0; i < 4; ++i)
            l.state[i] = flies ? 0 : (uint8_t)a->m_aWheelState[i], l.spin[i] = a->m_aWheelAngularVelocity[i];
        for (int i = 0; i < MAX_CAR_NODES; ++i)
            l.part[i] = Parts.count(a->m_aCarNodes[i]) ? Parts[a->m_aCarNodes[i]] : (uint8_t)VEHICLE_ATOMIC_OK;
        l.flown = Flown[v];
        l.gun_turn = a->GunOrientation * 57.29578f;
        l.gun_up = a->GunElevation * 57.29578f;
        for (const CWaterCannon &w : CWaterCannons::aCannons)
            l.water = l.water || (w.ID == (UInt32)(uintptr_t)v && w.aPointsUsed[(w.PointClosestToOrigin + NUM_WATERCANNON_POINTS - 1) % NUM_WATERCANNON_POINTS]);
        l.nozzle = v->GetModelIndex() == MODEL_HYDRA ? a->m_nSuspensionHydraulics / 500 : !(a->hFlagsLocal & HF_HYDRAULICS_INSTALLED) ? 0 : a->m_nSuspensionHydraulics >= CAutomobile::GetJackedCounter() ? 2 : 1;
        if (v->GetModelIndex() == MODEL_STUNT)
            l.nozzle = ((CPlane *)v)->m_fxActive ? 1 : 0;
        if (v->GetModelIndex() == MODEL_FORKLIFT || v->GetModelIndex() == MODEL_PACKER)
            l.arm = a->m_nSuspensionHydraulics / 125;
        l.nitro = (a->hFlagsLocal & HF_NOS_INSTALLED) && a->m_fTyreTemp < 0.0f;
        if (getenv("LOOKS_GUNS") && (int)(line::Now / 250.0) != (int)((line::Now - 16.0) / 250.0))  // meriam, pancutan air dan muncung
            printf("GUNS %6.0f %s: gun %.1f turn %.1f up, water %d, jets %d, nitro %d, arm %d, car heading %.1f, camera mode %d %.2f %.2f %.2f\n", line::Now, line::Me ? "Bob" : "Ali", l.gun_turn, l.gun_up, (int)l.water, l.nozzle, (int)l.nitro, (int)a->m_nSuspensionHydraulics, v->GetHeading() * 57.29578f,
                   (int)TheCamera.Cams[TheCamera.ActiveCam].Mode, TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y, TheCamera.Cams[TheCamera.ActiveCam].Front.z);
        for (int i = 0; i < 6; ++i)
            l.door[i] = a->Door[i].GetAngleOpenRatio();
        if (getenv("LOOKS_FIRE") && (int)(line::Now / 500.0) != (int)((line::Now - 16.0) / 500.0))
            printf("FIRE %6.0f %s: health %.0f, countdown %.0f, engine %d, status %d, fire %d, panels %08X, lights %08X, wheels %d%d%d%d\n", line::Now, line::Me ? "Bob" : "Ali", v->m_nHealth, a->m_BlowUpTimer, (int)a->Damage.GetEngineStatus(),
                   (int)v->GetStatus(), (int)(a->m_fxSysEngFire != NULL), (unsigned)a->Damage.m_Panels, (unsigned)a->Damage.m_Lights, (int)a->Damage.m_Wheel[0], (int)a->Damage.m_Wheel[1],
                   (int)a->Damage.m_Wheel[2], (int)a->Damage.m_Wheel[3]);
        if (getenv("LOOKS_DOORS"))  // setiap kali satu pintu bergerak atau keadaannya berubah
        {
            static std::map<std::pair<CVehicle *, int>, std::string> last;
            for (int i = 0; i < 6; ++i)
            {
                char text[100];
                snprintf(text, sizeof(text), "%.1f open, GTA state %d, damage %d, missing %d", std::round(l.door[i] * 10.0f) / 10.0f, (int)a->Door[i].m_nDoorState, (int)a->Damage.GetDoorStatus((eDoors)i),
                         (int)a->IsDoorMissing(i));
                if (last[{v, i}] != text && (!last[{v, i}].empty() || l.door[i] != 0.0f))
                    printf("DOOR %6.0f %s: door %d %s\n", line::Now, line::Me ? "Bob" : "Ali", i, text);
                last[{v, i}] = text;
            }
        }
    }
}

// ---- nama untuk laporan
static std::string play_name(const Play &p)
{
    static const std::map<int, const char *> names = {
        {ANIM_STD_WALK, "walk"}, {ANIM_STD_RUN, "run"}, {ANIM_STD_RUNFAST, "sprint"}, {ANIM_STD_IDLE, "stand"}, {ANIM_STD_STARTWALK, "start"}, {ANIM_STD_RUNSTOP1, "stop1"},
        {ANIM_STD_RUNSTOP2, "stop2"}, {ANIM_STD_IDLE_TIRED, "tired"}, {ANIM_STD_IDLE_BIGGUN, "stand-big-gun"}, {ANIM_STD_IDLE_SWIM, "tread-water"}, {ANIM_STD_WEAPON_FWD, "aim-fwd"},
        {ANIM_STD_WEAPON_BACK, "aim-back"}, {ANIM_STD_WEAPON_LEFT, "aim-left"}, {ANIM_STD_WEAPON_RIGHT, "aim-right"}, {ANIM_STD_WEAPON_2IDLE, "aim-2idle"}, {ANIM_STD_WEAPON_CROUCH, "crouch"},
        {ANIM_STD_WEAPON_CROUCH_FWD, "crouch-fwd"}, {ANIM_STD_WEAPON_CROUCH_BACK, "crouch-back"}, {ANIM_STD_WEAPON_CROUCH_LEFT, "roll-left"}, {ANIM_STD_WEAPON_CROUCH_RIGHT, "roll-right"},
        {ANIM_STD_CAR_SIT, "sit"}, {ANIM_STD_CAR_DRIVE_LEFT, "steer-left"}, {ANIM_STD_CAR_DRIVE_RIGHT, "steer-right"}, {ANIM_STD_JUMP_LAUNCH, "launch"}, {ANIM_STD_JUMP_LAUNCH_R, "launch-run"},
        {ANIM_STD_JUMP_GLIDE, "glide"}, {ANIM_STD_JUMP_LAND, "land"}, {ANIM_STD_FALL, "fall"}, {ANIM_STD_FALL_GLIDE, "fall-glide"}, {ANIM_STD_FALL_LAND, "fall-land"}, {ANIM_STD_TURN_L, "turn-left"},
        {ANIM_STD_TURN_R, "turn-right"}, {ANIM_BIKE_RIDE, "ride"}, {ANIM_BIKE_READY, "foot-down"}, {ANIM_BIKE_LEFT, "lean-left"}, {ANIM_BIKE_RIGHT, "lean-right"}, {ANIM_BIKE_LEANB, "lean-back"},
        {ANIM_BIKE_LEANF, "lean-fwd"}, {ANIM_BIKE_WALKBACK, "walk-back"}, {ANIM_BIKE_PEDAL, "pedal"}, {ANIM_BIKE_SPRINT, "pedal-fast"}, {ANIM_SWIM_BREAST, "breast"}, {ANIM_SWIM_CRAWL, "crawl"},
        {ANIM_GANGDB_WINDOW_LHS, "window-left"}, {ANIM_GANGDB_FWD_LHS, "driveby-fwd-left"}, {ANIM_GANGDB_BAK_LHS, "driveby-back-left"}, {ANIM_GANGDB_WINDOW_RHS, "window-right"},
        {ANIM_GANGDB_FWD_RHS, "driveby-fwd-right"}, {ANIM_GANGDB_BAK_RHS, "driveby-back-right"}, {ANIM_STD_CAR_SIT_P, "sit-passenger"}, {ANIM_STD_PHONE_IN, "phone-in"}, {ANIM_STD_PHONE_OUT, "phone-out"},
        {ANIM_STD_PHONE_TALK, "phone-talk"}, {ANIM_STD_FALL_COLLAPSE, "fall-collapse"}, {ANIM_STD_FALL_ONBACK, "fall-on-back"}, {ANIM_STD_FALL_ONFRONT, "fall-on-front"}, {ANIM_WEAPON_ATTACK, "shoot"},
        {ANIM_WEAPON_ATTACK_CROUCH, "shoot-crouch"}, {ANIM_WEAPON_RELOAD, "reload"}, {ANIM_STD_HIT_FRONT, "hit-front"}, {ANIM_STD_HIT_BACK, "hit-back"}, {ANIM_STD_HITBYGUN_FRONT, "shot-front"},
        {ANIM_STD_HITBYGUN_BACK, "shot-back"}, {ANIM_STD_HITBYGUN_LEFT, "shot-left"}, {ANIM_STD_HITBYGUN_RIGHT, "shot-right"},
        {ANIM_SWIM_DIVE, "dive"}, {ANIM_SWIM_UWATER, "under"}, {ANIM_SWIM_UWATER_IDLE, "under-glide"}, {ANIM_SWIM_JUMP, "swim-jump"}, {ANIM_STD_CLIMB_GRAB, "grab"}};
    const auto n = names.find(p.id);
    char text[48];
    if (n != names.end())
        snprintf(text, sizeof(text), "%s%s", n->second, p.group && p.id < ANIM_STD_NUM ? (":" + std::to_string(p.group)).c_str() : "");
    else
        snprintf(text, sizeof(text), "%d:%d", p.group, p.id);
    return text;
}
static std::string plays_text(const BodyLooks &l)
{
    std::string text;
    for (int i = 0; i < l.count; ++i)
        if (l.plays[i].blend > 25)
            text += (text.empty() ? "" : "+") + play_name(l.plays[i]) + (l.plays[i].blend > 217 ? "" : "." + std::to_string((l.plays[i].blend * 5 + 127) / 255 * 2));
    return text.empty() ? "nothing" : text;
}

// 0 = sama, 1 = animasi yang lain sama sekali
static float unlike(const BodyLooks &a, const BodyLooks &b)
{
    int sum = 0;
    const auto blend_in = [](const BodyLooks &l, const Play &p) {
        for (int i = 0; i < l.count; ++i)
            if (l.plays[i].id == p.id && l.plays[i].key == p.key)
                return (int)l.plays[i].blend;
        return -1;
    };
    for (int i = 0; i < a.count; ++i)
        sum += std::abs((int)a.plays[i].blend - std::max(blend_in(b, a.plays[i]), 0));
    for (int i = 0; i < b.count; ++i)
        if (blend_in(a, b.plays[i]) < 0)
            sum += b.plays[i].blend;
    return sum / 510.0f;
}
static float between(const CVector &a, const CVector &b)
{
    return std::acos(std::min(std::max(DotProduct(a, b) / std::max(a.Magnitude() * b.Magnitude(), 0.0001f), -1.0f), 1.0f)) * 57.29578f;
}
