// C++, mc/samp/game_mobile/special_gta.cpp, semua platform mobile (source GTA 2.10)
// S5b jambatan game (mc/samp/core/game.h, bahagian special action): kerja GTA untuk special action pemain sendiri dan
// ped pemain lain. Panggil GTA ikut nama, tiada hook. Badan opcode yang client SA-MP lama / R5 guna lewat ScriptCommand
// dipanggil terus: 0729 TASK_USE_MOBILE_PHONE (CTaskComplexUseMobilePhone), 05C4 TASK_HANDS_UP (-2 = 999999 ms),
// 07A7 TASK_JETPACK / CCheat::JetpackCheat (CTaskSimpleJetPack), 0107 CREATE_OBJECT + 070A TASK_PICK_UP_OBJECT
// (botol / rokok di tangan: CTaskSimpleHoldEntity tulang 6, orientasi 16), 0669 CREATE_FX_SYSTEM_ON_CHAR_WITH_DIRECTION
// "PETROLCAN" + 064C PLAY_FX_SYSTEM / 0650 KILL_FX_SYSTEM (kencing), 0108 DELETE_OBJECT. Gari: tangan ke belakang dengan
// putaran tulang lengan (nilai client R5, disimpan dalam client Android lama) lewat pintu #27; jetpack pemain lain
// dilukis lewat pintu #28 (GTA cuma lukis jetpack CPlayerPed).
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimBlendClumpData.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Core/KeyGen.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Effects/fx.h"
#include "Code/Effects/fxManager.h"
#include "Code/Effects/fxSystem.h"
#include "Code/Event/Events.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/PedModelInfo.h"
#include "Code/Objects/CutsceneObject.h"
#include "Code/Objects/Object.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PedType.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Task/TaskAnims.h"
#include "Code/Task/TaskBasic.h"
#include "Code/Task/TaskJumpFall.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskSecondary.h"
#include "Code/Task/TaskTypes.h"

#include <chrono>
#include <cmath>
#include <cstring>

// RpAnimBlendClump.cpp (GTA): diisytihar dalam AnimBlendClumpData.h sebagai friend sahaja
CAnimBlendAssociation *RpAnimBlendClumpGetMainAssociation(RpClump *pClump, CAnimBlendAssociation **pp2ndAnim,
                                                          float *pBlendVal2nd);

namespace
{
using namespace mcsamp::game;

constexpr int Slots = 1004;
constexpr uint32 DropLife = 3000;  // ms: botol / rokok yang dibuang jatuh dulu, kemudian dipadam

// Objek di tangan (client lama GiveStuff, R5 sama): model + kedudukan dalam tangan kanan
struct StuffModel
{
    uint8_t action;
    int32 model;
    float x, y, z;
};
const StuffModel StuffModels[] = {
    {special::Beer, 1543, 0.05f, 0.03f, -0.3f},    // CJ_BEER_B_2
    {special::Wine, 1486, 0.05f, 0.03f, -0.05f},   // DYN_BEER_1
    {special::Sprunk, 1546, 0.04f, 0.1f, -0.02f},  // CJ_PINT_GLASS
    {special::Cigar, 1485, 0.0f, 0.0f, 0.0f},      // CJ_CIGGY
};

// Keadaan special action satu ped (jambatan): objek di tangan, kesan kencing, gari, angkat barang
struct SpecialPed
{
    int32 object = -1;  // indeks kolam objek botol / rokok
    uint8_t stuff = 0;
    FxSystem_c *piss = NULL;
    bool cuffed = false, carry = false;
    bool jetpack = false;  // pemain lain: dikira dalam RemoteJetpacks (pintu #28)
};
SpecialPed Local;
SpecialPed Remote[Slots];

struct Dropped
{
    int32 object = -1;
    uint32 at = 0;
};
Dropped DroppedList[16];

// pintu #27 / #28: senarai ped bergari dan bilangan jetpack pemain lain (pintu pulang terus bila kosong)
CPed *CuffedPeds[16];
int RemoteJetpacks;
bool Restricted;  // had pemain sendiri (pecut / lompat) sedang dipakai

uint32 now_ms()
{
    return (uint32)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

CPed *ped_of(int32_t who)
{
    if (who == LocalPed)
        return FindPlayerPed(-1);
    return who >= 0 && who < Slots ? remote_ped_of((uint16_t)who) : NULL;
}

SpecialPed *state_of(int32_t who)
{
    if (who == LocalPed)
        return &Local;
    return who >= 0 && who < Slots ? &Remote[who] : NULL;
}

CObject *object_at(int32 index)
{
    return index >= 0 ? CPools::GetObjectPool().GetAt(index) : NULL;
}

void delete_object(CObject *obj)
{
    // 0108 DELETE_OBJECT
    CWorld::Remove(obj);
    CWorld::RemoveReferencesToDeletedObject(obj);
    delete obj;
}

void cuffed_list(CPed *ped, bool on)
{
    for (CPed *&p : CuffedPeds)
        if (p == ped)
            p = NULL;
    if (!on || !ped)
        return;
    for (CPed *&p : CuffedPeds)
        if (!p)
        {
            p = ped;
            return;
        }
}

// task pemain sendiri lewat event skrip (GivePedScriptedTask / CCheat::JetpackCheat), ped pemain lain task utama terus
// (macam task jalan remote_gta.cpp)
void give_task(int32_t who, CPed *ped, CTask *task)
{
    if (who == LocalPed)
    {
        CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, task, false);
        ped->GetPedIntelligence()->AddEvent(e, false);
    }
    else
        ped->GetPedIntelligence()->GetTaskManager()->SetTask(task, CTaskManager::TASK_PRIORITY_PRIMARY, false);
}

CTask *jetpack_task(CPed *ped)
{
    return ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_JETPACK);
}

bool load_model(int32 model)
{
    if (CStreaming::HasModelLoaded(model))
        return true;
    CStreaming::RequestModel(model, STRFLAG_MISSION_REQUIRED | STRFLAG_FORCE_LOAD);
    CTimer::Suspend();
    CStreaming::LoadAllRequestedModels(false);
    CTimer::Resume();
    return CStreaming::HasModelLoaded(model);
}

void drop_stuff(CPed *ped, SpecialPed &s)
{
    CObject *obj = object_at(s.object);
    s.object = -1;
    s.stuff = 0;
    if (!obj)
        return;
    CTaskSimpleHoldEntity *hold = ped ? ped->GetPedIntelligence()->GetTaskHold(false) : NULL;
    if (hold && hold->GetEntityBeingHeld() == obj)
    {
        hold->DropEntity(ped, false);  // botol jatuh dari tangan (R5 DropStuff)
        for (Dropped &d : DroppedList)
            if (d.object < 0)
            {
                d.object = CPools::GetObjectPool().GetIndex(obj);
                d.at = now_ms();
                return;
            }
    }
    delete_object(obj);
}

bool give_stuff(int32_t who, CPed *ped, SpecialPed &s, uint8_t action)
{
    const StuffModel *m = NULL;
    for (const StuffModel &sm : StuffModels)
        if (sm.action == action)
            m = &sm;
    if (!m || ped->m_nPedFlags.bInVehicle)
        return false;
    if (s.stuff)
        drop_stuff(ped, s);
    if (!load_model(m->model))
    {
        mc_samp_log("special action: object model %d could not be loaded", (int)m->model);
        return false;
    }
    if (who == LocalPed)
        ped->SetCurrentWeapon(WEAPONTYPE_UNARMED);  // R5 SetArmedWeapon(0)
    // 0107 CREATE_OBJECT (objek misi: GTA tak buang sendiri) + 070A TASK_PICK_UP_OBJECT tanpa animasi
    CObject *obj = CObject::Create(m->model, false);
    if (!obj)
        return false;
    obj->ObjectCreatedBy = MISSION_OBJECT;
    const CVector pos = ped->GetPosition();
    obj->SetPosition(pos.x, pos.y, pos.z);
    obj->SetOrientation(0.0f, 0.0f, 0.0f);
    obj->UpdateRwMatrix();
    obj->UpdateRwFrame();
    CWorld::Add(obj);
    CVector offset(m->x, m->y, m->z);
    ped->GetPedIntelligence()->AddTaskSecondaryAttack(
        new CTaskSimpleHoldEntity(obj, &offset, 6, 16, ANIM_STD_NUM, ANIM_STD_PED, false));
    s.object = CPools::GetObjectPool().GetIndex(obj);
    s.stuff = action;
    return true;
}

bool holding(CPed *ped, const SpecialPed &s)
{
    CObject *obj = object_at(s.object);
    if (!obj || !ped)
        return false;
    CTaskSimpleHoldEntity *hold = ped->GetPedIntelligence()->GetTaskHold(false);
    return hold && hold->GetEntityBeingHeld() == obj;
}

void stop_piss(SpecialPed &s)
{
    if (s.piss)
        s.piss->Kill();  // 0650 KILL_FX_SYSTEM
    s.piss = NULL;
}

bool start_piss(CPed *ped, SpecialPed &s)
{
    stop_piss(s);
    if (!ped->GetRwObject())
        ped->CreateRwObject();
    RwMatrix *parent = ped->GetRwMatrix();
    if (!parent)
        return false;
    // 0669 CREATE_FX_SYSTEM_ON_CHAR_WITH_DIRECTION "PETROLCAN", ofset (0, 0.58, -0.08) arah (0, 0.01, 0) (client lama)
    RwMatrix mat;
    CVector pos(0.0f, 0.58f, -0.08f), dir(0.0f, 0.01f, 0.0f);
    g_fx.CreateMatFromVec(&mat, &pos, &dir);
    s.piss = g_fxMan.CreateFxSystem((char *)"PETROLCAN", &mat, parent, true);
    if (!s.piss)
        return false;
    s.piss->Play();  // 064C PLAY_FX_SYSTEM
    return true;
}

// Gari (pintu #27): putaran tulang lengan ke belakang. Nilai bahagian x / z kuaternion dari client SA-MP 0.3.7-R5
// (client Android lama ProcessCuffAndCarry, nod 9-13 kiri + 15-18 kanan = tulang di bawah), y kekal dari animasi,
// w dikira semula supaya kuaternion kekal unit (RpHAnim jangka kuaternion unit).
struct CuffBone
{
    int32 tag;
    float x, z;
};
const CuffBone CuffBones[] = {
    {BONETAG_L_CLAVICLE, -0.66828901f, -0.72157103f}, {BONETAG_L_UPPERARM, 0.1f, 0.1f},
    {BONETAG_L_FOREARM, -0.099771999f, 0.29214600f},  {BONETAG_L_HAND, -0.52213401f, -0.44046500f},
    {BONETAG_L_FINGERS, -0.00024400000f, 0.30278999f}, {BONETAG_R_CLAVICLE, 0.64019400f, -0.75476903f},
    {BONETAG_R_UPPERARM, 0.014282000f, 0.11346700f},   {BONETAG_R_FOREARM, 0.12742200f, 0.33031401f},
    {BONETAG_R_HAND, 0.579847f, -0.24247f},
};

void cuff_bones(CPed *ped)
{
    RpClump *clump = (RpClump *)ped->m_pRwObject;
    if (!clump || !RpAnimBlendClumpIsInitialized(clump))
        return;
    for (const CuffBone &b : CuffBones)
    {
        AnimBlendFrameData *f = RpAnimBlendClumpFindBone(clump, (uint32)b.tag);
        if (!f || !f->pStdKeyFrame)
            continue;
        RtQuat &q = f->pStdKeyFrame->q;
        float x = b.x, y = q.imag.y, z = b.z;
        float n = x * x + y * y + z * z;
        if (n > 1.0f)
        {
            const float k = 1.0f / std::sqrt(n);
            x *= k;
            y *= k;
            z *= k;
            n = 1.0f;
        }
        q.imag.x = x;
        q.imag.y = y;
        q.imag.z = z;
        q.real = std::copysign(std::sqrt(1.0f - n), q.real);
    }
}

// pemain sendiri bergari / angkat barang: tak boleh pecut, lompat, tumbuk (SA-MP); bergari: tiada senjata di tangan
void local_restrictions()
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p)
        return;
    CPad *pad = CPad::GetPad(0);
    if (Local.cuffed || Local.carry)
    {
        p->SetDisablePlayerSprint(true);
        pad->bDisablePlayerJump = true;
        if (CTaskSimpleFight *fight = p->GetPedIntelligence()->GetTaskFighting())
            fight->MakeAbortable(p, CTask::ABORT_PRIORITY_URGENT, NULL);
        if (Local.cuffed && p->GetWeapon()->GetWeaponType() != WEAPONTYPE_UNARMED)
            p->SetCurrentWeapon(WEAPONTYPE_UNARMED);
        Restricted = true;
    }
    else if (Restricted)
    {
        p->SetDisablePlayerSprint(false);
        pad->bDisablePlayerJump = false;
        Restricted = false;
    }
}

// Akses medan task animasi bernama (protected) untuk sync 207: kelas terbitan, penunjuk ahli (C++ biasa, bukan hook)
struct NamedAnimView : CTaskSimpleRunNamedAnim
{
    static const char *name(const CTaskSimpleRunNamedAnim *t) { return t->*(&NamedAnimView::m_animName); }
    static const char *lib(const CTaskSimpleRunNamedAnim *t) { return t->*(&NamedAnimView::m_animGroupName); }
    static float delta(const CTaskSimpleRunNamedAnim *t) { return t->*(&NamedAnimView::m_fBlendDelta); }
    static int time(const CTaskSimpleRunNamedAnim *t) { return t->*(&NamedAnimView::m_iTime); }
    static int32 flags(const CTaskSimpleRunNamedAnim *t) { return t->*(&NamedAnimView::m_flags); }
};
}  // namespace

namespace mcsamp
{
namespace game
{
bool special_has(int32_t who, uint8_t action)
{
    CPed *ped = ped_of(who);
    SpecialPed *s = state_of(who);
    if (!ped || !s || !ped->GetPedIntelligence())
        return false;
    CPedIntelligence *in = ped->GetPedIntelligence();
    switch (action)
    {
    case special::Duck:
        return in->GetTaskDuck(false) != NULL || ped->m_nPedFlags.bIsDucking;
    case special::Jetpack:
        return !ped->m_nPedFlags.bInVehicle && jetpack_task(ped) != NULL;
    case special::HandsUp:
        return in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_HANDS_UP) != NULL;
    case special::Cellphone:
        return in->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE) != NULL;
    case special::Pissing:
        return s->piss != NULL;
    case special::Beer:
    case special::Cigar:
    case special::Wine:
    case special::Sprunk:
        return s->stuff == action && holding(ped, *s);
    case special::Cuffed:
        return s->cuffed;
    case special::Carry:
        return s->carry;
    case special::EnterVehicle:
        return in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER) != NULL ||
               in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER) != NULL;
    case special::ExitVehicle:
        return in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR) != NULL;
    default:
        return false;
    }
}

bool special_start(int32_t who, uint8_t action)
{
    CPed *ped = ped_of(who);
    SpecialPed *s = state_of(who);
    if (!ped || !s || !ped->GetPedIntelligence())
        return false;
    const bool in_vehicle = ped->m_nPedFlags.bInVehicle;
    switch (action)
    {
    case special::Duck:
        if (who == LocalPed || in_vehicle)
            return false;
        ped->GetPedIntelligence()->SetTaskDuckSecondary(0);  // R5 pemain lain: CPedIntelligence duck sekunder
        return true;
    case special::Jetpack:
        if (in_vehicle)
            return false;
        if (who == LocalPed)
            ped->Teleport(ped->GetPosition(), false);  // R5 StartJetpack: buang task dulu supaya jetpack diutamakan
        give_task(who, ped, new CTaskSimpleJetPack(NULL, 10.0f, 0, NULL));
        if (who != LocalPed && !s->jetpack)
        {
            s->jetpack = true;
            ++RemoteJetpacks;
        }
        return true;
    case special::HandsUp:
        if (in_vehicle)
            return false;
        give_task(who, ped, new CTaskSimpleHandsUp(999999));  // 05C4 masa -2 (R5)
        return true;
    case special::Cellphone:
        if (in_vehicle)
            return false;
        give_task(who, ped, new CTaskComplexUseMobilePhone(-1));
        return true;
    case special::Pissing:
        if (in_vehicle)
            return false;
        return start_piss(ped, *s);
    case special::Beer:
    case special::Cigar:
    case special::Wine:
    case special::Sprunk:
        return give_stuff(who, ped, *s, action);
    case special::Cuffed:
        s->cuffed = true;
        cuffed_list(ped, true);
        return true;
    case special::Carry:
        s->carry = true;
        return true;
    default:
        return false;
    }
}

void special_stop(int32_t who, uint8_t action)
{
    CPed *ped = ped_of(who);
    SpecialPed *s = state_of(who);
    if (!s)
        return;
    switch (action)
    {
    case special::Duck:
        if (ped && ped->GetPedIntelligence())
            ped->GetPedIntelligence()->ClearTaskDuckSecondary();
        return;
    case special::Jetpack:
        if (ped && ped->GetPedIntelligence())
            if (CTask *t = jetpack_task(ped))
                t->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);  // tanpa pickup di tanah (R5 musnah task)
        if (s->jetpack)
        {
            // task mungkin kekal satu frame lagi: kiraan turun sekali sahaja
            s->jetpack = false;
            if (RemoteJetpacks > 0)
                --RemoteJetpacks;
        }
        return;
    case special::HandsUp:
        if (!ped || !ped->GetPedIntelligence())
            return;
        if (who == LocalPed)
        {
            if (!ped->m_nPedFlags.bInVehicle)
                ped->Teleport(ped->GetPosition(), false);  // R5 TogglePlayerControllable(1): task dibuang
        }
        else if (CTask *t = ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_HANDS_UP))
            t->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);
        return;
    case special::Cellphone:
        if (ped && ped->GetPedIntelligence())
            if (CTask *t =
                    ped->GetPedIntelligence()->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE))
                ((CTaskComplexUseMobilePhone *)t)->Stop(ped);  // 0729 dengan 0: telefon disimpan (animasi keluar)
        return;
    case special::Pissing:
        stop_piss(*s);
        return;
    case special::Beer:
    case special::Cigar:
    case special::Wine:
    case special::Sprunk:
        drop_stuff(ped, *s);
        return;
    case special::Cuffed:
        s->cuffed = false;
        cuffed_list(ped, false);
        return;
    case special::Carry:
        s->carry = false;
        return;
    default:
        return;
    }
}

void special_process()
{
    local_restrictions();
    const uint32 now = now_ms();
    for (Dropped &d : DroppedList)
    {
        if (d.object < 0 || now - d.at < DropLife)
            continue;
        if (CObject *obj = object_at(d.object))
            delete_object(obj);
        d.object = -1;
    }
}

bool ped_female(int32_t who)
{
    CPed *ped = ped_of(who);
    if (!ped)
        return false;
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(ped->GetModelIndex());
    if (!mi || mi->GetModelType() != MI_TYPE_PED)
        return false;
    // R5: jenis ped asal model perempuan (CIVFEMALE) atau pelacur (PROSTITUTE)
    const ePedType t = ((CPedModelInfo *)mi)->GetDefaultPedType();
    return t == PEDTYPE_CIVFEMALE || t == PEDTYPE_PROSTITUTE;
}

bool ped_in_vehicle(int32_t who)
{
    CPed *ped = ped_of(who);
    return ped && ped->m_nPedFlags.bInVehicle;
}

bool animation_playing(int32_t who)
{
    CPed *ped = ped_of(who);
    return ped && ped->GetPedIntelligence() &&
           ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_NAMED_ANIM) != NULL;
}

bool animation_held(int32_t who, const char *name)
{
    CPed *ped = ped_of(who);
    return ped && ped->m_pRwObject && name && RpAnimBlendClumpGetAssociation((RpClump *)ped->m_pRwObject, name);
}

void animation_stop(int32_t who)
{
    CPed *ped = ped_of(who);
    if (!ped || !ped->GetPedIntelligence())
        return;
    if (CTask *t = ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_NAMED_ANIM))
        t->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);  // animasi berhenti, aksi lain kekal
}

void local_stick(int16_t &lr, int16_t &ud, bool &sprint)
{
    CPad *pad = CPad::GetPad(0);
    lr = pad->GetPedWalkLeftRight();
    ud = pad->GetPedWalkUpDown();
    // butang pecut (tanpa paksa nampak: GTA tunjuk ikut keadaan)
    sprint = CTouchInterface::IsTouched(CTouchInterface::WIDGET_BUTTON_SPRINT, NULL, 0) ||
             CTouchInterface::IsTouched(CTouchInterface::WIDGET_SPRINT, NULL, 0);
}

bool local_attack_pressed()
{
    // butang tumbuk: dipaksa nampak (GTA sorok bila ped pegang objek), satu ketikan = dilepas
    return CTouchInterface::IsReleased(CTouchInterface::WIDGET_ATTACK, NULL, 1);
}

bool local_animation(NetAnim &a)
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p || !p->GetPedIntelligence() || !p->m_pRwObject)
        return false;
    a = NetAnim();
    CTask *t = p->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_NAMED_ANIM);
    if (t)
    {
        const CTaskSimpleRunNamedAnim *n = (const CTaskSimpleRunNamedAnim *)t;
        memcpy(a.name, NamedAnimView::name(n), sizeof(a.name) - 1);
        memcpy(a.lib, NamedAnimView::lib(n), sizeof(a.lib) - 1);
        if (a.name[0] && a.lib[0])
        {
            const int32 f = NamedAnimView::flags(n);
            const int time = NamedAnimView::time(n);
            a.named = true;
            a.delta = NamedAnimView::delta(n);
            a.loop = (f & ABA_FLAG_ISLOOPED) != 0;
            a.lock_x = (f & ABA_FLAG_CANEXTRACTVELOCITY) != 0;
            a.lock_y = (f & ABA_FLAG_CANEXTRACTXVELOCITY) != 0;
            a.freeze = (f & ABA_FLAG_ISFINISHAUTOREMOVE) == 0;
            a.time = time > 0 ? 1 : time < 0 ? -1 : 0;
            return true;
        }
    }
    // animasi asli GTA (jalan / lari / berdiri): animasi utama clump
    CAnimBlendAssociation *main = RpAnimBlendClumpGetMainAssociation((RpClump *)p->m_pRwObject, NULL, NULL);
    if (main && main->GetAnimHierarchy())
        a.native_key = main->GetAnimHashKey();
    return a.native_key != 0;
}

uint32_t anim_key(const char *name)
{
    return CKeyGen::GetUppercaseKey(name);
}

// remote_gta.cpp: ped pemain lain dibuang (StreamOut / keluar / putus): objek, kesan, senarai pintu dibersihkan dulu
void special_remote_cleanup(uint16_t id, CPed *ped)
{
    if (id >= Slots)
        return;
    SpecialPed &s = Remote[id];
    stop_piss(s);
    if (CObject *obj = object_at(s.object))
        delete_object(obj);
    if (s.jetpack && RemoteJetpacks > 0)
        --RemoteJetpacks;
    s = SpecialPed();
    cuffed_list(ped, false);
}
}  // namespace game
}  // namespace mcsamp

// ---- pintu (mc/doors/mc_doors.h)

extern "C" void mc_samp_ped_bones(void *ped)
{
    if (!ped || !mc_samp_active())
        return;
    for (CPed *p : CuffedPeds)
        if (p == ped)
        {
            cuff_bones((CPed *)ped);
            return;
        }
}

extern "C" void mc_samp_ped_render(void *ped)
{
    if (!ped || RemoteJetpacks <= 0 || !mc_samp_active())
        return;
    CPed *p = (CPed *)ped;
    if (p->IsPlayer() || !p->GetPedIntelligence())
        return;
    if (CTask *t = jetpack_task(p))
        ((CTaskSimpleJetPack *)t)->RenderJetPack(p);
}
