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
#include "Code/Core/KeyGen.h"
#include "Code/Core/Pools.h"
#include "Code/Core/player.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/HierarchyIds.h"
#include "Code/Task/TaskCar.h"
#include "Code/Task/TaskCarAccessories.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Heli.h"  // kolam kenderaan: slot = CHeli pada 32-bit, CPlane pada 64-bit (Pools.h)
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/VehicleAnimGroupData.h"

#include <chrono>

namespace
{
struct EnterCar { typedef CVehicle *CTaskComplexEnterCar::*type; friend type member_of(EnterCar); };
struct EnterDoor { typedef int CTaskComplexEnterCar::*type; friend type member_of(EnterDoor); };
struct LeaveCar { typedef CVehicle *CTaskComplexLeaveCar::*type; friend type member_of(LeaveCar); };
struct LeaveDoor { typedef int CTaskComplexLeaveCar::*type; friend type member_of(LeaveDoor); };
struct CloseRolling { typedef void (CTaskSimpleCarDrive::*type)(const CPed *); friend type member_of(CloseRolling); };
template struct Grant<CloseRolling, &CTaskSimpleCarDrive::StartAnimDoorCloseRolling>;
template struct Grant<EnterCar, &CTaskComplexEnterCar::m_pTargetVehicle>;
template struct Grant<EnterDoor, &CTaskComplexEnterCar::m_iTargetDoor>;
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
};
AtDoor Mine, Hands[Slots];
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

// task naik / turun yang sedang jalan; false = tiada, atau bukan kereta
bool read_task(CPed *ped, AtDoor &now)
{
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTask *t = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
    if (!t)
        t = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER);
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
    else if ((t = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR)) != NULL)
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
// gamepad; skrin sentuh tidak)
bool leaves_it_open(const CAutomobile *a, const mcsamp::OnFoot &d, bool pc)
{
    constexpr uint16_t Aim = 128;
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
        PcClient[id] = PcClient[id] || his.extra == 2 || his.extra == 8 || his.extra == 100 || his.extra == 232;  // (uint8) kelajuan campuran
        h.pc_named = h.pc_named || (his.key && named(his.key, a, ANIM_VEH_ALIGN_LHS, ANIM_VEH_ALIGNHI_RHS));
        h.pc_opened = h.pc_opened || (his.key && named(his.key, a, ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS, ANIM_VEH_CLOSE_INSIDE_REAR_RHS));
    }
    // Task kita habis lebih dahulu daripada beritanya (paket tertangguh): pintu itu dibuka semula
    if (h.ended_ms && his.left_open && !h.jumps && has_door(a, h.part))
    {
        leave_open(a, h.part);
        h = AtDoor();
    }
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
    PcClient[id] = false;
}
}  // namespace game
}  // namespace mcsamp

extern "C" int mc_samp_open_door_driver(const void *ped)
{
    const CPed *p = (const CPed *)ped;
    if (!mc_samp_remote_ped(p) || !p->m_nPedFlags.bInVehicle || !p->m_pMyVehicle || p->m_pMyVehicle->pDriver != p || p->m_pMyVehicle->GetBaseVehicleType() != VEHICLE_TYPE_CAR)
        return 0;
    const CAutomobile *a = (const CAutomobile *)p->m_pMyVehicle;
    return a->Damage.GetDoorStatus(FRONT_LEFT_DOOR) == DT_DOOR_SWINGING_FREE && !a->IsDoorMissing(FRONT_LEFT_DOOR) ? 1 : 0;
}
