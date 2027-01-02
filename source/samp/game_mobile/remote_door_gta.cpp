// C++, source/samp/game_mobile/remote_door_gta.cpp, semua platform (source GTA 2.10: iOS, Android, PC)
// Pintu kereta di tangan pemain lain. Di telefon dia sendiri GTA meninggalkan pintu itu terbuka bila dia tak jadi naik, turun sambil
// berjalan pergi (PC dan gamepad), atau turun dari kereta yang terbakar. Di sini ped dia bukan pemain GTA: task yang dihentikan
// menutup pintu, dan task yang dibiar habis menutupnya juga, jadi pintu yang sama terbuka di satu skrin dan tertutup di skrin lain.
// Client kita memberitahunya (bait delta 207, body_animation_gta.cpp). SA-MP PC tidak: animasi pintu yang terakhir dimulakannya ada dalam
// paketnya semasa dia naik, dan bila dia turun syarat GTA sendiri dikira di sini (kayu ditolak, kereta terbakar).
#include "../../doors/mc_doors.h"
#include "../core/game.h"
#include "private_member.h"
#include "remote_gta.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Control/script.h"
#include "Code/Core/KeyGen.h"
#include "Code/Core/Pools.h"
#include "Code/Core/player.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/HierarchyIds.h"
#include "Code/Task/TaskCar.h"
#include "Code/Task/TaskCarAccessories.h"
#include "Code/Task/TaskCarUtils.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Heli.h"  // kolam kenderaan: slot = CHeli pada 32-bit, CPlane pada 64-bit (Pools.h)
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/VehicleAnimGroupData.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace
{
struct EnterCar { typedef CVehicle *CTaskComplexEnterCar::*type; friend type member_of(EnterCar); };
struct EnterDoor { typedef int CTaskComplexEnterCar::*type; friend type member_of(EnterDoor); };
struct EnterStep { typedef CTask *(CTaskComplexEnterCar::*type)(const int, CPed *); friend type member_of(EnterStep); };
struct LeaveCar { typedef CVehicle *CTaskComplexLeaveCar::*type; friend type member_of(LeaveCar); };
struct LeaveDoor { typedef int CTaskComplexLeaveCar::*type; friend type member_of(LeaveDoor); };
struct CloseRolling { typedef void (CTaskSimpleCarDrive::*type)(const CPed *); friend type member_of(CloseRolling); };
template struct Grant<CloseRolling, &CTaskSimpleCarDrive::StartAnimDoorCloseRolling>;
template struct Grant<EnterCar, &CTaskComplexEnterCar::m_pTargetVehicle>;
template struct Grant<EnterDoor, &CTaskComplexEnterCar::m_iTargetDoor>;
template struct Grant<EnterStep, &CTaskComplexEnterCar::CreateSubTask>;
template struct Grant<LeaveCar, &CTaskComplexLeaveCar::m_pTargetVehicle>;
template struct Grant<LeaveDoor, &CTaskComplexLeaveCar::m_iTargetDoor>;

constexpr int Slots = 1004;
constexpr uint32_t TellMs = 1500;     // pemain sendiri: selama ni pakenya berkata pintu itu ditinggalkan terbuka
constexpr uint32_t RememberMs = 3000;  // pintu yang ditutup di sini bila dia sudah duduk, atau bila task kita habis dahulu
constexpr float StandsOpen = 0.5f;
const int32 DoorParts[6] = {CAR_BONNET, CAR_BOOT, CAR_DOOR_LF, CAR_DOOR_RF, CAR_DOOR_LR, CAR_DOOR_RR};

struct AtDoor
{
    int32 car = -1;      // indeks kolam kenderaan
    int32 part = 0;      // CAR_DOOR_..., 0 = belum dipilih
    bool leaving = false;
    bool touched = false;  // dia sudah memegangnya (membuka, menarik pemandu, masuk, keluar)
    bool jumps = false;    // melompat dari kereta yang bergerak: GTA sendiri melepaskan pintunya, sama di semua skrin
    float ratio = 0.0f;    // pintu itu sebelum disentuh
    uint32 status = 0;
    uint32 ended_ms = 0;   // task sudah habis
    bool sits = false;     // habis kerana dia sudah duduk, pintu masih terbuka masa itu
    bool swings = false;   // RPC 106 yang berkata pintu itu terbuka sampai sebelum dia duduk di sini
    bool pc_opened = false, pc_named = false;
    uint32 another_ms = 0;  // dia di pintu yang lain, sejak bila
    int lock = -1;         // jawapan yang task naiknya dapat di sini: 1 = pintu boleh dibuka, 0 = terkunci, -1 = belum bertanya
};
AtDoor Mine, Hands[Slots];
uint32 ChangedDoor[Slots];  // kali terakhir ped ni dipindahkan ke pintu yang lain
uint8 DoorChanges[Slots];   // berapa kali berturut-turut: orang lain memegang pintu tu di sini, jadi GTA tetap memilih pintu sebelah
bool PcClient[Slots];  // bait delta yang hanya PC tulis pernah sampai (client telefon lama: sentiasa 4)

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

eDoors door_of(int32 part)
{
    for (int i = 0; i < 6; ++i)
        if (DoorParts[i] == part)
            return (eDoors)i;
    return BONNET;
}

CAutomobile *car_at(int32 index)
{
    CVehicle *v = index >= 0 ? CPools::GetVehiclePool().GetAt(index) : NULL;
    return v && v->GetBaseVehicleType() == VEHICLE_TYPE_CAR ? (CAutomobile *)v : NULL;
}

CTaskComplexEnterCar *enter_task(CPed *ped)
{
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTask *t = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
    return (CTaskComplexEnterCar *)(t ? t : in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER));
}

// task naik / turun yang sedang jalan; false = tiada, atau bukan kereta
bool read_task(CPed *ped, AtDoor &now)
{
    CTask *t = enter_task(ped);
    CVehicle *v = NULL;
    const CTask *sub = NULL;
    if (t)
    {
        v = ((CTaskComplexEnterCar *)t)->*member_of(EnterCar());
        now.part = ((CTaskComplexEnterCar *)t)->*member_of(EnterDoor());
        sub = t->GetSubTask();
        const int step = sub ? sub->GetTaskType() : (int)CTaskTypes::TASK_NONE;
        if (!now.part && step == CTaskTypes::TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL)
            now.part = ((const CTaskComplexGoToCarDoorAndStandStill *)sub)->GetTargetDoor();
        now.touched = step == CTaskTypes::TASK_SIMPLE_CAR_OPEN_DOOR_FROM_OUTSIDE || step == CTaskTypes::TASK_SIMPLE_CAR_SLOW_DRAG_PED_OUT ||
                      step == CTaskTypes::TASK_SIMPLE_CAR_GET_IN || step == CTaskTypes::TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_INSIDE ||
                      step == CTaskTypes::TASK_SIMPLE_CAR_SHUFFLE;
    }
    else if ((t = ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR)) != NULL)
    {
        v = ((CTaskComplexLeaveCar *)t)->*member_of(LeaveCar());
        now.part = ((CTaskComplexLeaveCar *)t)->*member_of(LeaveDoor());
        now.leaving = true;
        sub = t->GetSubTask();
        const int step = sub ? sub->GetTaskType() : (int)CTaskTypes::TASK_NONE;
        now.touched = step == CTaskTypes::TASK_SIMPLE_CAR_GET_OUT || step == CTaskTypes::TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_OUTSIDE ||
                      step == CTaskTypes::TASK_SIMPLE_CAR_SET_PED_OUT;
        now.jumps = step == CTaskTypes::TASK_SIMPLE_CAR_JUMP_OUT;
    }
    if (!v || v->GetBaseVehicleType() != VEHICLE_TYPE_CAR)
        return false;
    now.car = CPools::GetVehiclePool().GetIndex(v);
    return true;
}

// setiap frame: mengikut task dia. true = task itu baru habis
bool watch(CPed *ped, AtDoor &h, uint32_t now_ms)
{
    AtDoor now;
    if (!ped || !read_task(ped, now))
    {
        const bool ends = h.car >= 0 && !h.ended_ms;
        if (ends)
            h.ended_ms = now_ms ? now_ms : 1;
        return ends;
    }
    if (h.car != now.car || h.leaving != now.leaving || h.ended_ms)
    {
        h = AtDoor();
        h.car = now.car;
        h.leaving = now.leaving;
    }
    if (now.part)
        h.part = now.part;
    CAutomobile *a = car_at(h.car);
    if (!now.touched && !h.touched && h.part && a)
    {
        h.ratio = a->GetDooorAngleOpenRatio((uint32)h.part);
        h.status = a->Damage.GetDoorStatus(h.part);
    }
    h.touched = h.touched || now.touched;
    h.jumps = h.jumps || now.jumps;
    return false;
}

bool has_door(const CAutomobile *a, int32 part)
{
    return a && a->GetStatus() != STATUS_WRECKED && (part == CAR_DOOR_LF || part == CAR_DOOR_RF || part == CAR_DOOR_LR || part == CAR_DOOR_RR) &&
           a->m_aCarNodes[part] && !a->IsDoorMissing(door_of(part));
}

// cara GTA meninggalkan pintu: terbuka penuh dan bebas berayun
void leave_open(CAutomobile *a, int32 part)
{
    a->OpenDoor(NULL, part, door_of(part), 1.0f, false);
    const uint32 status = a->Damage.GetDoorStatus(part);
    if (status == DT_DOOR_INTACT || status == DT_DOOR_BASHED)
        a->Damage.SetDoorStatus(part, status + 1);
}

// CTaskSimpleCarCloseDoorFromOutside::StartAnim: pemain tak menutup pintu kereta yang terbakar, atau kalau dia menolak kayunya (PC dan
// gamepad; skrin sentuh tidak). Dari kereta di atas bumbungnya dia merangkak keluar tanpa membuka pintu
bool leaves_it_open(const CAutomobile *a, const mcsamp::OnFoot &d, bool pc)
{
    constexpr uint16_t Aim = 128;
    CUpsideDownCarCheck roof;
    if (roof.IsCarUpsideDown(a))
        return false;
    return a->m_pFire || a->Damage.GetEngineStatus() >= ENGINE_STATUS_ON_FIRE || (pc && (d.lr || d.ud || (d.keys & Aim)));
}
bool named(uint32_t key, const CVehicle *v, int from, int to)
{
    for (int id = from; id <= to; ++id)
    {
        const CAnimManager::AnimAssocDefinition &group = CAnimManager::ms_aAnimAssocDefinitions[CVehicleAnimGroupData::GetAnimGroup(v->pHandling->AnimGroup, id)];
        for (int i = 0; i < group.numReqAnims; ++i)
            if (group.aAnimDesc[i].id == id && group.aReqAnims[i][0] && CKeyGen::GetUppercaseKey(group.aReqAnims[i]) == key)
                return true;
    }
    return false;
}

// Server boleh mengunci kereta bagi sesetengah pemain sahaja (SetVehicleParamsForPlayer): yang menentukan pintu itu terbuka ialah kuncinya di
// telefon dia, dan animasinya yang memberitahu. 1 = dia membukanya, 0 = terkunci baginya, -1 = tangannya belum sampai
int lock_he_found(const mcsamp::OnFoot &d, const CVehicle *v)
{
    const uint32_t key = mcsamp::game::his_animation(d).key;
    if (!key)
        return -1;
    if (named(key, v, ANIM_VEH_OPEN_OUTSIDE_LOCKED_LHS, ANIM_VEH_OPEN_OUTSIDE_LOCKED_RHS))
        return 0;
    return named(key, v, ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS, ANIM_VEH_CLOSE_INSIDE_REAR_RHS) ? 1 : -1;
}

// Langkah naik kenderaan: di telefonnya dan di sini
enum class Step
{
    Unknown = -1,
    Walks,
    Aligns,
    Opens,
    PullsOut,
    GetsIn,
    Closes,
    Shuffles
};

Step step_told(const mcsamp::OnFoot &d, const CPed *ped, const CVehicle *v)
{
    static const struct
    {
        int from, to;
        Step step;
    } steps[] = {{ANIM_VEH_ALIGN_LHS, ANIM_VEH_ALIGNHI_RHS, Step::Aligns},
                 {ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS, ANIM_VEH_OPEN_OUTSIDE_REAR_RHS, Step::Opens},
                 {ANIM_VEH_GETIN_FRONT_LHS, ANIM_VEH_GETIN_WINDOW, Step::GetsIn},
                 {ANIM_VEH_PULLOUT_LHS, ANIM_VEH_PULLOUT_WINDOW, Step::PullsOut},
                 {ANIM_VEH_CLOSE_INSIDE_FRONT_LHS, ANIM_VEH_CLOSE_INSIDE_REAR_RHS, Step::Closes},
                 {ANIM_VEH_SHUFFLE_LHS, ANIM_VEH_SHUFFLE_RHS, Step::Shuffles}};
    const uint32_t key = mcsamp::game::his_animation(d).key;
    for (const auto &s : steps)
        if (key && named(key, v, s.from, s.to))
            return s.step;
    return mcsamp::game::remote_doing(d, ped) == mcsamp::game::Doing::Steps ? Step::Walks : Step::Unknown;
}

Step step_here(const CTaskComplexEnterCar *enter)
{
    const CTask *sub = enter->GetSubTask();
    switch (sub ? sub->GetTaskType() : (int)CTaskTypes::TASK_NONE)
    {
    case CTaskTypes::TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL: return Step::Walks;
    case CTaskTypes::TASK_SIMPLE_CAR_ALIGN: return Step::Aligns;
    case CTaskTypes::TASK_SIMPLE_CAR_OPEN_DOOR_FROM_OUTSIDE: return Step::Opens;
    case CTaskTypes::TASK_SIMPLE_CAR_SLOW_DRAG_PED_OUT: return Step::PullsOut;
    case CTaskTypes::TASK_SIMPLE_CAR_GET_IN: return Step::GetsIn;
    case CTaskTypes::TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_INSIDE: return Step::Closes;
    case CTaskTypes::TASK_SIMPLE_CAR_SHUFFLE: return Step::Shuffles;
    default: return Step::Unknown;
    }
}

// Jalannya ke pintu dikira sendiri oleh setiap telefon (orang yang berdiri di tengah jalan, laju, FPS), jadi ped di sini boleh sampai sesaat
// lebih awal atau lewat, dan semua langkah selepasnya ikut teranjak. Awal = tangannya menunggu; lewat = langkahnya dipercepat
struct Pace
{
    uint32 ahead_ms = 0, behind_ms = 0, held_ms = 0, last_ms = 0;
    int anim = -1;
    float speed = 1.0f;
};
Pace Paces[Slots];

// animasi langkah naik yang sedang main
CAnimBlendAssociation *step_animation(CPed *ped)
{
    CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation((RpClump *)ped->GetRwObject());
    while (a && (a->GetAnimGrp() < ANIM_VEH_STD || a->GetAnimGrp() >= ANIM_NUM_ASSOCGROUPS || a->GetBlendDelta() < 0.0f))
        a = RpAnimBlendGetNextAssociation(a);
    return a;
}

// tiada berita daripadanya lagi (app ditinggalkan, sudah duduk): animasi yang ditahan disambung
void own_pace(Pace &p, CPed *ped)
{
    CAnimBlendAssociation *a = ped && p.anim >= 0 ? step_animation(ped) : NULL;
    if (a && a->GetAnimId() == p.anim)
        a->SetSpeed(p.speed);
    p = Pace();
}

void keep_step(Pace &p, CPed *ped, const mcsamp::OnFoot &d, uint32 now)
{
    constexpr uint32 Ahead = 80, Behind = 250, LongestWait = 4000, WalksLate = 600;
    constexpr float Hurry = 2.5f;
    CTaskComplexEnterCar *enter = enter_task(ped);
    CVehicle *v = enter ? enter->*member_of(EnterCar()) : NULL;
    const Step here = v ? step_here(enter) : Step::Unknown, there = v ? step_told(d, ped, v) : Step::Unknown;
    CAnimBlendAssociation *a = here > Step::Walks ? step_animation(ped) : NULL;
    if (!enter)
        return own_pace(p, ped);
    const bool knows = here != Step::Unknown && there != Step::Unknown;
    const uint32 passed = p.last_ms ? now - p.last_ms : 0;
    p.last_ms = now ? now : 1;
    p.ahead_ms = knows && here > there ? p.ahead_ms + passed : 0;
    p.behind_ms = knows && here < there ? p.behind_ms + passed : 0;
    if (here == Step::Walks && p.behind_ms > WalksLate)
    {
        p.behind_ms = 0;
        const int door = ((const CTaskComplexGoToCarDoorAndStandStill *)enter->GetSubTask())->GetTargetDoor();
        if (door)
        {
            const CVector at = CCarEnterExit::GetPositionToOpenCarDoor(*v, door);
            ped->SetPosition(CVector(at.x, at.y, ped->GetPosition().z));
        }
    }
    if (!a)
        return;
    if (p.anim != a->GetAnimId())
    {
        p.anim = a->GetAnimId();
        p.speed = a->GetSpeed();
    }
    const bool waits = p.ahead_ms > Ahead && p.held_ms < LongestWait;
    p.held_ms += waits ? passed : 0;
    a->SetSpeed(waits ? 0.0f : p.behind_ms > Behind ? p.speed * Hurry : p.speed);
}

// Setiap telefon memilih pintu yang paling dekat daripada tempat pednya sendiri. Kalau dia di belakang atau di hadapan kereta, dua telefon
// boleh memilih sebelah yang berlainan: dia naik dari kiri di skrinnya, dan dari kanan di skrin lain. benar = pintu ped ni bukan pintunya
bool right_side(int32 part)
{
    return part == CAR_DOOR_RF || part == CAR_DOOR_RR;
}

bool uses_another_door(const CPed *ped, CAutomobile *a, int32 part, const mcsamp::OnFoot &d)
{
    const uint32_t key = mcsamp::game::his_animation(d).key;
    for (int id = ANIM_VEH_ALIGN_LHS; key && id <= ANIM_VEH_CLOSE_INSIDE_REAR_RHS; ++id)
    {
        if (id == ANIM_VEH_GETIN_WINDOW || id == ANIM_VEH_PULLOUT_WINDOW)
            continue;
        if (named(key, a, id, id))
        {
            const bool even = id < ANIM_VEH_PULLOUT_LHS || id >= ANIM_VEH_CLOSE_INSIDE_FRONT_LHS;  // dua tingkap mengganjak turutan kiri, kanan
            const int from = id < ANIM_VEH_GETIN_WINDOW ? ANIM_VEH_ALIGN_LHS : even ? ANIM_VEH_CLOSE_INSIDE_FRONT_LHS : ANIM_VEH_PULLOUT_LHS;
            return (((id - from) & 1) != 0) != right_side(part);
        }
    }
    // dia masih berjalan: pintu lain yang lebih dekat dengannya
    const CTaskComplexEnterCar *enter = enter_task(const_cast<CPed *>(ped));
    if (!enter || step_here(enter) != Step::Walks || mcsamp::game::remote_doing(d, ped) != mcsamp::game::Doing::Steps)
        return false;
    const bool driver = enter->GetTaskType() == CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER;
    const CVector his(d.x, d.y, d.z);
    const float mine = (CCarEnterExit::GetPositionToOpenCarDoor(*a, part) - his).Magnitude2D();
    for (const int32 other : {CAR_DOOR_LF, CAR_DOOR_RF, CAR_DOOR_LR, CAR_DOOR_RR})
        if (other != part && a->m_aCarNodes[other] && (driver ? other == CAR_DOOR_LF || other == CAR_DOOR_RF : other != CAR_DOOR_LF) &&
            (CCarEnterExit::GetPositionToOpenCarDoor(*a, other) - his).Magnitude2D() + 1.0f < mine)
            return true;
    return false;
}

// Ped kita sampai ke pintu lebih dahulu daripada beritanya, jadi ia memakai kunci di sini. Kuncinya lain: tangannya terus ditukar kepada
// apa yang dia sendiri buat. false = langkah tu sudah lepas
bool change_hand(CPed *ped, CAutomobile *a, AtDoor &h, bool opens)
{
    CTaskComplexEnterCar *enter = enter_task(ped);
    const CTask *step = enter ? enter->GetSubTask() : NULL;
    const int wrong = opens ? CTaskTypes::TASK_SIMPLE_CAR_OPEN_LOCKED_DOOR_FROM_OUTSIDE : CTaskTypes::TASK_SIMPLE_CAR_OPEN_DOOR_FROM_OUTSIDE;
    if (!step || step->GetTaskType() != wrong)
        return false;
    const int from = opens ? ANIM_VEH_OPEN_OUTSIDE_LOCKED_LHS : ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS, to = opens ? ANIM_VEH_OPEN_OUTSIDE_LOCKED_RHS : ANIM_VEH_OPEN_OUTSIDE_REAR_RHS;
    for (int id = from; id <= to; ++id)
        if (CAnimBlendAssociation *hand = RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), id))
        {
            hand->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
            hand->SetBlendDelta(-8.0f);
        }
    enter->SetSubTask((enter->*member_of(EnterStep()))(opens ? CTaskTypes::TASK_SIMPLE_CAR_OPEN_DOOR_FROM_OUTSIDE : CTaskTypes::TASK_SIMPLE_CAR_OPEN_LOCKED_DOOR_FROM_OUTSIDE, ped));
    h.lock = opens;
    if (!opens && has_door(a, h.part))
    {
        a->OpenDoor(NULL, h.part, door_of(h.part), h.ratio, false);
        a->Damage.SetDoorStatus(h.part, h.status);
    }
    return true;
}
}  // namespace

namespace mcsamp
{
namespace game
{
void own_door_watch(uint32_t now)
{
    CPlayerPed *me = FindPlayerPed(-1);
    if (!watch(me, Mine, now))
        return;
    const CAutomobile *a = car_at(Mine.car);
    const uint32 status = has_door(a, Mine.part) ? a->Damage.GetDoorStatus(Mine.part) : (uint32)DT_DOOR_INTACT;
    if ((status != DT_DOOR_SWINGING_FREE && status != DT_DOOR_BASHED_AND_SWINGING_FREE) || a->GetDooorAngleOpenRatio((uint32)Mine.part) < StandsOpen ||
        (me && me->m_nPedFlags.bInVehicle))
        Mine = AtDoor();
}

bool own_door_left_open()
{
    return Mine.ended_ms && now_ms() - Mine.ended_ms < TellMs;
}

void remote_door_watch(uint16_t id, CPed *ped, const OnFoot *d, uint32_t now)
{
    if (id >= Slots)
        return;
    AtDoor &h = Hands[id];
    if (!d || !ped || !remote_names_partial(id, his_animation(*d)))
        own_pace(Paces[id], ped);
    else
        keep_step(Paces[id], ped, *d, now);
    watch(ped, h, now);
    if (h.car < 0)
        return;
    CAutomobile *a = car_at(h.car);
    if (!a || (h.ended_ms && now - h.ended_ms > RememberMs))
    {
        h = AtDoor();
        return;
    }
    if (!d)
        return;
    const HisAnimation his = his_animation(*d);
    if (!his.ours)
    {
        remote_names_partial(id, his);
        h.pc_named = h.pc_named || (his.key && named(his.key, a, ANIM_VEH_ALIGN_LHS, ANIM_VEH_ALIGNHI_RHS));
        h.pc_opened = h.pc_opened || (his.key && named(his.key, a, ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS, ANIM_VEH_CLOSE_INSIDE_REAR_RHS));
    }
    constexpr uint32_t WrongDoorFor = 150, TryAgain = 1200, Forget = 6000;
    if (now - ChangedDoor[id] > Forget)
        DoorChanges[id] = 0;
    const bool another = !h.leaving && !h.ended_ms && h.part && remote_names_partial(id, his) && uses_another_door(ped, a, h.part, *d);
    h.another_ms = !another ? 0 : h.another_ms ? h.another_ms : now ? now : 1;
    if (another && now - h.another_ms > WrongDoorFor && now - ChangedDoor[id] > TryAgain && DoorChanges[id] < 2)
    {
        ChangedDoor[id] = now;
        ++DoorChanges[id];
        const bool passenger = ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER) != NULL;
        const uint16_t vehicle = vehicle_id_of(a);
        remote_cut_vehicle_task(id, ped, true, d);
        h = AtDoor();
        ped->SetPosition(CVector(d->x, d->y, d->z));
        remote_enter_vehicle(id, vehicle, passenger);
        return;
    }
    const int found = h.lock >= 0 && !h.leaving && !h.ended_ms ? lock_he_found(*d, a) : -1;
    if (found >= 0 && found != h.lock && !change_hand(ped, a, h, found == 1))
    {
        // beritanya sangat lewat: task tu sudah berhenti di pintu. Cuba sekali lagi dari mula
        const bool passenger = ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER) != NULL;
        const uint16_t vehicle = vehicle_id_of(a);
        remote_cut_vehicle_task(id, ped, true, d);
        h = AtDoor();
        remote_enter_vehicle(id, vehicle, passenger);
        return;
    }
    // Task kita habis lebih dahulu daripada beritanya (paket tertangguh): pintu itu dibuka semula
    if (h.ended_ms && his.left_open && !h.jumps && has_door(a, h.part))
    {
        leave_open(a, h.part);
        h = AtDoor();
    }
}

bool remote_names_partial(uint16_t id, const HisAnimation &his)
{
    if (id >= Slots || his.ours)
        return his.ours;
    PcClient[id] = PcClient[id] || his.extra == 2 || his.extra == 8 || his.extra == 100 || his.extra == 232;  // (uint8) kelajuan campuran
    return PcClient[id];
}

bool remote_at_door(const OnFoot &d, const CVehicle *v)
{
    const uint32_t key = his_animation(d).key;
    return key && named(key, v, ANIM_VEH_ALIGN_LHS, ANIM_VEH_OPEN_OUTSIDE_LOCKED_RHS);
}

bool remote_lies_outside(const OnFoot &d)
{
    constexpr int Most = 160;
    static uint32 keys[Most];
    static int count = 0;
    if (!count)
        for (int group = ANIM_VEH_STD; group < ANIM_NUM_ASSOCGROUPS; ++group)
        {
            const CAnimManager::AnimAssocDefinition &a = CAnimManager::ms_aAnimAssocDefinitions[group];
            for (int i = 0; i < a.numReqAnims && count < Most; ++i)
            {
                const int id = a.aAnimDesc[i].id;
                if ((id == ANIM_VEH_JUMPOUT_LHS || id == ANIM_VEH_JUMPOUT_RHS || id == ANIM_VEH_FALL_OUT_LHS || id == ANIM_VEH_FALL_OUT_RHS) && a.aReqAnims[i][0])
                    keys[count++] = CKeyGen::GetUppercaseKey(a.aReqAnims[i]);
            }
        }
    const uint32_t key = his_animation(d).key;
    return key && std::find(keys, keys + count, key) != keys + count;
}

// pintu yang sedang ditujunya; NULL = tak berjalan ke mana-mana pintu
static CVehicle *walks_to(CPed *ped, CVector &door_at)
{
    const CTaskComplexEnterCar *enter = enter_task(ped);
    CVehicle *v = enter && step_here(enter) == Step::Walks ? enter->*member_of(EnterCar()) : NULL;
    const int door = v ? ((const CTaskComplexGoToCarDoorAndStandStill *)enter->GetSubTask())->GetTargetDoor() : 0;
    if (!door)
        return NULL;
    door_at = CCarEnterExit::GetPositionToOpenCarDoor(*v, door);
    return v;
}

bool remote_near_door(CPed *ped, float metres)
{
    CVector at;
    return walks_to(ped, at) && (at - ped->GetPosition()).Magnitude2D() < metres;
}

// GTA mula membuka pintu setengah meter daripadanya. Orang yang berdiri di situ menghalang dia di telefonnya sendiri, tetapi bukan ped ni
void remote_waits_at_door(CPed *ped, const OnFoot &d)
{
    constexpr float Reached = 0.5f, Waits = 0.6f;
    CVector at;
    CVehicle *v = walks_to(ped, at);
    if (!v || step_told(d, ped, v) != Step::Walks || std::hypot(d.x - at.x, d.y - at.y) <= Reached)
        return;
    const CVector pos = ped->GetPosition();
    const float dx = pos.x - at.x, dy = pos.y - at.y, dist = std::hypot(dx, dy);
    if (dist < Waits && dist > 0.01f)
        ped->SetPosition(CVector(at.x + dx / dist * Waits, at.y + dy / dist * Waits, pos.z));
}

bool remote_left_door_open(uint16_t id, const OnFoot &d)
{
    if (id >= Slots || Hands[id].car < 0 || Hands[id].ended_ms || Hands[id].jumps)
        return false;
    const HisAnimation his = his_animation(d);
    CAutomobile *a = car_at(Hands[id].car);
    return his.left_open || (!his.ours && Hands[id].leaving && a && leaves_it_open(a, d, PcClient[id]));
}

void remote_cut_vehicle_task(uint16_t id, CPed *ped, bool default_task, const OnFoot *d)
{
    AtDoor h = id < Slots ? Hands[id] : AtDoor();
    CAutomobile *a = h.ended_ms ? NULL : car_at(h.car);
    const bool open_now = has_door(a, h.part) && a->GetDooorAngleOpenRatio((uint32)h.part) > StandsOpen;
    const uint32 status = has_door(a, h.part) ? a->Damage.GetDoorStatus(h.part) : (uint32)DT_DOOR_INTACT;
    const bool open = d ? remote_left_door_open(id, *d) : false;
    const bool ours = d && his_animation(*d).ours;
    ped->GetPedIntelligence()->FlushImmediately(default_task);
    if (!a || id >= Slots)
        return;
    Hands[id].ended_ms = now_ms() ? now_ms() : 1;
    Hands[id].sits = !d && open_now;
    Hands[id].swings = Hands[id].sits && (status == DT_DOOR_SWINGING_FREE || status == DT_DOOR_BASHED_AND_SWINGING_FREE);
    if (!d || !has_door(a, h.part))
        return;
    // Server memindahkannya di tengah jalan: task dia dihentikan, dan GTA menutup pintunya
    const bool beside = (CVector(d->x, d->y, d->z) - a->GetPosition()).Magnitude2D() < 5.0f;
    if (open || (!h.leaving && !ours && beside && (h.pc_opened || (!h.pc_named && h.touched))))
        leave_open(a, h.part);
    else if (!h.leaving)  // dia tak pernah menyentuhnya: GTA menutupnya bila task dihentikan
    {
        a->OpenDoor(NULL, h.part, door_of(h.part), h.ratio, false);
        a->Damage.SetDoorStatus(h.part, h.status);
    }
}

// Pemandu itu memecut tanpa menutup pintunya: pintu terbuka, dan dia duduk macam masa dia masuk (badannya tak bergerak selagi pintu terbuka)
static void left_open_by_driver(CAutomobile *a, int32 part)
{
    leave_open(a, part);
    if (a->pDriver && mc_samp_remote_ped(a->pDriver) && !a->GetRideAnimData())
        CAnimManager::BlendAnimation((RpClump *)a->pDriver->GetRwObject(), ANIM_STD_PED, a->m_nVehicleFlags.bLowVehicle ? ANIM_STD_CAR_SIT_LO : ANIM_STD_CAR_SIT, 1000.0f);
}

// RPC 106: pintu depan kini bebas berayun. Kalau pemandunya baru duduk dan pintunya terbuka di sini masa itu, dia tak pernah menutupnya
void door_swings(CVehicle *v, int32_t part)
{
    const int32 index = CPools::GetVehiclePool().GetIndex(v);
    for (const AtDoor &h : Hands)
        if (h.sits && h.car == index && h.part == part && now_ms() - h.ended_ms < RememberMs && has_door(car_at(index), part))
            return left_open_by_driver(car_at(index), part);
}

// Memandu dengan pintu terbuka. CTaskSimpleCarDrive::ProcessPed (pemain sahaja, ia membaca pad): selagi dia memecut, membrek atau
// membelok, tangannya diam; bila dia melepaskan semuanya dia menarik pintu itu
static void drives_with_open_door(CPed *ped, CVehicle *v, bool controls)
{
    if (!ped || !mc_samp_open_door_driver(ped))
        return;
    CAnimBlendAssociation *a = RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), ANIM_VEH_CLOSE_DOOR_ROLLING);
    if (a)
        return v->ProcessOpenDoor(ped, CAR_DOOR_LF, CVehicleAnimGroupData::GetAnimGroup(v->pHandling->AnimGroup, ANIM_VEH_CLOSE_DOOR_ROLLING),
                                  ANIM_VEH_CLOSE_DOOR_ROLLING, a->GetCurrentTime());
    CTask *drive = ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_CAR_DRIVE);
    if (!controls && drive && !(v->m_nGettingOutFlags & 1) && !(v->m_nGettingInFlags & 1))
        (((CTaskSimpleCarDrive *)drive)->*member_of(CloseRolling()))(ped);
}

void remote_drives_off(uint16_t id, CVehicle *v, uint16_t keys, uint16_t steering)
{
    constexpr uint16_t Gas = 8, Brake = 32;
    drives_with_open_door(remote_ped_of(id), v, (keys & (Gas | Brake)) || steering);
    if (id >= Slots || !Hands[id].sits)
        return;
    AtDoor &h = Hands[id];
    CAutomobile *a = car_at(h.car);
    // Client kita menghantar status pintunya sendiri (RPC 106). PC tidak: pedal penuh semasa duduk = pintu tak ditutup
    const OnFoot *d = remote_sync(id);
    const bool ours = d && his_animation(*d).ours;
    if (a == v && !h.leaving && has_door(a, h.part) && (h.swings || (!ours && (keys & (Gas | Brake)))))
        left_open_by_driver(a, h.part);
    h.swings = false;
    if (!ours)
        h.sits = false;
}

void remote_door_reset(uint16_t id)
{
    if (id >= Slots)
        return;
    Hands[id] = AtDoor();
    Paces[id] = Pace();
    PcClient[id] = false;
}
}  // namespace game
}  // namespace mcsamp

extern "C" float mc_samp_drag_speed(const void *ped, float anybody, float player)
{
    const int32_t id = mc_samp_remote_ped(ped) ? mcsamp::game::remote_id_of((const CPed *)ped) : -1;
    if (id < 0 || id >= Slots)
        return anybody;
    const mcsamp::OnFoot *d = mcsamp::game::remote_sync((uint16_t)id);
    const CTaskComplexEnterCar *enter = enter_task((CPed *)ped);
    const CVehicle *v = enter ? enter->*member_of(EnterCar()) : NULL;
    return d && v && mcsamp::game::remote_names_partial((uint16_t)id, mcsamp::game::his_animation(*d)) && mcsamp::game::remote_at_door(*d, v) ? 10.0f : player;
}

extern "C" int mc_samp_door_opens(const void *ped, const void *vehicle)
{
    const CVehicle *v = (const CVehicle *)vehicle;
    const int32_t id = mcsamp::game::remote_id_of((const CPed *)ped);
    const mcsamp::OnFoot *d = id >= 0 && id < Slots ? mcsamp::game::remote_sync((uint16_t)id) : NULL;
    const int found = d ? lock_he_found(*d, v) : -1;
    const bool shut_here = v->m_eDoorLockState == CARLOCK_LOCKED || v->m_eDoorLockState == CARLOCK_LOCKED_PLAYER_INSIDE ||
                           v->m_eDoorLockState == CARLOCK_LOCKED_INITIALLY || v->m_eDoorLockState == CARLOCK_LOCKED_BUT_CAN_BE_DAMAGED;
    const int opens = found >= 0 ? found : shut_here ? 0 : 1;
    if (d && Hands[id].car == CPools::GetVehiclePool().GetIndex((CVehicle *)v))
        Hands[id].lock = opens;
    return opens;
}

extern "C" int mc_samp_open_door_driver(const void *ped)
{
    const CPed *p = (const CPed *)ped;
    if (!mc_samp_remote_ped(p) || !p->m_nPedFlags.bInVehicle || !p->m_pMyVehicle || p->m_pMyVehicle->pDriver != p || p->m_pMyVehicle->GetBaseVehicleType() != VEHICLE_TYPE_CAR)
        return 0;
    const CAutomobile *a = (const CAutomobile *)p->m_pMyVehicle;
    return a->Damage.GetDoorStatus(FRONT_LEFT_DOOR) == DT_DOOR_SWINGING_FREE && !a->IsDoorMissing(FRONT_LEFT_DOOR) ? 1 : 0;
}
