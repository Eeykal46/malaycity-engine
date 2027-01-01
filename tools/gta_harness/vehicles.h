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
#include <utility>
#include <vector>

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
#ifndef HARNESS_REAL_DAMAGE  // two_phones: bampar, pintu dan panel GTA sebenar, yang nampak dicatat (two_phones_looks.h)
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
#endif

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

static bool RoundBodies;  // ujian yang memandu laju atau terbalik: badan dengan bebola juga (di bawah)
// badan kereta: kotak (dilanggar benda lain) + bebola (yang GTA guna untuk badan ni melanggar jalan, dinding dan kereta lain).
// Tanpa bebola kereta yang terbalik jatuh tembus lantai
static CColModel *body_model(const CVector &lo, const CVector &hi, const std::vector<std::pair<CVector, float>> &balls)
{
    CColModel *m = new CColModel();
    m->SetBoundBoxMin(lo);
    m->SetBoundBoxMax(hi);
    m->SetBoundOffset(0.5f * (lo + hi));
    m->SetBoundRadius(0.5f * (hi - lo).Magnitude());
    m->AllocateData((int)balls.size(), 1, 0, 0, 0, false);
    CCollisionData *d = m->GetCollisionData();
    d->m_nNoOfSpheres = (int)balls.size();
    d->m_nNoOfBoxes = 1;
    d->m_pBoxArray[0].Set(lo, hi, 0, 0, 255);
    for (size_t i = 0; i < balls.size(); ++i)
        d->m_pSphereArray[i].Set(balls[i].second, balls[i].first, 0, 0, 255);
    return m;
}
static CColModel *vehicle_body()
{
    std::vector<std::pair<CVector, float>> balls;
    for (int i = 0; i < 12; ++i)
        balls.push_back({CVector(i & 1 ? 0.5f : -0.5f, i < 8 ? -2.0f + 1.333f * (i / 2) : i < 10 ? -0.6f : 0.6f, i < 8 ? 0.0f : 0.3f), 0.5f});
    return body_model(CVector(-1.0f, -2.5f, -0.5f), CVector(1.0f, 2.5f, 0.8f), balls);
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
    mi->SetColModel(RoundBodies ? vehicle_body() : box_model(CVector(-1.0f, -2.5f, -0.5f), CVector(1.0f, 2.5f, 0.8f)), false);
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

// Infernus dengan angka kendalian macam game (4 roda pacuan, ~230 km/j): memandu laju, brek dan selekoh yang sebenar
static void fast_infernus()
{
    tHandlingData *h = handling(MODEL_INFERNUS, VEHICLE_TYPE_CAR, VT_INFERNUS, 1400.0f, 2725.0f);
    h->fMass = 1400.0f;
    h->fTurnMass = 2725.0f;
    h->fDragCoeff = 1.5f;
    h->CentreOfMass = CVector(0.0f, 0.0f, -0.25f);
    h->fTractionMultiplier = 0.7f;
    h->fTractionLoss = 0.8f;
    h->fTractionBias = 0.5f;
    h->Transmission.m_nDriveType = '4';
    h->Transmission.m_nNumberOfGears = 5;
    h->Transmission.m_fMaxVelocity = 240.0f;
    h->Transmission.m_fEngineAcceleration = 12.0f;
    h->Transmission.m_fEngineInertia = 10.0f;
    h->fBrakeDeceleration = 11.0f;
    h->fBrakeBias = 0.51f;
    h->fSteeringLock = 30.0f;
    h->fSuspensionForce = 1.2f;
    h->fSuspensionDamping = 0.19f;
    h->fSuspensionUpperLimit = 0.25f;
    h->fSuspensionLowerLimit = -0.1f;
    h->fCollisionDamageMultiplier = 0.5f;
    mod_HandlingManager.ConvertDataToGameUnits(h);
}

// NRG-500 atau BMX dengan angka kendalian macam game (sama dengan sync_check.cpp) dan badan selebar motosikal: rebah, membelok, mengayuh
static void game_bike(bool bmx)
{
    const int model = bmx ? MODEL_BMX : MODEL_NRG500;
    const tVehicleType id = bmx ? VT_BMX : VT_NRG500;
    tHandlingData *h = handling(model, bmx ? VEHICLE_TYPE_BMX : VEHICLE_TYPE_BIKE, id, bmx ? 100.0f : 400.0f, bmx ? 39.0f : 200.0f);
    h->fMass = bmx ? 100.0f : 400.0f;
    h->fTurnMass = bmx ? 39.0f : 200.0f;
    h->fDragCoeff = bmx ? 7.0f : 4.0f;
    h->CentreOfMass = CVector(0.0f, bmx ? 0.05f : 0.08f, -0.09f);
    h->fTractionMultiplier = bmx ? 1.6f : 1.8f;
    h->fTractionLoss = 0.9f;
    h->fTractionBias = 0.48f;
    h->Transmission.m_nDriveType = 'R';
    h->Transmission.m_nNumberOfGears = 5;
    h->Transmission.m_fMaxVelocity = bmx ? 120.0f : 190.0f;
    h->Transmission.m_fEngineAcceleration = bmx ? 7.2f : 24.0f;
    h->Transmission.m_fEngineInertia = 5.0f;
    h->fBrakeDeceleration = bmx ? 19.0f : 15.0f;
    h->fBrakeBias = 0.5f;
    h->fSteeringLock = 35.0f;
    h->fSuspensionForce = bmx ? 0.80f : 0.85f;
    h->fSuspensionDamping = 0.15f;
    h->fSuspensionUpperLimit = bmx ? 0.20f : 0.15f;
    h->fSuspensionLowerLimit = bmx ? -0.10f : -0.16f;
    h->fSuspensionBias = 0.5f;
    h->fSuspensionAntiDive = 0.0f;
    h->fCollisionDamageMultiplier = 0.5f;
    mod_HandlingManager.ConvertDataToGameUnits(h);
    CModelInfo::GetModelInfo(model)->SetColModel(
        body_model(CVector(-0.25f, -1.0f, -0.35f), CVector(0.25f, 1.0f, 0.5f),
                   {{CVector(0.0f, 0.7f, -0.05f), 0.25f}, {CVector(0.0f, 0.0f, -0.05f), 0.25f}, {CVector(0.0f, -0.7f, -0.05f), 0.25f}, {CVector(0.0f, 0.0f, 0.25f), 0.25f}}),
        false);
    tBikeHandlingData *b = mod_HandlingManager.GetBikePointer(id);
    memset((void *)b, 0, sizeof(*b));
    b->nVehicleID = id;
    b->fLeanFwdCOMMult = bmx ? 0.35f : 0.25f, b->fLeanFwdForceMult = bmx ? 0.50f : 0.10f;
    b->fLeanBakCOMMult = 0.30f, b->fLeanBakForceMult = bmx ? 0.09f : 0.10f;
    b->fMaxBankAngle = bmx ? 48.0f : 55.0f, b->fFullAnimAngle = bmx ? 43.0f : 38.0f;
    b->fDesLeanReturnFrac = bmx ? 0.92f : 0.95f, b->fSpeedSteerFrac = 0.60f, b->fSlippySpeedSteerMult = bmx ? 1.0f : 0.5f;
    b->fNoRiderCOMz = 0.1f, b->fWheelieBalancePoint = bmx ? 45.0f : 30.0f, b->fStoppieBalancePoint = -35.0f;
    b->fWheelieSteerMult = bmx ? -0.007f : -0.012f, b->fRearBalanceMult = bmx ? 1.0f : 0.7f, b->fFrontBalanceMult = bmx ? 0.5f : 0.6f;
    mod_HandlingManager.ConvertBikeDataToGameUnits(b);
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
