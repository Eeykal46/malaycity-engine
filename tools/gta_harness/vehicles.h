// C++, tools/gta_harness/vehicles.h, Linux x86_64. Kenderaan GTA SEBENAR tanpa fail data game (model = kotak, rangka =
// bingkai kosong, tiada bunyi), dikongsi oleh vehicle_check dan enter_check. handling() daftar satu model dengan angka
// kendalian buatan, spawn() cipta lewat jambatan (vehicle_create), driver() = pemain lain yang duduk di kerusi pemandu.
// Fail yang guna: #define protected public + private public dahulu, people.h, dan <ujian>.real sama dengan actor_check.real.
// HARNESS_OWN_WHEELS: ujian takrif kedudukan roda kereta sendiri (GetWheelPosn).
#pragma once
#include "tools/gta_harness/people.h"

#include "source/samp/core/game.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "Code/Audio/AEVehicleAudioEntity.h"
#include "Code/Core/ModelIds.h"
#include "Code/Core/SurfaceTable.h"
#include "Code/ModelInfo/VehicleModelInfo.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Bike.h"
#include "Code/Vehicles/Bmx.h"
#include "Code/Vehicles/Boat.h"
#include "Code/Vehicles/Heli.h"
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Vehicles/VehicleAnimGroupData.h"
#include "Code/Vehicles/handlingMgr.h"
#include "Code/Weapons/explosion.h"

#include <malloc.h>
#include <initializer_list>

namespace game = mcsamp::game;

// ---- kenderaan tanpa fail data: bingkai kosong, tiada bunyi
void CVehicle::SetModelIndex(uint32 index)
{
    SetModelIndexNoCreate(index);
    m_pRwObject = (RwObject *)new_clump();
    m_nMaxPassengers = 3;
}

static long FrameBytes;  // bingkai palsu tak pernah dipulangkan (ujian ingatan tolak yang ni)
static RwFrame *new_frame()
{
    RwFrame *f = (RwFrame *)calloc(1, sizeof(RwFrame));
    FrameBytes += (long)malloc_usable_size(f) + 8;
    f->modelling.right.x = f->modelling.up.y = f->modelling.at.z = 1.0f;
    f->ltm = f->modelling;
    rwLinkListInitialize(&f->objectList);
    return f;
}

RwObject *GetFirstObject(RwFrame *)  // setiap bingkai ada satu atomik
{
    static RwObject atomic;
    return &atomic;
}

void CAutomobile::SetupModelNodes()
{
    for (RwFrame *&f : m_aCarNodes)
        f = new_frame();
    if (GetModelIndex() == MODEL_LINERUN)
        m_aCarNodes[CAR_MISC_A] = NULL;  // penyambung treler: bingkai palsu sentiasa di 0, 0, 0, jadi guna belakang kotak lori
}

static void frame_at(RwFrame *f, float y, float z)
{
    f->modelling.pos.y = f->ltm.pos.y = y;
    f->modelling.pos.z = f->ltm.pos.z = z;
}

void CBike::SetupModelNodes()
{
    for (RwFrame *&f : m_aBikeNodes)
        f = new_frame();
    // GTA letak garis suspensi motosikal dari bingkai roda model (kereta: GetWheelPosn): saiz NRG-500
    frame_at(m_aBikeNodes[BIKE_WHEEL_F], 0.72f, -0.28f);
    frame_at(m_aBikeNodes[BIKE_WHEEL_R], -0.68f, -0.28f);
    frame_at(m_aBikeNodes[BIKE_FORKS], 0.55f, 0.15f);
    frame_at(m_aBikeNodes[BIKE_SWINGARM], -0.2f, -0.2f);
}

void CBoat::SetupModelNodes()
{
    for (RwFrame *&f : m_aBoatNodes)
        f = new_frame();
}

#ifndef HARNESS_OWN_WHEELS
void CVehicleModelInfo::GetWheelPosn(int32 i, CVector &posn, bool)
{
    posn = CVector(i < 2 ? -0.9f : 0.9f, i == 0 || i == 2 ? 1.6f : -1.6f, -0.3f);
}
#endif

void CBike::ProcessRiderAnims(CPed *, CVehicle *, CRideAnimData *, tBikeHandlingData *, int16)  // tiada tulang
{
}

void CPed::SetPedPositionInCar()  // model ujian tiada kedudukan kerusi
{
    SetPosition(m_pMyVehicle->GetPosition());
}

void CVehicleModelInfo::ChooseVehicleColour(uint8 &a, uint8 &b, uint8 &c, uint8 &d, int32)
{
    a = b = c = d = 0;
}

void CAEVehicleAudioEntity::Initialise(CEntity *)
{
}
void CAEVehicleAudioEntity::Terminate()
{
}
void CAEVehicleAudioEntity::Service()
{
}
void CAEVehicleAudioEntity::AddAudioEvent(tAudioEvent, float)
{
}
void CAEVehicleAudioEntity::AddAudioEvent(tAudioEvent, CEntity *)
{
}

// ---- letupan dikira sahaja (HARNESS_REAL_EXPLOSIONS: letupan GTA sebenar)
#ifndef HARNESS_REAL_EXPLOSIONS
static int Explosions;
bool CExplosion::AddExplosion(CEntity *, CEntity *, eExplosionType, CVector, uint32, bool8, float, bool8)
{
    ++Explosions;
    return true;
}
#endif
CPhysical *CAutomobile::SpawnFlyingComponent(int32, uint32)
{
    return NULL;
}
void CAutomobile::SetBumperDamage(ePanels, bool)  // tiada model rosak
{
}
void CAutomobile::SetDoorDamage(eDoors, bool)
{
}

float SurfaceInfos_c::GetAdhesiveLimit(CColPoint &)  // data/surface.dat tiada: jalan tar kering
{
    return 1.0f;
}

static void start_vehicles()  // selepas start_game
{
    Own->SetModelIndex(0);  // klump: task pemain main animasi bila masuk kenderaan
    CVehicleModelInfo::CVehicleStructure::m_pInfoPool =
        new CPool<CVehicleModelInfo::CVehicleStructure, CVehicleModelInfo::CVehicleStructure>(64, "VehicleStruct");
}

static tHandlingData *handling(int model, VehicleType type, tVehicleType id, float mass, float turn_mass)
{
    CVehicleModelInfo *mi = CModelInfo::AddVehicleModel(model);
    CStreaming::ms_aInfoForModel[model].SetStatus(STRINFO_LOADED);
    mi->SetVehicleClass(type);
    mi->SetHandlingId(id);
    mi->m_wheelScale = mi->m_wheelScaleRear = 0.7f;
    mi->m_numDoors = 4;
    mi->m_pStructure = new CVehicleModelInfo::CVehicleStructure();  // semua kedudukan 0 = titik lalai GTA
    mi->SetColModel(box_model(CVector(-1.0f, -2.5f, -0.5f), CVector(1.0f, 2.5f, 0.8f)), false);
    tHandlingData *h = mod_HandlingManager.GetPointer(id);
    memset((void *)h, 0, sizeof(*h));
    h->nVehicleID = id;
    h->fMass = mass;
    h->fTurnMass = turn_mass;
    h->fDragCoeff = 2.0f;
    h->nPercentSubmerged = 75;
    h->fTractionMultiplier = 0.65f;
    h->Transmission.m_nDriveType = 'R';
    h->Transmission.m_nEngineType = 'P';
    h->Transmission.m_nNumberOfGears = 5;
    h->Transmission.m_fEngineAcceleration = 10.0f;
    h->Transmission.m_fEngineInertia = 10.0f;
    h->Transmission.m_fMaxVelocity = 160.0f;
    h->fBrakeDeceleration = 7.0f;
    h->fBrakeBias = h->fTractionBias = h->fSuspensionBias = 0.5f;
    h->fSteeringLock = 35.0f;
    h->fTractionLoss = 0.8f;
    h->fSuspensionForce = 1.0f;
    h->fSuspensionDamping = 0.1f;
    h->fSuspensionUpperLimit = 0.35f;
    h->fSuspensionLowerLimit = -0.15f;
    h->fCollisionDamageMultiplier = 0.5f;
    mod_HandlingManager.ConvertDataToGameUnits(h);
    if (type == VEHICLE_TYPE_BOAT)
    {
        tBoatHandlingData *b = mod_HandlingManager.GetBoatPointer(id);
        memset((void *)b, 0, sizeof(*b));
        b->nVehicleID = id;
        b->fAquaplaneForce = 6.5f;
        b->fAquaplaneLimit = 0.5f;
        b->vecMoveResistance = CVector(0.8f, 0.998f, 0.999f);
        b->vecTurnResistance = CVector(0.85f, 0.98f, 0.96f);
    }
    if (id >= VT_SEAPLANE)
    {
        tFlyingHandlingData *f = mod_HandlingManager.GetFlyingPointer(id);
        memset((void *)f, 0, sizeof(*f));
        f->nVehicleID = id;
        f->fThrust = 0.6f;
        f->fThrustFallOff = 0.85f;
        f->fGearUpResMult = 0.2f;
        f->fGearDownLiftMult = 1.0f;
        f->fMoveRes = 1.0f;
        f->vecTurnRes = CVector(0.998f, 0.995f, 0.998f);
        f->vecSpeedRes = CVector(10.0f, 10.0f, 10.0f);
    }
    return h;
}

// kerusi dan pintu untuk ujian orang masuk / keluar (data/animgrp.dat + titik model tiada): pintu 0.8 m dari kerusi
static void seats(std::initializer_list<int> models)
{
    const float never[] = {99999.0f, 99999.0f, 99999.0f, 99999.0f, 99999.0f}, from[] = {0.2f, 0.2f, 0.2f, 0.2f}, to[] = {0.6f, 0.6f, 0.6f, 0.6f};
    for (CVehicleAnimGroup &g : CVehicleAnimGroupData::m_vehicleAnimGroups)
    {
        g.Set(ANIM_VEH_STD, ANIM_VEH_STD, 0, 0, never, from, to);
        float sideways = 0.8f;  // setiap satu lain: dua yang sama saling batal = tempat keluar tepat di kerusi
        for (CVector &o : g.m_offsets)
        {
            o = CVector(sideways, 0.0f, 0.0f);
            sideways += 0.05f;
        }
    }
    for (int model : models)
    {
        CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(model);
        mi->m_pStructure->m_positions[VEHICLE_FRONTSEAT_POSN] = CVector(0.45f, 0.2f, 0.1f);
        mi->m_pStructure->m_positions[VEHICLE_BACKSEAT_POSN] = CVector(0.45f, -0.7f, 0.1f);
    }
}

static CVehicle *spawn(uint16_t id, int model, float x, float y, float z)
{
    game::VehicleSpawn s;
    s.id = id;
    s.model = model;
    s.x = x;
    s.y = y;
    s.z = z;
    s.health = 1000.0f;
    return game::vehicle_create(s) ? game::vehicle_of(id) : NULL;
}

// ---- pemain lain
static CPed *driver(uint16_t id, uint16_t vehicle, float x, float y, float z)
{
    if (!game::remote_ped_of(id))
    {
        mcsamp::RemoteInfo r;
        r.id = id;
        r.skin = 7;
        r.x = x;
        r.y = y;
        r.z = z;
        r.color = 0xFFFFFFFF;
        game::remote_create(r);
    }
    game::remote_put_in_vehicle(id, vehicle, 0);
    return game::remote_ped_of(id);
}
