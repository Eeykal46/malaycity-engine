// C++, source/samp/game_mobile/special_gta.cpp, semua platform mobile (source GTA 2.10)
// S5b jambatan game (source/samp/core/game.h, bahagian special action): kerja GTA untuk special action pemain sendiri dan
// ped pemain lain. Panggil GTA ikut nama, tiada hook. Badan opcode yang client SA-MP lama / R5 guna lewat ScriptCommand
// dipanggil terus: 0729 TASK_USE_MOBILE_PHONE (CTaskComplexUseMobilePhone), 05C4 TASK_HANDS_UP (-2 = 999999 ms),
// 07A7 TASK_JETPACK / CCheat::JetpackCheat (CTaskSimpleJetPack), 0107 CREATE_OBJECT + 070A TASK_PICK_UP_OBJECT
// (botol / rokok di tangan: CTaskSimpleHoldEntity tulang 6, orientasi 16), 0669 CREATE_FX_SYSTEM_ON_CHAR_WITH_DIRECTION
// "PETROLCAN" + 064C PLAY_FX_SYSTEM / 0650 KILL_FX_SYSTEM (kencing), 0108 DELETE_OBJECT. Gari: tangan ke belakang dengan
// putaran tulang lengan (nilai client R5, disimpan dalam client Android lama) lewat pintu #27; jetpack pemain lain
// = jetpack pemain (pintu CPedIntelligence::GetTaskJetPack, kawalan remote_jetpack_gta.cpp).
// S9i payung terjun pemain lain: port R5 CPed::OpenParachute / ProcessParachuteEvent / CheckParachuteWeapon (client lama
// 25 Nov). Badan opcode yang R5 guna dipanggil terus: 0107 CREATE_OBJECT 3131, 069B ATTACH_OBJECT_TO_CHAR (0, 0, 0),
// 0750 SET_OBJECT_VISIBLE, 08D2 SET_OBJECT_SCALE, 075A PLAY_OBJECT_ANIM (CAnimManager::BlendAnimation pada clump
// objek), 0682 DETACH_OBJECT + 0108 DELETE_OBJECT.
#include "../core/game.h"
#include "private_member.h"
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
#include "Code/FrontEnd/HID.h"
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
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <strings.h>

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
    uint32 air_ms = 0;  // bila dia diperintah bertelefon atau angkat tangan semasa di udara, 0 = tidak
};
SpecialPed Local;
SpecialPed Remote[Slots];

struct Dropped
{
    int32 object = -1;
    uint32 at = 0;
};
Dropped DroppedList[16];

// pintu #27: senarai ped bergari (pintu pulang terus bila kosong)
CPed *CuffedPeds[16];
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

// Perintah untuk pemain sendiri (telefon, angkat tangan) menunggu dalam senarai event GTA selagi dia melompat atau jatuh
struct EventsOf
{
    typedef CEventGroup CPedIntelligence::*type;
    friend type member_of(EventsOf);
};
template struct Grant<EventsOf, &CPedIntelligence::m_eventGroup>;

struct PhoneQuits
{
    typedef bool CTaskComplexUseMobilePhone::*type;
    friend type member_of(PhoneQuits);
};
template struct Grant<PhoneQuits, &CTaskComplexUseMobilePhone::m_bQuit>;

// Telefon yang sedang disimpan tak dikira: server yang menyuruhnya menelefon semula sebelum itu habis memulakannya semula
bool on_the_phone(CPedIntelligence *in)
{
    const CTask *t = in->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE);
    return t && !(((const CTaskComplexUseMobilePhone *)t)->*member_of(PhoneQuits()));
}

bool waits(CPed *ped, int task)
{
    return (ped->GetPedIntelligence()->*member_of(EventsOf())).HasScriptCommandOfTaskType(task);
}

// Tanpa ni ia tetap bermula selepas server menghentikannya, dan tiada apa lagi yang menghentikannya
void cancel_waiting(CPed *ped, int task)
{
    CEventGroup &g = ped->GetPedIntelligence()->*member_of(EventsOf());
    for (int i = 0; i < g.GetNumEventsInQueue(); ++i)
    {
        CEvent *e = g.GetEvent(i);
        if (!e || e->GetEventType() != CEventTypes::EVENT_SCRIPT_COMMAND)
            continue;
        const CTask *t = ((CEventScriptCommand *)e)->GetTask();
        if (t && t->GetTaskType() == task)
            g.Remove(e);
    }
    g.Reorganise();  // Remove tinggalkan lubang; GetHighestPriorityEvent tak menyemaknya
}

// Diperintah server semasa dia melompat: event "di udara" GTA (setiap frame, sampai dia mendarat) membuatnya menyimpan telefon yang baru
// dikeluarkan, dan mengeluarkannya semula dua saat kemudian. Bila ia berlaku bergantung pada frame, jadi setiap skrin berbeza
void ordered_in_air(CPed *ped, SpecialPed &s)
{
    s.air_ms = ped->GetIsStanding() ? 0 : now_ms();
    if (!s.air_ms)
        return;
    CEventGroup &g = ped->GetPedIntelligence()->*member_of(EventsOf());
    for (int i = 0; i < g.GetNumEventsInQueue(); ++i)
        if (CEvent *e = g.GetEvent(i))
            if (e->GetEventType() == CEventTypes::EVENT_IN_AIR)
                g.Remove(e);
    g.Reorganise();
}

CTask *jetpack_task(CPed *ped)
{
    return ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_JETPACK);
}

// Task pegang GTA tak tamat sendiri walaupun tangannya sudah kosong: ia dibuang, kalau tidak ped tu dikira masih memegang sesuatu
// (tak menumbuk, tak membidik)
void end_hold(CPed *ped)
{
    CTaskManager *tm = ped->GetPedIntelligence()->GetTaskManager();
    CTask *t = tm->GetTaskSecondary(CTaskManager::TASK_SECONDARY_PARTIAL_ANIM);
    if (t && t->GetTaskType() == CTaskTypes::TASK_SIMPLE_HOLD_ENTITY && !((CTaskSimpleHoldEntity *)t)->GetEntityBeingHeld())
        tm->SetTaskSecondary(NULL, CTaskManager::TASK_SECONDARY_PARTIAL_ANIM);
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
        end_hold(ped);
        for (Dropped &d : DroppedList)
            if (d.object < 0)
            {
                d.object = CPools::GetObjectPool().GetIndex(obj);
                d.at = now_ms();
                return;
            }
    }
    delete_object(obj);
    if (ped)
        end_hold(ped);
}

// Duduk, sedang naik atau sedang turun. Task baru yang diberi di tengah-tengah bermula selepas dia duduk: dia bertelefon
// selama-lamanya dalam kereta dan tak boleh keluar
bool with_vehicle(CPed *ped)
{
    CPedIntelligence *in = ped->GetPedIntelligence();
    return ped->m_nPedFlags.bInVehicle || in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER) ||
           in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER) ||
           in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR);
}

bool give_stuff(int32_t who, CPed *ped, SpecialPed &s, uint8_t action)
{
    const StuffModel *m = NULL;
    for (const StuffModel &sm : StuffModels)
        if (sm.action == action)
            m = &sm;
    if (!m || with_vehicle(ped))
        return false;
    if (s.stuff)
        drop_stuff(ped, s);
    if (!require_model(m->model))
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
    // 070A = tempat "partial anim", tempat yang GetTaskHold cari. 070B (tempat serangan) = botolnya tak pernah dijumpai: orang
    // lain membuat botol baru setiap frame dan memegangnya selama-lamanya, dan kita sendiri tak boleh menumbuk lagi
    ped->GetPedIntelligence()->AddTaskSecondaryPartialAnim(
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

// Di skrin sentuh bidik bebas melekat sampai diketuk lagi, dan GTA tak memulakan perintah server (angkat tangan, telefon, animasi)
// selagi pemain membidik: dia terus membidik, sedangkan orang lain nampak tangannya sudah terangkat. Di PC butang tetikus dilepas.
void local_gun_down()
{
    CPlayerPed *p = FindPlayerPed(-1);
    CPedIntelligence *in = p ? p->GetPedIntelligence() : NULL;
    if (!in || !in->GetTaskUseGun() || CHID::GetInputType() != HID_INPUT_TYPE_TOUCH)
        return;
    for (const int task : {(int)CTaskTypes::TASK_SIMPLE_HANDS_UP, (int)CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE, (int)CTaskTypes::TASK_SIMPLE_NAMED_ANIM})
        if (waits(p, task))
        {
            in->GetTaskUseGun()->MakeAbortable(p, CTask::ABORT_PRIORITY_URGENT, NULL);
            own_aim_end(p);
            return;
        }
}

// pemain sendiri, ikut topeng pad SA-MP PC: bergari = tak boleh pecut, senjata sentiasa balik ke tangan kosong (lompat +
// tumbuk masih boleh); angkat barang = tak boleh pecut, lompat, cangkung
void local_restrictions()
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p)
        return;
    CPad *pad = CPad::GetPad(0);
    if (Local.cuffed || Local.carry)
    {
        p->SetDisablePlayerSprint(true);
        pad->bDisablePlayerJump = Local.carry;
        pad->bDisablePlayerDuck = Local.carry;
        // SA-MP PC tolak naik sebagai pemandu (penumpang boleh, seat_gta.cpp); dalam kenderaan flag ni juga halang keluar
        pad->bDisablePlayerEnterCar = !p->m_nPedFlags.bInVehicle;
        if (Local.cuffed && p->GetWeapon()->GetWeaponType() != WEAPONTYPE_UNARMED)
            p->SetCurrentWeapon(WEAPONTYPE_UNARMED);
        Restricted = true;
    }
    else if (Restricted)
    {
        p->SetDisablePlayerSprint(false);
        pad->bDisablePlayerJump = false;
        pad->bDisablePlayerDuck = false;
        pad->bDisablePlayerEnterCar = false;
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
struct
{
    char name[24], lib[16];
} OwnAnim;  // animasi terakhir yang kita mainkan pada pemain sendiri

// ---- S9i payung terjun pemain lain (R5 ProcessParachuteEvent): objek 3131 (paraopen) dilekat pada ped dia, animasi
// objek ikut animasi PARACHUTE dia. Animasi objek menunggu pustaka PARACHUTE (dimuat sekali dengan animasi ped dia).
constexpr int32 ParachuteModel = 3131;
constexpr uint8_t WeaponParachute = 46;
constexpr uint32 ParachuteAnimWait = 5000;  // ms, macam animasi ApplyAnimation menunggu pustaka

struct ObjectAnim
{
    char name[24] = "";
    float delta = 1.0f;
    bool loop = true;
};
struct Parachute
{
    int32 object = -1;
    ObjectAnim queue[2];  // R5: payung baru = PARA_OPEN_O dulu, kemudian animasi event
    int queued = 0;
    uint32 since = 0;
    bool hidden = false;  // payung baru disorok sampai animasi pertama main (R5: sorok, animasi, tunjuk)
};
Parachute Paras[Slots];
int ParachuteCount;
unsigned ParachuteLogs;

bool para_log()
{
    return ++ParachuteLogs <= 60 || ParachuteLogs % 100 == 0;
}

// 075A PLAY_OBJECT_ANIM (CRunningScript): false = pustaka PARACHUTE belum dimuat (diminta)
bool object_anim(CObject *obj, const ObjectAnim &a)
{
    CAnimBlock *block = CAnimManager::GetAnimationBlock("PARACHUTE");
    if (!block)
        return true;
    if (!block->m_loaded)
    {
        const int32 index = CAnimManager::GetAnimationBlockIndex("PARACHUTE");
        if (index >= 0)
            CStreaming::RequestAnimations(index, STRFLAG_MISSION_REQUIRED);
        return false;
    }
    CAnimBlendHierarchy *h = CAnimManager::GetAnimation(a.name, block);
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(obj->GetModelIndex());
    if (!h || !obj->GetRwObject() || !mi || mi->GetModelType() != MI_TYPE_CLUMP)
        return true;  // tiada animasi / bukan model beranimasi: abaikan
    RpClump *clump = (RpClump *)obj->m_pRwObject;
    if (!RpAnimBlendClumpIsInitialized(clump))
        RpAnimBlendClumpInit(clump);
    // ScriptParams 1 = ulang, 2 = 1 (tiada ABA_FLAG_ISFINISHAUTOREMOVE: payung kekal pose akhir)
    CAnimManager::BlendAnimation(clump, h, a.loop ? ABA_FLAG_ISLOOPED : 0, a.delta);
    return true;
}

void para_queue(Parachute &p, const char *name, float delta, bool loop)
{
    if (p.queued >= 2)
    {
        p.queue[0] = p.queue[1];  // animasi lama dibuang, terbaru kekal
        p.queued = 1;
    }
    ObjectAnim &a = p.queue[p.queued++];
    snprintf(a.name, sizeof(a.name), "%s", name);
    a.delta = delta;
    a.loop = loop;
    p.since = CTimer::GetTimeInMilliseconds();
}

void para_show(Parachute &p, CObject *obj)
{
    if (!p.hidden)
        return;
    obj->m_nFlags.bIsVisible = true;  // 0750 SET_OBJECT_VISIBLE 1 + 08D2 SET_OBJECT_SCALE 1.0
    obj->SetObjectScale(1.0f);
    p.hidden = false;
}

void para_apply(uint16_t id)
{
    Parachute &p = Paras[id];
    CObject *obj = object_at(p.object);
    if (!obj)
    {
        p.queued = 0;
        return;
    }
    while (p.queued > 0)
    {
        if (!object_anim(obj, p.queue[0]))
        {
            if (CTimer::GetTimeInMilliseconds() - p.since > ParachuteAnimWait)
            {
                if (para_log())
                    mc_samp_log("remote player %u: parachute animation library did not load within 5 s", (unsigned)id);
                p.queued = 0;
                para_show(p, obj);  // tanpa animasi pun payung tetap nampak
            }
            return;
        }
        para_show(p, obj);
        p.queue[0] = p.queue[1];
        --p.queued;
    }
}

void para_remove(uint16_t id, const char *why)
{
    Parachute &p = Paras[id];
    if (p.object < 0)
        return;
    if (CObject *obj = object_at(p.object))
    {
        if (obj->m_pAttachToEntity)
            obj->DettachEntityFromEntity(0.0f, 0.0f, 0.0f, false);  // 0682 DETACH_OBJECT (0, 0, 0, 0)
        delete_object(obj);
    }
    if (ParachuteCount > 0)
        --ParachuteCount;
    p = Parachute();
    if (why && para_log())
        mc_samp_log("remote player %u: parachute removed (%s)", (unsigned)id, why);
}

// R5 CPed::OpenParachute: objek dicipta di ped, dilekat (0, 0, 0), disorok + saiz 0, animasi buka, nampak + saiz 1
bool para_open(uint16_t id, CPed *ped)
{
    Parachute &p = Paras[id];
    if (p.object >= 0)
    {
        if (object_at(p.object))
            return true;
        para_remove(id, NULL);  // objek hilang: kiraan dibetulkan, dicipta semula
    }
    if (!require_model(ParachuteModel))
    {
        if (para_log())
            mc_samp_log("remote player %u: parachute model 3131 could not be loaded", (unsigned)id);
        return false;
    }
    if (CBaseModelInfo *mi = CModelInfo::GetModelInfo(ParachuteModel))
        mi->SetAlpha(255);  // 0107 CREATE_OBJECT
    CObject *obj = CObject::Create(ParachuteModel, false);
    if (!obj)
        return false;
    obj->ObjectCreatedBy = MISSION_OBJECT;
    const CVector pos = ped->GetPosition();
    obj->SetPosition(pos.x, pos.y, pos.z);
    obj->SetOrientation(0.0f, 0.0f, 0.0f);
    obj->UpdateRwMatrix();
    obj->UpdateRwFrame();
    CWorld::Add(obj);
    obj->AttachEntityToEntity(ped, CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 0.0f, 0.0f));
    p.object = CPools::GetObjectPool().GetIndex(obj);
    ++ParachuteCount;
    obj->m_nFlags.bIsVisible = false;  // 0750 SET_OBJECT_VISIBLE 0 + 08D2 SET_OBJECT_SCALE 0.0
    obj->SetObjectScale(0.0f);
    p.hidden = true;
    para_queue(p, "PARA_OPEN_O", 1000.0f, false);  // 075A delta 1000, tak ulang
    para_apply(id);  // animasi main = nampak + saiz 1 (pustaka belum dimuat: tunggu tersorok)
    obj->SetObjectScale(1.0f);  // saiz 0 tak pernah sampai PreRender (matriks kosong)
    if (para_log())
        mc_samp_log("remote player %u: parachute opened (object 3131 on his ped)", (unsigned)id);
    return true;
}

// R5 CPed::ProcessParachuteEvent (senjata 46 sudah disemak): PARA_OPEN = buka; animasi lain = buka kalau belum, kemudian
// animasi objek _O yang sepadan (ulang, kecuali mendarat dalam air)
void para_event(uint16_t id, CPed *ped, const char *anim)
{
    if (!strcasecmp(anim, "PARA_OPEN"))
    {
        para_open(id, ped);
        return;
    }
    const char *obj = NULL;
    bool loop = true;
    if (!strcasecmp(anim, "PARA_DECEL"))
        obj = "PARA_DECEL_O";
    else if (!strcasecmp(anim, "PARA_FLOAT"))
        obj = "PARA_FLOAT_O";
    else if (!strcasecmp(anim, "PARA_STEERR"))
        obj = "PARA_STEERR_O";
    else if (!strcasecmp(anim, "PARA_STEERL"))
        obj = "PARA_STEERL_O";
    else if (!strcasecmp(anim, "PARA_LAND_WATER"))
    {
        obj = "PARA_LAND_WATER_O";
        loop = false;
    }
    if (!obj || !para_open(id, ped))
        return;
    para_queue(Paras[id], obj, 1.0f, loop);
    para_apply(id);
    if (para_log())
        mc_samp_log("remote player %u: parachute animation %s", (unsigned)id, obj);
}

// Animasi PARACHUTE + senjata 46 boleh tiba dalam sync 207 yang sama, dan teras proses animasi sebelum senjata: event
// menunggu senjata dia sampai 1 s (pemain sebenar pegang payung terjun lama sebelum buka)
constexpr uint32 ParaEventWait = 1000;  // ms
struct ParaEvent
{
    char anim[24] = "";
    uint32 since = 0;
};
ParaEvent ParaEvents[Slots];
int ParaEventCount;

void para_event_clear(uint16_t id)
{
    if (!ParaEvents[id].anim[0])
        return;
    ParaEvents[id] = ParaEvent();
    if (ParaEventCount > 0)
        --ParaEventCount;
}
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
        return in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_HANDS_UP) != NULL ||
               waits(ped, CTaskTypes::TASK_SIMPLE_HANDS_UP);
    case special::Cellphone:
        return on_the_phone(in) || waits(ped, CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE);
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

bool special_keeps_in_air(const CPed *ped)
{
    constexpr uint32 Jump = 1000;  // masih di udara selepas ini = dia jatuh dari tempat tinggi
    const SpecialPed *s = state_of(ped->IsPlayer() ? LocalPed : remote_id_of(ped));
    return s && s->air_ms && now_ms() - s->air_ms < Jump;
}

bool special_waits(uint16_t id)
{
    const OnFoot *d = remote_sync(id);
    const HisAnimation his = d ? his_animation(*d) : HisAnimation();
    return his.ours && ((his.partial >= ANIM_STD_GET_UP && his.partial <= ANIM_STD_CLIMB_VAULTFINISH) ||
                        (his.partial >= ANIM_STD_KO_FRONT && his.partial <= ANIM_STD_HIGHIMPACT_RIGHT));
}

bool special_start(int32_t who, uint8_t action)
{
    CPed *ped = ped_of(who);
    SpecialPed *s = state_of(who);
    if (!ped || !s || !ped->GetPedIntelligence())
        return false;
    const bool in_vehicle = with_vehicle(ped);
    // Arahan GTA menunggu sampai kuda-kuda tumbuknya habis (3 saat), sedangkan orang lain sudah nampak tangannya di atas atau botolnya
    if (who == LocalPed && !in_vehicle && action != special::Duck)
        weapon_end_fight(ped);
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
        return true;
    case special::HandsUp:
        if (in_vehicle)
            return false;
        if (who != LocalPed)
            weapon_remote_hands_free(ped);
        ordered_in_air(ped, *s);
        give_task(who, ped, new CTaskSimpleHandsUp(999999));  // 05C4 masa -2 (R5)
        return true;
    case special::Cellphone:
        if (in_vehicle)
            return false;
        if (who != LocalPed)
            weapon_remote_hands_free(ped);
        ordered_in_air(ped, *s);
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
        return;
    case special::HandsUp:
        if (!ped || !ped->GetPedIntelligence())
            return;
        if (who == LocalPed)
        {
            cancel_waiting(ped, CTaskTypes::TASK_SIMPLE_HANDS_UP);
            if (!ped->m_nPedFlags.bInVehicle && special_has(who, special::HandsUp))
                ped->Teleport(ped->GetPosition(), false);  // R5 TogglePlayerControllable(1): task dibuang
        }
        else if (CTask *t = ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_HANDS_UP))
            t->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);
        return;
    case special::Cellphone:
        if (!ped || !ped->GetPedIntelligence())
            return;
        cancel_waiting(ped, CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE);
        if (CTask *t = ped->GetPedIntelligence()->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE))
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
    local_gun_down();
    // S9i event payung terjun yang menunggu senjata 46 dia
    for (uint16_t id = 0; id < Slots && ParaEventCount > 0; ++id)
    {
        ParaEvent &e = ParaEvents[id];
        if (!e.anim[0])
            continue;
        CPed *ped = remote_ped_of(id);
        const uint8_t weapon = weapon_remote_synced(id);
        if (ped && !ped->m_nPedFlags.bInVehicle && weapon == WeaponParachute)
        {
            char anim[sizeof(e.anim)];
            memcpy(anim, e.anim, sizeof(anim));
            para_event_clear(id);
            para_event(id, ped, anim);
        }
        else if (!ped || ped->m_nPedFlags.bInVehicle || CTimer::GetTimeInMilliseconds() - e.since > ParaEventWait)
        {
            if (para_log())
                mc_samp_log("remote player %u: parachute animation %s ignored (weapon %u is not the parachute)",
                            (unsigned)id, e.anim, (unsigned)weapon);
            para_event_clear(id);
        }
    }
    // S9i R5 CheckParachuteWeapon / CheckVehicleParachute: senjata dia bukan payung terjun atau dia naik kenderaan =
    // payung dibuang; animasi objek yang menunggu pustaka dimainkan
    if (ParachuteCount > 0)
        for (uint16_t id = 0; id < Slots; ++id)
        {
            if (Paras[id].object < 0)
                continue;
            CPed *ped = remote_ped_of(id);
            if (!ped || !object_at(Paras[id].object))
                para_remove(id, "his ped or the object is gone");
            else if (weapon_remote_synced(id) != WeaponParachute)
                para_remove(id, "weapon is not the parachute any more");
            else if (ped->m_nPedFlags.bInVehicle)
                para_remove(id, "in a vehicle");
            else if (Paras[id].queued > 0)
                para_apply(id);
        }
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

void remote_parachute(uint16_t id, const char *anim)
{
    if (id >= Slots || !anim)
        return;
    CPed *ped = remote_ped_of(id);
    if (!ped || ped->m_nPedFlags.bInVehicle)
        return;
    para_event_clear(id);
    // R5 ProcessParachuteEvent: senjata dia mesti payung terjun (46); belum = tunggu sync senjata (special_process)
    if (weapon_remote_synced(id) != WeaponParachute)
    {
        ParaEvent &e = ParaEvents[id];
        snprintf(e.anim, sizeof(e.anim), "%s", anim);
        e.since = CTimer::GetTimeInMilliseconds();
        ++ParaEventCount;
        return;
    }
    para_event(id, ped, anim);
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
    if (mc_keyboard_pad())
    {
        sprint = pad->NewState.ButtonCross != 0;
        return;
    }
    // butang pecut (tanpa paksa nampak: GTA tunjuk ikut keadaan)
    sprint = CTouchInterface::IsTouched(CTouchInterface::WIDGET_BUTTON_SPRINT, NULL, 0) ||
             CTouchInterface::IsTouched(CTouchInterface::WIDGET_SPRINT, NULL, 0);
}

bool local_attack_pressed()
{
    const CPad *pad = CPad::GetPad(0);
    if (mc_keyboard_pad())
        return pad->NewState.ButtonCircle && !pad->OldState.ButtonCircle;
    // butang tumbuk: kekal nampak (GTA sorok bila ped pegang objek), satu ketikan = dilepas
    keep_attack_button();
    return CTouchInterface::IsReleased(CTouchInterface::WIDGET_ATTACK, NULL, 0);
}

void local_animation_started(const char *name, const char *lib)
{
    snprintf(OwnAnim.name, sizeof(OwnAnim.name), "%s", name);
    snprintf(OwnAnim.lib, sizeof(OwnAnim.lib), "%s", lib);
}

bool local_animation_ours()
{
    CPlayerPed *p = FindPlayerPed(-1);
    const CTask *t = p && p->GetPedIntelligence()
                         ? p->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_NAMED_ANIM)
                         : NULL;
    if (!t)
        return false;
    const CTaskSimpleRunNamedAnim *n = (const CTaskSimpleRunNamedAnim *)t;
    return strncasecmp(NamedAnimView::name(n), OwnAnim.name, sizeof(OwnAnim.name) - 1) == 0 &&
           strncasecmp(NamedAnimView::lib(n), OwnAnim.lib, sizeof(OwnAnim.lib) - 1) == 0;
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
    // animasi asli GTA: renang, jatuh, terkena ... kalau ada, kalau tidak animasi utama clump (jalan / lari / berdiri)
    CAnimBlendAssociation *shown = telling_animation(p);
    if (!shown)
        shown = RpAnimBlendClumpGetMainAssociation((RpClump *)p->m_pRwObject, NULL, NULL);
    if (shown && shown->GetAnimHierarchy())
        a.native_key = shown->GetAnimHashKey();
    a.delta = extra_byte(p);
    return a.native_key != 0;
}

uint32_t anim_key(const char *name)
{
    return CKeyGen::GetUppercaseKey(name);
}

// remote_gta.cpp: ped pemain lain dibuang (StreamOut / keluar / putus): objek, kesan, senarai pintu dibersihkan dulu
bool special_local_restricted()
{
    return Local.cuffed || Local.carry;
}

void special_remote_cleanup(uint16_t id, CPed *ped)
{
    if (id >= Slots)
        return;
    SpecialPed &s = Remote[id];
    stop_piss(s);
    if (CObject *obj = object_at(s.object))
        delete_object(obj);
    s = SpecialPed();
    cuffed_list(ped, false);
    para_remove(id, NULL);  // S9i
    para_event_clear(id);
}
}  // namespace game
}  // namespace mcsamp

// ---- pintu (source/doors/mc_doors.h)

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
