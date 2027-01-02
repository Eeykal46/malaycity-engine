// C++, source/samp/game_mobile/vehicle_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S6a jambatan kenderaan (game.h bahagian S6a): cipta / buang kenderaan server, RPC kenderaan, pemain sendiri dalam
// kenderaan. Ikut client Android lama (game/vehicle.cpp CVehicle::CVehicle / ~CVehicle, game/playerped.cpp
// PutDirectlyInVehicle / ExitCurrentVehicle, net/localplayer.cpp SendInCarFullSyncData) tetapi GTA dipanggil terus
// ikut nama macam badan arahan skrip GTA (CREATE_CAR, SET_CAR_HEADING, WARP_CHAR_INTO_CAR(_AS_PASSENGER),
// TASK_LEAVE_ANY_CAR, DELETE_CAR, WARP_CHAR_FROM_CAR_TO_COORD). Tiada hook.
// S8e keretapi (client R5 game/vehicle.cpp CVehicle::CVehicle cabang keretapi / gerabak + ~CVehicle, game/entity.cpp
// CEntity::Teleport, net/localplayer.cpp kamera keretapi, game/hooks.cpp keluar keretapi): CREATE_MISSION_TRAIN,
// DELETE_MISSION_TRAIN, SET_MISSION_TRAIN_COORDINATES, DELETE_CHAR, POINT_CAMERA_AT_CAR.
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Control/carctrl.h"
#include "Code/Control/script.h"
#include "Code/Core/Camera.h"
#include "Code/Core/ModelIds.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Pools.h"
#include "Code/Core/World.h"
#include "Code/Event/Events.h"
#include "Code/FrontEnd/HID.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Peds/copped.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskCar.h"
#include "Code/Task/TaskCarAccessories.h"
#include "Code/Task/TaskCarUtils.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Boat.h"
#include "Code/Vehicles/Heli.h"    // kolam kenderaan: slot = CHeli pada 32-bit, CPlane pada 64-bit (Pools.h)
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Vehicles/WaterLevel.h"
#include "Code/Vehicles/train.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"

#include <cmath>
#include <cstring>

// bilangan nod setiap landasan (CTrain::InitTrains baca data/paths/tracks*.dat); global GTA dalam train.cpp, tiada dalam
// train.h
extern Int32 NumTrackNodes[TTYPE_NUMBEROFTHEM];

using mcsamp::game::InCar;
using mcsamp::game::LocalVehicle;
using mcsamp::game::Passenger;
using mcsamp::game::VehicleSpawn;

namespace
{
constexpr int Slots = 2000;  // MAX_VEHICLES 0.3.7
constexpr uint16_t NoVehicle = 0xFFFF;
// kekunci SA-MP dalam kenderaan (a_samp: KEY_CROUCH hon, KEY_FIRE senjata kenderaan, KEY_SPRINT pecut, KEY_JUMP brek /
// undur, KEY_SECONDARY_ATTACK masuk / keluar, KEY_HANDBRAKE brek tangan)
constexpr uint16_t KeyHorn = 2, KeyFire = 4, KeyAccelerate = 8, KeyEnterExit = 16, KeyBrake = 32, KeyHandbrake = 128;
constexpr uint16_t KeyLookRight = 64, KeyLookLeft = 256;  // S9d: drive-by pemandu
constexpr int PedalPressed = 25;  // pad 0..255: joypad ada pemicu analog

int32 Handles[Slots];  // handle pool kenderaan GTA (CPools::GetVehiclePool().GetIndex), -1 = tiada
bool Ready;

void init()
{
    if (Ready)
        return;
    for (int32 &h : Handles)
        h = -1;
    Ready = true;
}

// Model dikunci dalam memori sepanjang kenderaan dibina (model_gta.cpp); lepas tu kenderaan pegang rujukan model sendiri
class KeptModels
{
public:
    bool add(int model)
    {
        if (count_ >= Max || !mcsamp::game::require_model(model))
            return false;
        models_[count_++] = model;
        return true;
    }
    ~KeptModels()
    {
        while (count_ > 0)
            mcsamp::game::release_model(models_[--count_]);
    }

private:
    static constexpr int Max = 4;
    int models_[Max];
    int count_ = 0;
};

// kolam kenderaan GTA penuh: operator new pulang NULL dan pembina CVehicle tulis ke alamat 0
bool vehicle_room(int count)
{
    return CPools::GetVehiclePool().GetNoOfFreeSpaces() >= count;
}

uint8_t byte_of(float v)
{
    return v <= 0.0f ? 0 : v >= 255.0f ? 255 : (uint8_t)v;
}

// pemandu / penumpang dikeluarkan dulu (client lama RemoveEveryoneFromVehicle): arahan skrip
// WARP_CHAR_FROM_CAR_TO_COORD = FlushImmediately (task dalam kereta dibatal = ped keluar) + Teleport.
// Setiap orang di sisi pintunya sendiri: semua di satu tempat = mereka tersekat atas satu sama lain
void warp_out(CPed *ped, CVehicle *v)
{
    if (!ped || !ped->m_nPedFlags.bInVehicle || ped->m_pMyVehicle != v)
        return;
    int seat = 0;  // 0 pemandu, 1 depan kanan, 2 belakang kiri, 3 belakang kanan ...
    for (int i = 0; i < 8 && v->pDriver != ped; ++i)
        if (v->pPassengers[i] == ped)
            seat = i + 1;
    const CVector &pos = v->GetPosition();
    const CVector &right = v->GetMatrix().GetRight(), &forward = v->GetMatrix().GetForward();
    const float side = seat % 2 ? 2.0f : -2.0f, along = -1.2f * (float)(seat / 2);
    ped->GetPedIntelligence()->FlushImmediately(true);
    ped->Teleport(CVector(pos.x + right.x * side + forward.x * along, pos.y + right.y * side + forward.y * along, pos.z + 0.5f), false);
}

bool body_taken_out(CPed *ped, CVehicle *v)  // kerusi yang diduduki mayat boleh dipakai: ia dikeluarkan dahulu
{
    if (ped->IsAlive())
        return false;
    warp_out(ped, v);
    return true;
}

void warp_everyone_out(CVehicle *v)
{
    warp_out(FindPlayerPed(-1), v);
    warp_out(v->pDriver, v);
    for (int i = 0; i < 8; ++i)
        warp_out(v->pPassengers[i], v);
}

bool is_train(const CVehicle *v)
{
    return v && v->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN;
}

// S8e: lokomotif 537 / 538 + trem 449 (client R5: model 0x219 / 0x21a / 0x1c1)
bool train_engine_model(int32 m)
{
    return m == 537 || m == 538 || m == 449;
}

// S8e client R5 CVehicle::CVehicle cabang keretapi: model dimuat, CREATE_MISSION_TRAIN (CTrain::CreateMissionTrain di nod
// landasan terdekat dari semua 4 landasan, keretapi misi = tak berhenti di stesen) jenis 5 (538 + 3 gerabak 570) / 3 (537 + 3
// gerabak 569) / 9 (trem 449), arah = sudut > 180 (R5 tanpa normalkan sudut). GTA tak semak model atau kolam di situ: model
// yang tiada = crash, jadi semua yang keretapi ni guna mesti ada dan terkunci dulu (R5 + client lama muat kelima-lima model
// keretapi satu-satu tanpa kunci pada yang sudah ada). Pemandu AI yang CreateMissionTrain letak dalam lokomotif
// (CPopulation::AddPedInCar, bukan trem) dibuang macam R5 GameRemoveDriverByState598 / client lama GamePrepareTrain:
// arahan skrip DELETE_CHAR (CTheScripts::RemoveThisPed: keluar kenderaan, kenderaan STATUS_ABANDONED, ped dipadam).
CTrain *train_create(const VehicleSpawn &s)
{
    if (NumTrackNodes[TTYPE_MAIN] <= 0)
        return NULL;  // landasan tak dimuat: CreateMissionTrain tiada nod untuk dicari
    const UInt32 config = s.model == 538 ? 5 : s.model == 537 ? 3 : 9;
    const int carriage = s.model == 538 ? 570 : s.model == 537 ? 569 : 0;
    if (!vehicle_room(carriage ? 4 : 1) || !mcsamp::game::ped_room())
        return NULL;
    KeptModels kept;
    if (!kept.add(s.model) || (carriage && (!kept.add(carriage) || !kept.add(MODEL_MALE01))))  // MALE01: pemandu lalai GTA
        return NULL;
    CTrain *engine = NULL;
    CTrain::CreateMissionTrain(CVector(s.x, s.y, s.z), s.angle > 180.0f, config, &engine, NULL, -1, -1, true);
    if (!engine)
        return NULL;
    if (CPed *driver = engine->pDriver)
        if (!driver->IsPlayer())
            CTheScripts::RemoveThisPed(driver);
    engine->m_nHealth = s.health;
    engine->SetAreaCode(s.interior);
    return engine;
}
}  // namespace

namespace mcsamp
{
namespace game
{
CVehicle *vehicle_of(uint16_t id)
{
    init();
    if (id >= Slots || Handles[id] < 0)
        return NULL;
    CVehicle *v = CPools::GetVehiclePool().GetAt(Handles[id]);
    if (!v)
        Handles[id] = -1;  // dibuang GTA (contoh meletup lama + dibersihkan): tunggu StreamIn baru
    return v;
}

uint16_t vehicle_id_of(const CVehicle *v)
{
    init();
    if (!v)
        return NoVehicle;
    const int32 h = CPools::GetVehiclePool().GetIndex((CVehicle *)v);
    for (int i = 1; i < Slots; ++i)
        if (Handles[i] == h)
            return (uint16_t)i;
    return NoVehicle;
}

bool vehicle_create(const VehicleSpawn &s)
{
    init();
    if (s.id == 0 || s.id >= Slots)
        return false;
    vehicle_destroy(s.id);
    if (train_engine_model(s.model))
    {
        if (s.model == 449)
            vehicle_looks_begin(s.id, s.model);  // trem seorang diri; lokomotif ada gerabak yang akan mengambilnya
        CTrain *engine = train_create(s);  // S8e: lokomotif / trem + gerabak dalam satu keretapi GTA
        vehicle_looks_end(s.id, engine);
        if (engine)
            Handles[s.id] = CPools::GetVehiclePool().GetIndex(engine);
        return engine != NULL;
    }
    KeptModels kept;
    if (CModelInfo::IsVehicleModelType(s.model) < 0 || !vehicle_room(1) || !kept.add(s.model))
        return false;
    // CCarCtrl::CreateCarForScript tanpa PlaceOnRoadProperly + ClearSpaceForMissionEntity: SA-MP beri kedudukan tepat
    // dan kenderaan server lain berdekatan tak boleh dibuang. Kedudukan + sudut ditetapkan sebelum CWorld::Add.
    // S8a addsiren: audio GTA (CAEVehicleAudioEntity::Initialise) tanya UsesSiren masa kenderaan dibina (R5
    // g_hookSirenOnce, client lama g_bMcSirenCreating)
    siren_creating(s.siren);
    vehicle_looks_begin(s.id, s.model);
    CVehicle *v = CModelInfo::IsBoatModel(s.model) ? (CVehicle *)new CBoat(s.model, MISSION_VEHICLE)
                                                   : CCarCtrl::GetNewVehicleDependingOnCarModel(s.model, MISSION_VEHICLE);
    siren_creating(false);
    vehicle_looks_end(s.id, v);
    if (!v)
        return false;
    if (s.siren)
        siren_add(v);
    // client lama: z + 0.25 kecuali motosikal / basikal
    const float lift = v->GetBaseVehicleType() == VEHICLE_TYPE_BIKE ? 0.0f : 0.25f;
    v->SetPosition(CVector(s.x, s.y, s.z + lift));
    // SET_CAR_HEADING: darjah 0..360 → radian
    float angle = std::fmod(s.angle, 360.0f);
    if (angle < 0.0f)
        angle += 360.0f;
    v->SetHeading(angle * 3.14159265f / 180.0f);
    v->UpdateRwMatrix();
    v->SetStatus(STATUS_ABANDONED);
    v->m_nVehicleFlags.bIsLocked = true;  // pengurus kereta GTA tak buang (CCarCtrl::RemoveDistantCars)
    v->m_nVehicleFlags.bEngineOn = false;
    v->m_nVehicleFlags.bHasBeenOwnedByPlayer = true;
    v->AutoPilot.TempAction = CAutoPilot::TEMPACT_NONE;
    v->AutoPilot.DrivingMode = CAutoPilot::DRIVINGMODE_STOPFORCARS;
    v->AutoPilot.Mission = CAutoPilot::MISSION_NONE;
    // client lama selepas CREATE_CAR: tangki tak jadi titik lemah, tayar tak pecah sendiri (tayar ikut server S7),
    // pintu tak berkunci (kunci ikut server S7)
    v->m_nVehicleFlags.bPetrolTankIsWeakPoint = false;
    v->m_nVehicleFlags.bTyresDontBurst = true;
    v->m_eDoorLockState = CARLOCK_UNLOCKED;
    v->SetBodyDirtLevel(0.0f);  // SA-MP PC: kenderaan server bersih (GTA: kotor rawak)
    // GTA tak kosongkan titik sentuh tayar kereta baru. Kereta kebal (Rhino) guna normalnya kalau roda tengah sentuh tanah dulu:
    // sampah dalam ingatan = kereta kebal terpelanting tanpa had (kedudukan titik tu: pintu CAutomobile::ProcessSuspension)
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
        for (CColPoint &wheel : ((CAutomobile *)v)->m_aWheelColPoints)
            wheel.SetNormal(0.0f, 0.0f, 1.0f);
    // warna: teras pasang selepas dicipta (S8a vehicle_mods.cpp, R5 CVehiclePool::Create SetColor 0-255)
    vehicle_told_health(v, s.health);
    v->SetAreaCode(s.interior);
    v->m_nFlags.bIsStaticWaitingForCollision = !ground_ready(v);  // beku sampai tanah dimuat (vehicle_ground)
    CWorld::Add(v);
    if (v->GetVehicleType() != VEHICLE_TYPE_HELI && v->GetVehicleType() != VEHICLE_TYPE_PLANE)
        v->AutoPilot.bWaitForValidNodes = true;
    Handles[s.id] = CPools::GetVehiclePool().GetIndex(v);
    return true;
}

void vehicle_destroy(uint16_t id)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return;
    if (is_train(v) && ((CTrain *)v)->m_nTrainFlags.bEngine)
    {
        // S8e lokomotif / trem: DELETE_MISSION_TRAIN (CTrain::RemoveOneMissionTrain = bahagian ni + semua gerabak di
        // belakang). Penumpang setiap bahagian dikeluarkan dulu (R5 RemoveEveryoneFromVehicle; pemain dalam gerabak
        // tak tinggal dalam kenderaan yang dipadam) dan rujukan dibuang macam DELETE_CAR.
        for (CTrain *part = (CTrain *)v; part; part = part->pLinkedToBackward)
            warp_everyone_out(part);
        CTrain *part = (CTrain *)v;
        while (part)
        {
            CTrain *next = part->pLinkedToBackward;
            CWorld::Remove(part);
            CWorld::RemoveReferencesToDeletedObject(part);
            delete part;
            part = next;
        }
        Handles[id] = -1;
        return;
    }
    warp_everyone_out(v);  // gerabak seorang juga (DELETE_CAR: jiran lepas pautan sendiri, rujukan berdaftar)
    siren_remove(v);  // S8a addsiren
    // ped yang sedang mengabaikan kenderaan ni (penunjuk GTA tanpa rujukan): kenderaan baru boleh dapat alamat yang sama
    for (int i = CPools::GetPedPool().GetSize() - 1; i >= 0; --i)
        if (CPed *p = CPools::GetPedPool().GetSlot(i))
            if (p->m_pNOCollisionVehicle == v)
                p->m_pNOCollisionVehicle = NULL;
    // arahan skrip DELETE_CAR
    CWorld::Remove(v);
    CWorld::RemoveReferencesToDeletedObject(v);
    delete v;
    Handles[id] = -1;
}

void vehicle_position(uint16_t id, float x, float y, float z)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return;
    if (is_train(v))
    {
        // S8e keretapi ikut jarak atas landasan: lokomotif / trem = SET_MISSION_TRAIN_COORDINATES (CTrain::
        // SetNewTrainPosition: cari jarak landasan dalam 3 m dari titik ni; client R5 CEntity::Teleport arahan 0x7c7).
        // Gerabak ikut lokomotif (Teleport R5 pada gerabak ditimpa ProcessControl frame seterusnya).
        if (((CTrain *)v)->m_nTrainFlags.bEngine)
            CTrain::SetNewTrainPosition((CTrain *)v, CVector(x, y, z));
        return;
    }
    // CCarCtrl::SetCoordsOfScriptCar tanpa letak atas jalan: kedudukan tepat macam client lama SetPosn
    v->SetIsStatic(false);
    v->Teleport(CVector(x, y, z), false);
    vehicle_remote_moved(id, CVector(x, y, z));
}

bool vehicle_point(uint16_t id, const float offset[3], float pos[3])
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return false;
    const CVector p = v->GetMatrix() * CVector(offset[0], offset[1], offset[2]);
    pos[0] = p.x;
    pos[1] = p.y;
    pos[2] = p.z;
    return true;
}

bool vehicle_info(uint16_t id, VehicleInfo &info)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return false;
    const CVector p = v->GetPosition();
    info.pos[0] = p.x;
    info.pos[1] = p.y;
    info.pos[2] = p.z;
    info.health = v->m_nHealth;
    info.passenger_seats = v->m_nMaxPassengers;
    switch (((CVehicleModelInfo *)CModelInfo::GetModelInfo(v->GetModelIndex()))->GetVehicleClass())
    {
    case VEHICLE_TYPE_CAR:
        info.subtype = 1;
        break;
    case VEHICLE_TYPE_BIKE:
        info.subtype = 2;
        break;
    case VEHICLE_TYPE_HELI:
        info.subtype = 3;
        break;
    case VEHICLE_TYPE_BOAT:
        info.subtype = 4;
        break;
    case VEHICLE_TYPE_PLANE:
        info.subtype = 5;
        break;
    case VEHICLE_TYPE_BMX:
        info.subtype = 6;
        break;
    case VEHICLE_TYPE_TRAIN:
        info.subtype = 7;
        break;
    default:
        info.subtype = 0;  // trak raksasa, quad, treler: tiada nombor di PC juga
    }
    return true;
}

void vehicle_zangle(uint16_t id, float angle)
{
    CVehicle *v = vehicle_of(id);
    if (!v || is_train(v))
        return;  // S8e: arah keretapi dikira dari landasan setiap frame (SET_CAR_HEADING R5 ditimpa)
    float a = std::fmod(angle, 360.0f);
    if (a < 0.0f)
        a += 360.0f;
    v->SetHeading(a * 3.14159265f / 180.0f);
    v->UpdateRwMatrix();
    vehicle_remote_turned(id, v->GetMatrix());
}

void vehicle_health(uint16_t id, float health)
{
    if (CVehicle *v = vehicle_of(id))
        vehicle_told_health(v, health);
}

void local_vehicle_velocity(uint8_t type, float x, float y, float z)
{
    CPlayerPed *p = FindPlayerPed(-1);
    CVehicle *v = p && p->m_nPedFlags.bInVehicle ? p->m_pMyVehicle : NULL;
    if (!v)
        return;
    v->SetIsStatic(false);
    if (type == 0)
        v->SetMoveSpeed(x, y, z);
    else
        v->SetTurnSpeed(x, y, z);
}

// Motosikal bawah air: GTA campak penunggang keluar dalam frame seterusnya (CBike::ProcessBuoyancy). Server yang letak
// pemain balik setiap kali dia jatuh (UIF) = gelung tak habis (log telefon 24 Dis 2026: 47 kali dalam 10 s). Pemain dibiar
// berenang; server nampak dia jalan kaki.
static bool bike_under_water(CVehicle *v)
{
    if (v->GetBaseVehicleType() != VEHICLE_TYPE_BIKE)
        return false;
    const CVector at = v->GetPosition();
    float level = 0.0f;
    return CWaterLevel::GetWaterLevel(at.x, at.y, at.z, &level, true, NULL) && level > at.z;
}

bool put_in_vehicle(uint16_t id, uint8_t seat)
{
    CPlayerPed *p = FindPlayerPed(-1);
    CVehicle *v = vehicle_of(id);
    if (!p || !v || v->m_nHealth <= 0.0f)
        return false;
    if (bike_under_water(v))
    {
        mc_samp_log("vehicle %u is a bike under water: GTA would throw us off at once, we stay out of it", (unsigned)id);
        return false;
    }
    // client lama (PC 0.3.7 / R5): kerusi mesti wujud, treler / gerabak tiada pemandu, kerusi berpenghuni diabaikan
    if (seat > 7 || (seat > 0 && seat > v->m_nMaxPassengers))
        return false;
    if (seat == 0)
    {
        switch (v->GetModelIndex())
        {
        case 435:
        case 450:
        case 584:
        case 590:
        case 591:
        case 606:
        case 607:
        case 608:
        case 610:
        case 611:
            return false;
        default:
            break;
        }
        if (v->pDriver && v->pDriver != p && v->pDriver->m_nPedFlags.bInVehicle && !body_taken_out(v->pDriver, v))
            return false;
    }
    else if (v->pPassengers[seat - 1] && v->pPassengers[seat - 1] != p && !body_taken_out(v->pPassengers[seat - 1], v))
        return false;
    if (p->m_nPedFlags.bInVehicle && p->m_pMyVehicle == v &&
        (seat == 0 ? v->pDriver == p : v->pPassengers[seat - 1] == p))
        return true;  // sudah di situ
    if (p->GetWeapon()->m_eWeaponType == WEAPONTYPE_PARACHUTE)
        p->SetCurrentWeapon(WEAPONTYPE_UNARMED);  // client lama: payung terjun = tangan kosong
    // WARP_CHAR_INTO_CAR / WARP_CHAR_INTO_CAR_AS_PASSENGER (task kenderaan lama dibatal dulu = keluar kereta lama)
    p->GetPedIntelligence()->FlushImmediately(false);
    if (seat == 0)
    {
        CTaskSimpleCarSetPedInAsDriver task(v, NULL);
        task.SetIsWarpingPedIntoCar();
        task.ProcessPed(p);
    }
    else
    {
        const int door = CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(*v, seat - 1);
        CTaskSimpleCarSetPedInAsPassenger task(v, door, NULL);
        task.SetIsWarpingPedIntoCar();
        task.ProcessPed(p);
    }
    if (p->m_nPedFlags.bInVehicle)
        TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();  // client lama CCamera::SetBehindPlayer
    return p->m_nPedFlags.bInVehicle && p->m_pMyVehicle == v;
}

void remove_from_vehicle()
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p || !p->m_nPedFlags.bInVehicle)
        return;
    // client lama ExitCurrentVehicle = TASK_LEAVE_ANY_CAR: task skrip pemain lewat event (GivePedScriptedTask)
    CTask *task = new CTaskComplexLeaveAnyCar(0, true, false);
    CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, task, false);
    p->GetPedIntelligence()->AddEvent(e, false);
}

bool local_vehicle(LocalVehicle &s)
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p)
        return false;
    s = LocalVehicle();
    CPedIntelligence *in = p->GetPedIntelligence();
    CTask *enter = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
    if (!enter)
    {
        enter = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER);
        s.enter_passenger = enter != NULL;
    }
    if (enter)
    {
        s.entering = true;
        s.enter_id = vehicle_id_of(((CTaskComplexEnterCar *)enter)->GetTargetVehicle());
    }
    s.exiting = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR) != NULL;
    CVehicle *v = p->m_nPedFlags.bInVehicle ? p->m_pMyVehicle : NULL;
    if (v)
    {
        s.in_vehicle = true;
        s.id = vehicle_id_of(v);
        s.driver = v->pDriver == p;
        if (!s.driver)
            for (int i = 0; i < 8; ++i)
                if (v->pPassengers[i] == p)
                    s.seat = (uint8_t)(i + 1);
    }
    return true;
}

// Butang tembak kiri / kanan di skrin = pandang + tembak. Gamepad: butang yang sama (L2 / R2) memandang sahaja
static bool shoots_sideways()
{
    return CHID::GetInputType() == HID_INPUT_TYPE_TOUCH && (CTouchInterface::IsTouched(CTouchInterface::WIDGET_VEHICLE_SHOOT_LEFT, NULL, 0) ||
                                                            CTouchInterface::IsTouched(CTouchInterface::WIDGET_VEHICLE_SHOOT_RIGHT, NULL, 0));
}

// Butang tayar telefon. Kenderaan bergerak: brek tangan. Berhenti: GTA mudah alih pecut + brek serentak (tayar berpusing di tempat) TANPA
// brek tangan. Kalau kekunci brek tangan terus dihantar, tayar tu terkunci di skrin semua orang, client PC pun; jadi ia dihantar sekejap
// sahaja, supaya skrip server tetap nampak butang tu ditekan
static bool tyre_button_key(bool both_pedals)
{
    constexpr uint32 PressShown = 150;
    static uint32 Since;
    if (!CTouchInterface::IsTouched(CTouchInterface::WIDGET_HANDBRAKE, NULL, 0))
    {
        Since = 0;
        return false;
    }
    const uint32 now = CTimer::GetTimeInMilliseconds();
    if (!Since)
        Since = now ? now : 1;
    return !both_pedals || now - Since < PressShown;
}

// Telefon dan gamepad: kekunci pemandu dikira dari butang GTA dan apa yang kenderaan sedang buat
static void touch_keys(CVehicle *v, CPad *pad, InCar &d)
{
    // Kekunci dari pad GTA (semua mod kawalan telefon: butang, condong, hibrid), bukan pedal: GTA tukar pedal ikut arah
    // gerak (kereta mengundur + pecut = pedal brek) dan helikopter / kapal terbang tak guna pedal gas langsung.
    if (pad->GetAccelerate() > PedalPressed)
        d.keys |= KeyAccelerate;
    if (pad->GetBrake() > PedalPressed)
        d.keys |= KeyBrake;
    // GTA tarik brek tangan sendiri masa butang keluar ditekan: itu bukan kekunci pemain
    if (tyre_button_key((d.keys & KeyAccelerate) && (d.keys & KeyBrake)) ||
        (v->m_nVehicleFlags.bIsHandbrakeOn && !CTouchInterface::IsTouched(CTouchInterface::WIDGET_ENTER_CAR, NULL, 0)))
        d.keys |= KeyHandbrake;
    // butang dibaca tanpa paksa nampak (bingkai 0)
    if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_HORN, NULL, 0))
        d.keys |= KeyHorn;
    if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_CAR_SHOOT, NULL, 0) || shoots_sideways())
        d.keys |= KeyFire;
    // S9i: butang nitro telefon (CPad::GetNitroFired) = KEY_FIRE macam pad PC (GTA PC: nitro = butang tembak)
    if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_NITRO, NULL, 0))
        d.keys |= KeyFire;
    // S9d: drive-by pemandu = pandang kiri / kanan + FIRE macam pad PC (client R5 CPed::GetKeys dalam kenderaan:
    // LeftShoulder2 = KEY_LOOK_LEFT, RightShoulder2 = KEY_LOOK_RIGHT). Telefon: butang tembak kiri / kanan GTA = pandang
    // + tembak serentak; kamera GTA yang memandang ke sisi (CVehicle::DoDriveByShootings) pun dikira.
    const CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
    if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_VEHICLE_SHOOT_LEFT, NULL, 0) || cam.LookingLeft)
        d.keys |= KeyLookLeft;
    if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_VEHICLE_SHOOT_RIGHT, NULL, 0) || cam.LookingRight)
        d.keys |= KeyLookRight;
    if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_ENTER_CAR, NULL, 0))
        d.keys |= KeyEnterExit;
    d.keys |= vehicle_weapon_local_keys(v);  // S9g: senjata kenderaan udara (masa tembakan GTA -> kekunci pad PC)
    d.keys |= turret_local_keys(v);          // S9h: meriam Rhino / pancutan air bomba + SWAT (KEY_FIRE)
    d.keys |= hydraulics_local_keys(v);      // S9j: butang hidraulik = KEY_ANALOG_* (numpad PC)
    d.keys |= moving_part_local_keys(v);     // garpu forklift, bilah jentolak ... = KEY_ANALOG_UP / DOWN
    d.keys |= engine_local_keys(v);          // enjin mati: butang sebenar tetap dihantar; suis asap Stuntplane
    d.keys |= bmx_local_keys(v);             // lompat basikal = KEY_ACTION
    gamepad_keys(d.keys, d.weapon);
}

// client lama SendInCarFullSyncData: kuaternion matriks kenderaan, kedudukan, laju, nyawa, siren, gear, condong
bool local_incar(InCar &d)
{
    CPlayerPed *p = FindPlayerPed(-1);
    CVehicle *v = p && p->m_nPedFlags.bInVehicle ? p->m_pMyVehicle : NULL;
    if (!v || v->pDriver != p)
        return false;
    d = InCar();
    quat_from_matrix(v->GetMatrix(), d.qw, d.qx, d.qy, d.qz);
    const CVector &pos = v->GetPosition();
    d.x = pos.x;
    d.y = pos.y;
    d.z = pos.z;
    d.vx = v->m_vecMoveSpeed.x;
    d.vy = v->m_vecMoveSpeed.y;
    d.vz = v->m_vecMoveSpeed.z;
    d.car_health = vehicle_reported_health(v);
    d.health = byte_of(p->m_nHealth);
    d.armour = byte_of(p->m_nArmour);
    d.weapon = (uint8_t)(p->GetWeapon()->m_eWeaponType & 0x3F);
    CPad *pad = CPad::GetPad(0);
    d.lr = (uint16_t)pad->GetSteeringLeftRight();
    d.ud = (uint16_t)pad->GetSteeringUpDown();
    if (!keyboard_sync(p, d))
        touch_keys(v, pad, d);
    d.siren = v->m_nVehicleFlags.bSirenOrAlarm ? 1 : 0;
    if (v->GetVehicleType() == VEHICLE_TYPE_PLANE)
        d.landing_gear = ((CPlane *)v)->m_fLGearAngle != 0.0f ? 1 : 0;  // R5: 1 = roda naik
    if (is_train(v))
    {
        // S8e: laju landasan mentah (arah ikut bDirection keretapi) macam client R5 GetTrainSpeed, lokomotif + trem sahaja
        if (train_engine_model(v->GetModelIndex()))
            d.lean = ((CTrain *)v)->LinearSpeed;
    }
    else if (v->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
        // condong MOTOR (radian), medan yang PC hantar (CRideAnimData LeanAngle) + client lama GetBikeLean (+0x838 arm64).
        // Bukan m_fAnimLeanLeft (condong badan penunggang, -1..1): PC nampak motor kita rebah masa belok
        d.lean = v->GetRideAnimData()->m_fLeanAngle;
    else if (v->GetModelIndex() == MODEL_HYDRA)
    {
        // S9i: muncung Hydra = u32 (sekarang | sebelum << 16) dalam medan lean, bit disalin (R5 GetHydraThrusters)
        const CAutomobile *a = (const CAutomobile *)v;
        const uint32 raw = (uint32)a->m_nSuspensionHydraulics | ((uint32)a->m_nOldSuspensionHydraulics << 16);
        memcpy(&d.lean, &raw, sizeof(d.lean));
    }
    else
        d.lean = turret_lean(v) + vehicle_state_lean(v);
    return true;
}

bool local_passenger(Passenger &d)
{
    CPlayerPed *p = FindPlayerPed(-1);
    CVehicle *v = p && p->m_nPedFlags.bInVehicle ? p->m_pMyVehicle : NULL;
    if (!v || v->pDriver == p)
        return false;
    d = Passenger();
    const CVector &pos = p->GetPosition();
    d.x = pos.x;
    d.y = pos.y;
    d.z = pos.z;
    d.health = byte_of(p->m_nHealth);
    d.armour = byte_of(p->m_nArmour);
    d.weapon = (uint8_t)(p->GetWeapon()->m_eWeaponType & 0x3F);
    if (keyboard_sync(p, d))
        return true;
    if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_ENTER_CAR, NULL, 0))
        d.keys |= KeyEnterExit;
    // S8d: tembak drive-by (butang tembak / tembak kenderaan kiri-kanan GTA), dibaca tanpa paksa nampak (bingkai 0)
    if (shoot_button() || shoots_sideways())
        d.keys |= KeyFire;
    gamepad_keys(d.keys, d.weapon);
    return true;
}

// S8d drive-by penumpang pemain sendiri (client lama StartPassengerDriveByMode: TASK_DRIVE_BY -1 -1 (0, 0, 0) 300 8 1
// 100 lewat GivePedScriptedTask = CEventScriptCommand utama; pemain: sasaran ikut kamera + butang tembak GTA)
bool local_driveby()
{
    CPlayerPed *p = FindPlayerPed(-1);
    return p && p->m_nPedFlags.bInVehicle &&
           p->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY) != NULL;
}

bool local_driveby_armed()
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p)
        return false;
    const CWeapon *w = p->GetWeapon();
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(w->m_eWeaponType, p->GetWeaponSkill());
    return wi && wi->GetWeaponFireType() == FIRETYPE_INSTANT_HIT && w->m_nAmmoTotal > 0;
}

bool local_driveby_start()
{
    CPlayerPed *p = FindPlayerPed(-1);
    CVehicle *v = p && p->m_nPedFlags.bInVehicle ? p->m_pMyVehicle : NULL;
    // sedang turun: task itu dihentikan sebaik dia di luar, dan senjatanya kekal terangkat
    if (!v || v->pDriver == p || !v->CanPedLeanOut(p) || p->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR))
        return false;
    if (local_driveby())
        return true;
    const CVector none(0.0f, 0.0f, 0.0f);
    CTaskSimpleGangDriveBy *task = new CTaskSimpleGangDriveBy(NULL, &none, 300.0f, 100, 8, true);
    task->SetFromScriptCommand(true);
    CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, task, false);
    p->GetPedIntelligence()->AddEvent(e, false);
    return true;
}

void local_driveby_stop()
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p)
        return;
    if (CTask *t = p->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY))
        t->MakeAbortable(p, CTask::ABORT_PRIORITY_IMMEDIATE, NULL);
}

// CTaskSimpleGangDriveBy tinggalkan pemain dalam bidik bebas (skrip misi GTA yang memadamkannya). Kalau server keluarkan dia dari
// kenderaan masa tu, dia terus membidik di atas kaki: tak boleh berlari atau naik kenderaan
void local_driveby_ended()
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p || !p->GetPlayerData())
        return;
    own_aim_end(p);
    if (CPlayerInfo *info = p->GetPlayerInfoForThisPlayerPed())
        info->bCanDoDriveBy = true;
}

// ---- S8e keretapi

// client R5 CVehicle::CVehicle cabang gerabak: m_pGameVehicle = *(g_vehicleTrainCursor + 0x5d4) = CTrain
// pLinkedToBackward bahagian sebelumnya
bool train_carriage(uint16_t ahead, uint16_t carriage)
{
    CVehicle *a = vehicle_of(ahead);
    if (!is_train(a) || carriage == 0 || carriage >= Slots)
        return false;
    CTrain *c = ((CTrain *)a)->pLinkedToBackward;
    if (!c)
        return false;
    Handles[carriage] = CPools::GetVehiclePool().GetIndex(c);
    return true;
}

void train_camera(uint16_t id)
{
    CVehicle *v = vehicle_of(id);
    if (!is_train(v))
        return;
    // POINT_CAMERA_AT_CAR (0x158) mod 3 potong: kamera skrip ikut belakang keretapi. Tanpa ni CCamera pasang
    // m_bObbeCinematicCarCamOn bila kenderaan pemain keretapi (kamera tetap tepi landasan).
    TheCamera.TakeControl(v, CCam::MODE_BEHINDCAR, CCamera::TRANS_JUMP_CUT, SCRIPT_CAM_CONTROL);
}

bool local_train_exit()
{
    CPlayerPed *p = FindPlayerPed(-1);
    CVehicle *v = p && p->m_nPedFlags.bInVehicle ? p->m_pMyVehicle : NULL;
    if (!is_train(v))
        return false;
    // WARP_CHAR_FROM_CAR_TO_COORD (tanpa ClearSpaceForMissionEntity: ped / kenderaan pemain lain tak dibuang): task
    // dalam kenderaan dibatal = ped keluar, z + jarak tengah ke tapak model, Teleport
    const CVector pos = v->GetPosition();
    p->GetPedIntelligence()->FlushImmediately(true);
    p->Teleport(CVector(pos.x + 2.5f, pos.y + 2.5f, pos.z + p->GetDistanceFromCentreOfMassToBaseOfModel()), false);
    return true;
}

// S9k A7 R5 CRemotePlayer::StateChange "Car Jacked": RemoveFromVehicleAndPutAt(kedudukan sendiri + 1 m) = arahan skrip
// WARP_CHAR_FROM_CAR_TO_COORD: task dalam kenderaan dibatal serta-merta (FlushImmediately: CTaskSimpleCarSetPedOut,
// tanpa task keluar = tiada RPC 154 macam SA-MP), Teleport
bool local_jacked()
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p || !p->m_nPedFlags.bInVehicle || !p->m_pMyVehicle)
        return false;
    const CVector pos = p->GetPosition();
    p->GetPedIntelligence()->FlushImmediately(true);
    p->Teleport(CVector(pos.x, pos.y, pos.z + 1.0f), false);
    return !p->m_nPedFlags.bInVehicle;
}
}  // namespace game
}  // namespace mcsamp
