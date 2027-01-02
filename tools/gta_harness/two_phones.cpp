// C++, tools/gta_harness/two_phones.cpp, Linux x86_64 (dibina oleh run.sh; two_phones.with = teras SA-MP dipaut juga).
// Dua telefon dalam satu server: setiap satu client PENUH kita (teras + jambatan + kod GTA sebenar) dalam proses sendiri dengan
// dunia sendiri, disambung lewat server tiruan (line.cpp) yang boleh lambat, tersekat dan hilang paket. Ali berbuat sesuatu dengan
// butang GTA; apa yang nampak di telefon Bob dibanding, frame demi frame, dengan apa yang sebenarnya berlaku di telefon Ali.
//   two_phones                     semua babak, satu baris setiap babak
//   two_phones <babak>             satu babak (sebahagian nama): jadual semua jenis talian dan FPS
//   two_phones <babak> <ms> [n]    garis masa setiap <ms>, larian ke-n (0 = wifi 60 FPS)
//   MC_LOG=1                       log SA-MP kedua-dua telefon
//   MC_MS=<ms>                     masa setiap frame di dua-dua telefon (kurang daripada lengah talian larian tu)
//   MC_SCRIPTS=<scriptv1.img>      skrip payung terjun telefon (data game, tiada di CI): babak payung terjun turut dijalankan
//   MC_WATCH="Ali Bob 57000 57600" di telefon Ali, badan Bob setiap frame antara dua masa tu: task, animasi, apa yang dia pijak
//   LOOKS_TIMES, LOOKS_TASKS, LOOKS_NAMES, LOOKS_GUN (senjata di tangan), LOOKS_GUNS (meriam dan air kenderaan), LOOKS_DOORS, LOOKS_FIRE,
//   LOOKS_BURNS, LOOKS_WAKE = 1, LOOKS_AIM=<darjah>, LOOKS_HEAD=<darjah>, LOOKS_DAMAGE (kenderaan), LOOKS_CARS="<dari ms> <sampai ms>": butiran satu perkara di kedua-dua telefon
// Keluar 1 kalau ada yang melebihi had. Babak: two_phones_stories.h.
#define protected public
#define private public
#define HARNESS_REAL_EXPLOSIONS
#define HARNESS_REAL_NAMES
#define HARNESS_REAL_DAMAGE
#include "tools/gta_harness/clock.h"
#include "tools/gta_harness/line.h"
#include "tools/gta_harness/play.h"
#include "tools/gta_harness/parachute.h"

#include "source/samp/core/anim_names.h"
#include "source/samp/core/game.h"
#include "source/samp/core/keys.h"
#include "source/samp/core/network.h"
#include "source/samp/core/rotation.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/FrontEnd/MobileSettings.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/Peds/CivilianPed.h"
#include "Code/Core/KeyGen.h"
#include "Code/Core/fileMgr.h"
#include "Code/Peds/population.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskCar.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskPlayer.h"
#include "Code/Task/TaskSecondary.h"
#include "Code/Renderer/watercannon.h"
#include "Code/Vehicles/train.h"

#include <algorithm>
#include <chrono>
#include <csignal>
#include <execinfo.h>
#include <functional>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace mcsamp
{
namespace game
{
bool ground_ready(CPhysical *)
{
    return true;
}
}  // namespace game
}  // namespace mcsamp

// ---- lapisan telefon
extern "C" void mc_samp_platform_log(const char *text)
{
    if (LogShown)
        printf("     %s %8.0f %s\n", line::Me ? "Bob" : "Ali", line::Now, text);
}
extern "C" void mc_ui_send(const char *, const char *)
{
}
extern "C" void mc_ui_show(int)
{
}
extern "C" int mc_samp_platform_data_path(const char *, char *, size_t)
{
    return 0;
}
extern "C" void mc_samp_platform_quit(void)
{
}
extern "C" int mc_samp_platform_set_fps(int, int *paced)
{
    *paced = 1;
    return 60;
}
extern "C" void *mc_samp_platform_load_asset(const char *, size_t *)
{
    return NULL;
}

void CTaskSimpleCarDrive::ProcessHeadBopping(CPed *, bool8, float)  // radio + tulang kepala
{
}
void CCamera::ImproveNearClip(CVehicle *, CPed *, CVector *, CVector *)  // perlukan rangka ped
{
}

void CAudioEngine::ReportFrontendAudioEvent(int32, float, float)  // peluru lalu dekat telinga
{
}
void CAEWaterCannonAudioEntity::Service()
{
}
void CAudioEngine::ReportMissionAudioEvent(UInt16, CVector &)  // skrip payung terjun
{
}
void CAudioEngine::ReportMissionAudioEvent(UInt16, CPhysical *, float, float)
{
}

// ---- tangan pemain: butang GTA
struct Hands
{
    int lr = 0, ud = 0, gas = 0, brake = 0, hand = 0;
    bool jump = false, enter = false, horn = false, sprint = false, aim = false, fire = false, crouch = false;
    bool shoot_left = false, shoot_right = false;  // butang tembak ke sisi masa memandu
    bool brake_button = false;                     // butang tayar (brek tangan) telefon
    bool swim = false, dive = false, climb_out = false;  // butang renang, selam dan lompat keluar air
    bool hover = false;  // jetpack: pecut + brek
    bool chute = false;  // butang payung terjun
    bool gun = false, rocket = false;  // butang tembak kenderaan, butang roket pesawat
    int arm = 0;                       // kayu kanan: garpu, bilah, bak
};
static Hands Hand, LastHand;
static CVector2D Finger(0.0f, 0.0f);  // jari di kawasan pandang
int16 CPad::GetSteeringLeftRight()
{
    return (int16)Hand.lr;
}
int16 CPad::GetSteeringUpDown()
{
    return (int16)Hand.ud;
}
void CPad::GetLeftAnalogue(CVector2D *way)  // skrip payung terjun
{
    *way = CVector2D((float)Hand.lr, (float)Hand.ud);
}
int16 CPad::GetPedWalkLeftRight()
{
    return (int16)Hand.lr;
}
int16 CPad::GetPedWalkUpDown()
{
    return (int16)Hand.ud;
}
// Butang tayar telefon ikut CPad::GetHandBrake GTA: kenderaan yang berhenti = pecut + brek serentak (tayar berpusing di tempat), yang
// bergerak = brek tangan
static bool BothPedals;
int16 CPad::GetAccelerate()
{
    return BothPedals ? 255 : (int16)Hand.gas;
}
int16 CPad::GetBrake()
{
    return BothPedals ? 255 : (int16)Hand.brake;
}
int16 CPad::GetHandBrake()
{
    BothPedals = false;
    CVehicle *v = Hand.brake_button ? FindPlayerVehicle(-1, false) : NULL;
    if (!v)
        return (int16)Hand.hand;
    BothPedals = v->GetVehicleType() != VEHICLE_TYPE_BMX && std::fabs(DotProduct(v->m_vecMoveSpeed, v->GetMatrix().GetForward())) < 0.42f * GAME_VELOCITY_CONST;
    return BothPedals ? 0 : 255;
}
bool CPad::DiveJustDown()
{
    return Hand.dive;
}
bool CPad::SwimJumpJustDown()
{
    return Hand.climb_out;
}
bool CPad::GetExitVehicle()
{
    return Hand.enter;
}
bool CPad::ExitVehicleJustDown(bool, CVehicle *, bool, const CVector &)
{
    return Hand.enter;
}
bool CPad::JumpJustDown()
{
    return Hand.jump;
}
bool CPad::GetHorn(bool)
{
    return Hand.horn;
}
// Butang serang, bidik dan duduk lalu kod CPad GTA yang sebenar (lihat IsTouched / IsReleased di bawah)
static bool FreeAim = true;  // tetapan "Targeting" game: bidik bebas, atau kunci sasaran (lalai telefon)
// Butang tembak muncul di skrin hanya bila GTA memintanya (bilangan frame > 0): bidik bebas dengan pistol di tangan, belum membidik =
// tiada butang tembak untuk ditekan
static uint32 ShownUntil[CTouchInterface::NUM_WIDGETS];
static bool on_screen(CTouchInterface::WidgetIDs id, int frames)
{
    if (frames > 0)
        ShownUntil[id] = CTimer::m_FrameCounter + (uint32)frames;
    return ShownUntil[id] >= CTimer::m_FrameCounter;
}
bool CTouchInterface::IsTouched(CTouchInterface::WidgetIDs id, CVector2D *out, int frames)
{
    if (CPad::GetPad(0)->DisablePlayerControls != 0)
        return false;
    switch (id)
    {
    case WIDGET_ENTER_CAR:
        return Hand.enter;
    case WIDGET_HORN:
        return Hand.horn;
    case WIDGET_SPRINT:  // tiada susunan butang di sini (GetWidget kosong): GTA bertanya butang ni untuk berenang juga
        return Hand.sprint || (Hand.swim && Own->GetPedIntelligence()->GetTaskSwim());
    case WIDGET_BUTTON_SPRINT:
        return Hand.sprint;
    case WIDGET_BUTTON_SWIM:
        return Hand.swim;
    case WIDGET_PARACHUTE:
        return Hand.chute;
    case WIDGET_CAR_SHOOT:
    case WIDGET_AIR_GUN:
    case WIDGET_NITRO:
    {
        const CVehicle *v = Hand.gun ? FindPlayerVehicle(-1, false) : NULL;
        const bool flies = v && (v->GetVehicleType() == VEHICLE_TYPE_HELI || v->GetVehicleType() == VEHICLE_TYPE_PLANE);
        return v && flies == (id == WIDGET_AIR_GUN);
    }
    case WIDGET_ACCELERATE:
    case WIDGET_BRAKE:
        return Hand.hover;
    case WIDGET_HANDBRAKE:
        return Hand.brake_button;
    case WIDGET_ATTACK:
    case WIDGET_VC_SHOOT:
        return on_screen(id, frames) && Hand.fire;
    case WIDGET_VEHICLE_SHOOT_LEFT:
        return Hand.shoot_left;
    case WIDGET_VEHICLE_SHOOT_RIGHT:
        return Hand.shoot_right;
    case WIDGET_LOOK:
        if (out)
            *out = Finger;
        return Finger.x != 0.0f || Finger.y != 0.0f;
    default:
        return false;
    }
}
bool CTouchInterface::IsReleased(CTouchInterface::WidgetIDs id, CVector2D *, int frames)  // jari diangkat pada frame ni
{
    if (CPad::GetPad(0)->DisablePlayerControls != 0)
        return false;
    switch (id)
    {
    case WIDGET_ATTACK:
    case WIDGET_VC_SHOOT:
        return on_screen(id, frames) && !Hand.fire && LastHand.fire;
    case WIDGET_HORN:
        return !Hand.horn && LastHand.horn;
    case WIDGET_PARACHUTE:
        return !Hand.chute && LastHand.chute;
    case WIDGET_ROCKET:
        return !Hand.rocket && LastHand.rocket;
    case WIDGET_ENTER_TARGETING:
        return Hand.aim && !LastHand.aim;
    case WIDGET_EXIT_TARGETING:
        return !Hand.aim && LastHand.aim;
    default:
        return false;
    }
}
bool CTouchInterface::IsHeldDown(CTouchInterface::WidgetIDs id, int)
{
    return id != WIDGET_LOOK && IsTouched(id, NULL, 1);  // jari yang bergerak di kawasan pandang bukan tekan lama (= pandang belakang)
}
bool CTouchInterface::IsDoubleTapped(CTouchInterface::WidgetIDs id, bool, int)
{
    return id == WIDGET_PED_MOVE && Hand.crouch && !LastHand.crouch;  // tanpa butang duduk: ketuk dua kali pada kayu bedik
}

static int Shots[2];  // kilat muncung: setiap tembakan yang nampak
static bool Chutes;   // skrip payung terjun ada

#include "tools/gta_harness/two_phones_looks.h"

// ---- apa yang satu telefon nampak pada satu saat
struct Body
{
    bool there;
    float x, y, z, heading;
    mcsamp::Axes at;  // badannya, termasuk condongnya
    int16_t vehicle, seat;  // -1 = tiada
    uint8_t weapon;
    bool ducks, jumps, aims, fights, enters, exits, burns, goggles;
    bool reloads;
    bool lowers;  // butang bidik sudah dilepas: kamera ujian ni terus ke belakangnya, senjatanya belum turun
    bool down;  // terjatuh di tanah (dilanggar, atau tersekat di bawah kereta)
    bool dead;
    bool steps;  // kakinya melangkah (kalau tak, dia meluncur)
    float health, armour;
    float life;  // nyawa sebenar di telefon ni (tanpa had 100)
    float aim_x, aim_y, aim_z;  // arah bidik
    int shots;
    CVector spray;     // arah api yang keluar, 0 = tiada
    uint32_t special;  // aksi khas GTA yang sedang berlaku (bit ikut Specials)
    uint32_t anim;     // animasi bernama (ApplyAnimation, tari), 0 = tiada
    int16_t holds;     // model benda di tangan (botol, rokok), 0 = tiada
    bool chute;        // payung terjun terbuka di belakangnya
    BodyLooks looks;
};
struct Car
{
    bool there;
    float x, y, z;
    mcsamp::Axes at;
    float health;
    int16_t driver;
    bool horn, siren, flames;
    uint32_t damage;  // panel, pintu, lampu, tayar
    CarLooks looks;
};
constexpr int Cars = 4;  // id 1..4
struct View
{
    double t;
    Body body[2];
    Car car[Cars];
    CVector lift;  // objek server 5
    CVector eye, front;  // kamera
};
constexpr int Views = 1 << 13;
struct Film
{
    std::atomic<int> count;
    View views[Views];
};
struct Blast
{
    double t;
    CVector pos;
    int type;
};
struct Blasts
{
    int count;
    Blast all[64];
};
struct Deeds  // apa yang dibuat atau disuruh, bila (note)
{
    int count;
    struct
    {
        double t;
        const char *what;
    } all[400];
};
struct World
{
    line::Shared line;
    Film film[2];
    Deeds deeds[2];
    int sent[2][256];
    line::Damage given[2], taken[2];
    Blasts blasts[2];
};
static World *Shared;

static mcsamp::Axes axes_of(const CMatrix &m)
{
    mcsamp::Axes a;
    a.right = {m.GetRight().x, m.GetRight().y, m.GetRight().z};
    a.forward = {m.GetForward().x, m.GetForward().y, m.GetForward().z};
    a.up = {m.GetUp().x, m.GetUp().y, m.GetUp().z};
    return a;
}
static float degrees_between(const mcsamp::Axes &a, const mcsamp::Axes &b)
{
    mcsamp::Vec turn;
    return mcsamp::turn_between(a, b, turn) ? std::sqrt(mcsamp::dot(turn, turn)) * 57.29578f : 180.0f;
}

static CPed *body_of(int id)
{
    return id == line::Me ? (CPed *)FindPlayerPed(-1) : game::remote_ped_of((uint16_t)id);
}

static bool sprays(int weapon)  // satu semburan setiap frame: bilangannya ikut FPS, bukan dia
{
    return weapon == WEAPONTYPE_FLAMETHROWER || weapon == WEAPONTYPE_SPRAYCAN || weapon == WEAPONTYPE_EXTINGUISHER;
}
bool CPed::DoGunFlash(int32, bool)
{
    if (this == body_of(1 - line::Me) && !sprays((int)GetWeapon()->m_eWeaponType))
    {
        ++Shots[1 - line::Me];
        if (getenv("LOOKS_GUN"))
            printf("GUN phone %d ped %d at %.0f: shot %d with weapon %d\n", line::Me, 1 - line::Me, line::Now, Shots[1 - line::Me], (int)GetWeapon()->m_eWeaponType);
    }
    return true;
}

static CVector Spray[2];  // arah api / semburan dalam 100 ms yang lepas, 0 = tiada
static double SprayTime[2];
void CWeapon::DoWeaponEffect(CVector, CVector way)
{
    for (int i = 0; i < 2; ++i)
        if (CPed *p = body_of(i))
            if (p->GetWeapon() == this)
                Spray[i] = way, SprayTime[i] = line::Now;
}

static bool HornSounds[Cars];
static const struct
{
    uint8_t action;
    const char *name;
} Specials[] = {{2, "jetpack"}, {10, "hands up"}, {11, "phone"}, {20, "beer"}, {21, "cigar"}, {22, "wine"}, {23, "sprunk"}, {24, "cuffed"}, {25, "carry"}, {68, "piss"}};

static void film()
{
    Film &f = Shared->film[line::Me];
    const int n = f.count.load();
    if (n >= Views)
        return;
    View &v = f.views[n];
    memset((void *)&v, 0, sizeof(v));
    v.t = line::Now;
    for (int i = 0; i < 2; ++i)
    {
        Body &b = v.body[i];
        b.vehicle = b.seat = -1;
        CPed *p = body_of(i);
        if (!p)
            continue;
        CPedIntelligence *in = p->GetPedIntelligence();
        CVehicle *c = p->m_nPedFlags.bInVehicle ? p->m_pMyVehicle : NULL;
        const CVector at = c ? c->GetPosition() : p->GetPosition();
        b.there = true;
        b.dead = !p->IsAlive();
        film_body(i, p, b.looks);
        if (game::rc_driver(p))  // tak dilukis
            b.looks.count = 0;
        b.x = at.x;
        b.y = at.y;
        b.z = at.z;
        const CVector &way = p->GetMatrix().GetForward();
        b.heading = std::atan2(-way.x, way.y);  // arah badan yang dilukis, bukan m_fCurrentHeading
        b.at = axes_of(p->GetMatrix());
        if (c)
        {
            b.vehicle = (int16_t)game::vehicle_id_of(c);
            b.seat = c->pDriver == p ? 0 : -1;
            for (int k = 0; k < 8; ++k)
                if (c->pPassengers[k] == p)
                    b.seat = (int16_t)(k + 1);
        }
        b.weapon = (uint8_t)p->GetWeapon()->m_eWeaponType;
        b.ducks = p->m_nPedFlags.bIsDucking;
        b.jumps = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_JUMP) != NULL;
        b.aims = in->GetTaskUseGun() != NULL && !b.jumps;  // semasa melompat task tu tersimpan, tak nampak
        b.reloads = p->GetWeapon()->m_eState == WEAPONSTATE_RELOADING;  // senjata tak menunjuk ke mana-mana
        static bool Held = false;
        if (i == line::Me)
            Held = in->GetTaskUseGun() && (Held || Hand.aim), b.lowers = Held && !Hand.aim;
        b.fights = in->GetTaskFighting() != NULL;
        b.burns = p->m_pFire != NULL;
        b.goggles = p->m_pGogglesClump != NULL;
        b.enters = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER) ||
                   in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER);
        b.exits = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR) != NULL;
        b.down = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_FALL_AND_GET_UP) != NULL;
        for (const AnimationId id : {ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST, ANIM_STD_STARTWALK, ANIM_STD_WEAPON_FWD, ANIM_STD_WEAPON_BACK, ANIM_STD_WEAPON_LEFT, ANIM_STD_WEAPON_RIGHT})
            if (CAnimBlendAssociation *a = p->GetRwObject() ? RpAnimBlendClumpGetAssociation((RpClump *)p->GetRwObject(), id) : NULL)
                b.steps = b.steps || (a->IsFlagSet(ABA_FLAG_ISPLAYING) && a->GetBlendAmount() > 0.3f);
        if (getenv("LOOKS_TASKS") && std::fmod(line::Now, 1000.0) < 16.0)
        {
            printf("TASKS phone %d ped %d at %.0f moving list %d static %d:", line::Me, i, line::Now, p->m_pMovingListNode != NULL, (int)p->GetIsStatic());
            for (int k = 0; k < CTaskManager::TASK_PRIORITY_MAX; ++k)
                for (CTask *t = in->GetTaskManager()->GetTask(k); t; t = t->GetSubTask())
                {
                    printf(" %d/%d", k, t->GetTaskType());
                    if (t->GetTaskType() == CTaskTypes::TASK_SIMPLE_CAR_DRIVE)
                    {
                        CTaskSimpleCarDrive *drive = (CTaskSimpleCarDrive *)t;
                        printf("(first %d added %d passenger %d state %d)", drive->m_bFirstTime, drive->m_bAddedPassengerAnim, drive->m_pTargetVehicle ? (int)drive->m_pTargetVehicle->IsPassenger(p) : -1, (int)p->GetPedState());
                    }
                }
            for (int k = 0; k < CTaskManager::TASK_SECONDARY_MAX; ++k)
                if (CTask *t = in->GetTaskManager()->GetTaskSecondary(k))
                    printf(" +%d/%d", k, t->GetTaskType());
            printf(" weapon %d state %d\n", (int)p->GetWeapon()->m_eWeaponType, (int)p->GetPedState());
        }
        if (getenv("LOOKS_BURNS") && f.count.load() > 1 && f.views[f.count.load() - 1].body[i].burns != b.burns)
            printf("BURNS phone %d ped %d at %.0f: %d (health %.0f)\n", line::Me, i, line::Now, (int)b.burns, p->m_nHealth);
        if (getenv("LOOKS_GUN"))  // setiap kali task senjata berubah
        {
            static std::string Before[2];
            char now[120] = "no gun task";
            if (const CTaskSimpleUseGun *gun = in->GetTaskUseGun())
                snprintf(now, sizeof(now), "last %d next %d anim %d%s%s finished %d", gun->m_nLastCommand, gun->m_nNextCommand, gun->m_pAnim ? gun->m_pAnim->GetAnimId() : -1,
                         gun->m_pAnim && gun->m_pAnim->IsFlagSet(ABA_FLAG_ISPLAYING) ? " plays" : "", gun->m_pAnim && gun->m_pAnim->GetBlendDelta() < 0.0f ? " fades" : "", (int)gun->m_bIsFinished);
            if (Before[i] != now)
                printf("GUN phone %d ped %d at %.0f: %s\n", line::Me, i, line::Now, now);
            Before[i] = now;
        }
        b.life = p->m_nHealth;
        b.health = std::min((float)p->m_nHealth, 100.0f);  // sync bawa paling banyak 100
        b.armour = p->m_nArmour;
        // tembakan sendiri = peluru yang berkurang; orang lain = kilat muncung yang nampak
        static int LastAmmo = 0, LastGun = 0;
        if (i == line::Me)
        {
            const int ammo = p->GetWeapon()->m_eWeaponType >= WEAPONTYPE_PISTOL ? (int)p->GetWeapon()->m_nAmmoTotal : 0;
            const int gun = (int)p->GetWeapon()->m_eWeaponType;
            if (ammo && gun == LastGun && ammo < LastAmmo && LastAmmo - ammo < 50 && !sprays(gun))
            {
                Shots[i] += LastAmmo - ammo;
                if (getenv("LOOKS_GUN"))
                    printf("GUN phone %d ped %d at %.0f: shot %d with weapon %d\n", line::Me, i, line::Now, Shots[i], (int)p->GetWeapon()->m_eWeaponType);
            }
            LastAmmo = ammo;
            LastGun = gun;
        }
        b.shots = Shots[i];
        b.spray = Spray[i];
        const int32_t who = i == line::Me ? game::LocalPed : i;
        for (size_t k = 0; k < sizeof(Specials) / sizeof(*Specials); ++k)
            b.special |= game::special_has(who, Specials[k].action) ? 1u << k : 0;
        // animasi bernama yang nampak: yang ditahan di bingkai akhirnya kekal selepas tasknya habis
        float strongest = 0.3f;
        for (CAnimBlendAssociation *a = p->GetRwObject() ? RpAnimBlendClumpGetFirstAssociation((RpClump *)p->GetRwObject()) : NULL; a; a = RpAnimBlendGetNextAssociation(a))
            if (a->GetAnimGrp() < 0 && a->GetBlendAmount() > strongest)
                strongest = a->GetBlendAmount(), b.anim = a->GetAnimHashKey();
        const CTaskSimpleHoldEntity *hand = in->GetTaskHold(true);
        b.holds = hand && hand->m_pHoldEntity ? (int16_t)hand->m_pHoldEntity->GetModelIndex() : 0;
        for (int k = CPools::GetObjectPool().GetSize() - 1; Chutes && k >= 0 && !b.chute; --k)
            if (CObject *o = CPools::GetObjectPool().GetSlot(k))
                b.chute = o->GetModelIndex() == ParachuteModel && o->m_pAttachToEntity == p && o->m_nFlags.bIsVisible;
        if (CTaskSimpleUseGun *gun = in->GetTaskUseGun())
        {
            CVector aim = TheCamera.Cams[TheCamera.ActiveCam].Front, from;
            if (i != line::Me)
                aim = gun->m_vecCoords - (p->GetPosition() + CVector(0.0f, 0.0f, 0.7f));
            else if (!TheCamera.Using1stPersonWeaponMode())  // silang bidik di skrin sendiri
            {
                TheCamera.Find3rdPersonCamTargetVector(50.0f, p->GetPosition() + CVector(0.0f, 0.0f, 0.7f), from, aim);
                aim -= p->GetPosition() + CVector(0.0f, 0.0f, 0.7f);
            }
            aim.Normalise();
            b.aim_x = aim.x;
            b.aim_y = aim.y;
            b.aim_z = aim.z;
        }
    }
    for (int i = 0; i < Cars; ++i)
    {
        Car &c = v.car[i];
        CVehicle *g = game::vehicle_of((uint16_t)(i + 1));
        c.driver = -1;
        if (!g)
            continue;
        c.there = true;
        film_car(g, c.looks);
        c.x = g->GetPosition().x;
        c.y = g->GetPosition().y;
        c.z = g->GetPosition().z;
        c.at = axes_of(g->GetMatrix());
        c.health = g->m_nHealth;
        c.horn = HornSounds[i];
        c.siren = g->m_nVehicleFlags.bSirenOrAlarm;
        if (g->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
        {
            c.flames = ((CAutomobile *)g)->m_fxSysEngFire != NULL;
            CDamageManager &d = ((CAutomobile *)g)->Damage;
            for (int k = 0; k < 6; ++k)
                c.damage = c.damage * 5u + (uint32_t)d.GetDoorStatus((eDoors)k);
            for (int k = 0; k < 7; ++k)
                c.damage = c.damage * 5u + (uint32_t)d.GetPanelStatus(k);
            for (int k = 0; k < 4; ++k)
                c.damage = c.damage * 5u + (uint32_t)d.GetWheelStatus(k) * 3u + (uint32_t)d.GetLightStatus((eLights)k);
        }
        if (getenv("LOOKS_DAMAGE") && f.count.load() > 1)
        {
            const Car &before = f.views[f.count.load() - 1].car[i];
            if (before.damage != c.damage || std::fabs(before.health - c.health) > 20.0f || before.flames != c.flames)
            {
                printf("DAMAGE phone %d car %d at %.0f: health %.1f, burning %d, status %d, doors", line::Me, i + 1, line::Now, c.health, (int)c.flames, (int)g->GetStatus());
                for (int k = 0; k < 6 && g->GetBaseVehicleType() == VEHICLE_TYPE_CAR; ++k)
                    printf(" %d", (int)((CAutomobile *)g)->Damage.GetDoorStatus((eDoors)k));
                printf(", panels");
                for (int k = 0; k < 7 && g->GetBaseVehicleType() == VEHICLE_TYPE_CAR; ++k)
                    printf(" %d", (int)((CAutomobile *)g)->Damage.GetPanelStatus(k));
                printf(", wheels");
                for (int k = 0; k < 4 && g->GetBaseVehicleType() == VEHICLE_TYPE_CAR; ++k)
                    printf(" %d", (int)((CAutomobile *)g)->Damage.GetWheelStatus(k));
                printf("\n");
            }
        }
        const CVehicle *cab = g->m_pTowingVehicle ? g->m_pTowingVehicle : g;  // treler dikawal pemandu lori
        while (cab->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN && ((const CTrain *)cab)->pLinkedToForward)
            cab = ((const CTrain *)cab)->pLinkedToForward;  // gerabak dikawal pemandu lokomotif
        for (int k = 0; k < 2; ++k)
            if (cab->pDriver && cab->pDriver == body_of(k) && cab->pDriver->IsAlive())  // mayat tak memandu: kereta itu dihantar orang lain
                c.driver = (int16_t)k;
    }
    if (CObject *lift = game::object_entity(5))
        v.lift = lift->GetPosition();
    v.eye = TheCamera.Cams[TheCamera.ActiveCam].Source;
    v.front = TheCamera.Cams[TheCamera.ActiveCam].Front;
    f.count.store(n + 1, std::memory_order_release);
}

constexpr int BlastSlots = 16;  // CExplosion::aExplosions
static void film_blasts()  // letupan baru sejak frame lepas
{
    static UInt8 Before[BlastSlots];
    static CVector Where[BlastSlots];
    Blasts &all = Shared->blasts[line::Me];
    for (int i = 0; i < BlastSlots; ++i)
    {
        const UInt8 now = CExplosion::GetExplosionActiveCounter((UInt8)i);
        const CVector at = CExplosion::GetExplosionPosition((UInt8)i);
        if (now && (!Before[i] || (at - Where[i]).Magnitude() > 0.01f) && all.count < 64)
            all.all[all.count++] = {line::Now, at, (int)CExplosion::GetExplosionType((UInt8)i)};
        Before[i] = now;
        Where[i] = at;
    }
}

// SA-MP PC: medan animasi 207 = animasi terakhir yang GTA mulakan pada pemainnya (CAnimManager::AddAnimation / BlendAnimation),
// walaupun ia sudah habis. Bait delta = kelajuan campurannya (two_phones.wrap)
static bool PcNames;
static void started(const RpClump *clump, int group, int id, float delta)
{
    if (!PcNames || !Own || clump != (RpClump *)Own->GetRwObject() || (!group && id == ANIM_STD_FACIAL_TALKING))
        return;
    static std::map<uint32, uint16_t> ids;
    if (ids.empty())
        for (uint16_t i = 1; i <= mcsamp::AnimCount; ++i)
            ids.emplace(CKeyGen::GetUppercaseKey(strchr(mcsamp::AnimNames[i], ':') + 1), i);
    CAnimBlendStaticAssociation *a = CAnimManager::GetAnimAssociation((AssocGroupId)group, (AnimationId)id);
    const auto known = a && a->GetAnimHierarchy() ? ids.find(a->GetAnimHashKey()) : ids.end();
    if (known == ids.end())
        return;
    const uint32_t value = known->second | (0x8000u | (uint8_t)(int)delta) << 16;
    if (getenv("LOOKS_NAMES") && value != line::PcAnimation)
        printf("NAME %.0f %s: %s %.0f\n", line::Now, line::Me ? "Bob" : "Ali", mcsamp::AnimNames[known->second], delta);
    line::PcAnimation = value;
}
extern "C" {
CAnimBlendAssociation *__real__ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf(RpClump *, AssocGroupId, AnimationId, float);
CAnimBlendAssociation *__wrap__ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf(RpClump *clump, AssocGroupId group, AnimationId id, float delta)
{
    started(clump, group, id, delta);
    return __real__ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf(clump, group, id, delta);
}
CAnimBlendAssociation *__real__ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId(RpClump *, AssocGroupId, AnimationId);
CAnimBlendAssociation *__wrap__ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId(RpClump *clump, AssocGroupId group, AnimationId id)
{
    started(clump, group, id, (float)((line::PcAnimation >> 16) & 0xFF));
    return __real__ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId(clump, group, id);
}
}

static std::function<void(int)> AfterPhysics;

// ---- satu frame telefon, turutan CGame::Process
static void body_steps(CPed *ped, int ms)  // langkah animasi yang sedang main (tiada fail data animasi)
{
    if (!ped->GetRwObject())
        return;
    const struct
    {
        AnimationId id;
        float right, forward;  // m/s
    } steps[] = {{ANIM_STD_WALK, 0.0f, 1.4f},           {ANIM_STD_RUN, 0.0f, 4.2f},          {ANIM_STD_RUNFAST, 0.0f, 6.4f},
                 {ANIM_STD_WEAPON_FWD, 0.0f, 2.2f},     {ANIM_STD_WEAPON_BACK, 0.0f, -2.2f}, {ANIM_STD_WEAPON_LEFT, -2.2f, 0.0f},
                 {ANIM_STD_WEAPON_RIGHT, 2.2f, 0.0f},   {ANIM_SWIM_BREAST, 0.0f, 1.6f},      {ANIM_SWIM_CRAWL, 0.0f, 3.2f},
                 {ANIM_SWIM_UWATER, 0.0f, 2.6f},        {ANIM_STD_WEAPON_CROUCH_FWD, 0.0f, 1.2f}, {ANIM_STD_WEAPON_CROUCH_BACK, 0.0f, -1.0f},
                 {ANIM_STD_WEAPON_CROUCH_LEFT, -2.4f, 0.0f}, {ANIM_STD_WEAPON_CROUCH_RIGHT, 2.4f, 0.0f}};
    CVector2D speed(0.0f, 0.0f);
    for (const auto &s : steps)
        if (CAnimBlendAssociation *a = RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), s.id))
            if (a->IsFlagSet(ABA_FLAG_ISPLAYING))
            {
                speed.x += s.right * a->GetBlendAmount() * a->GetSpeed();
                speed.y += s.forward * a->GetBlendAmount() * a->GetSpeed();
            }
    // AnimBlendUpdate.cpp: animasi separa yang memegang seluruh badan (batuk, letih, jatuh, bangun) mengecilkan yang lain
    float left = 1.0f;
    for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation((RpClump *)ped->GetRwObject(), ABA_FLAG_ISPARTIAL); a; a = RpAnimBlendGetNextAssociation(a, ABA_FLAG_ISPARTIAL))
        if (a->GetAnimGrp() == ANIM_STD_PED && (a->GetAnimId() == ANIM_STD_IDLE_TIRED || (a->GetAnimId() >= ANIM_STD_KO_FRONT && a->GetAnimId() <= ANIM_STD_HIGHIMPACT_RIGHT) ||
                                                (a->GetAnimId() >= ANIM_STD_GET_UP && a->GetAnimId() <= ANIM_STD_GET_UP_FRONT)))
            left -= a->GetBlendAmount();
    left = std::max(left, 0.0f);
    ped->m_extractedVelocity = CVector2D(speed.x * left * ms / 1000.0f, speed.y * left * ms / 1000.0f);
}

static void watch();
// Hujung laras Rhino: bingkai bahagian kereta di sini tak ikut keretanya (CVehicle::PreRender + RenderWare yang menggerakkannya)
static void barrels()
{
    for (int i = 0; i < Cars; ++i)
    {
        CVehicle *v = game::vehicle_of((uint16_t)(i + 1));
        if (!v || v->GetModelIndex() != MODEL_RHINO)
            continue;
        CAutomobile *a = (CAutomobile *)v;
        const float turn = a->GunOrientation, length = 4.344f;  // vecBARREL_END - vecTURRET_CENTRE
        const CVector end = v->GetMatrix() * CVector(-std::sin(turn) * length, std::cos(turn) * length - 1.394f, 1.97f);
        RwV3d &at = a->m_aCarNodes[CAR_MISC_C]->ltm.pos;
        at.x = end.x, at.y = end.y, at.z = end.z;
    }
}

static void frame(int ms)
{
    for (int i = 0; i < 2; ++i)
        if (line::Now - SprayTime[i] > 100.0)
            Spray[i] = CVector(0.0f, 0.0f, 0.0f);
    line::Now += ms;
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += ms;
    CTimer::m_FrameCounter++;
    CTimer::ms_fTimeStep = ms / 20.0f;
    line::deliver();
    mc_samp_every_frame();
    run_parachute_script(ms);
    for (int id = 0; id < 2; ++id)
        if (CPed *p = body_of(id))
        {
            for (int i = 0; i < MAX_PED_NODES; ++i)
                p->m_aPedFrames[i] = &Bones[i];
            body_steps(p, ms);
        }
    for (int i = 0; i < Cars; ++i)  // apa yang bunyi GTA baca di awal ProcessControl
    {
        CVehicle *v = game::vehicle_of((uint16_t)(i + 1));
        HornSounds[i] = v && v->m_cHorn != 0;
    }
    barrels();
    CWorld::Process();
    if (AfterPhysics)
        AfterPhysics(ms);
    TheCamera.Process();
    gFireManager.Update();
    CExplosion::Update();
    film_blasts();
    CWeapon::UpdateWeapons();
    CProjectileInfo::Update();
    CWaterCannons::Update();
    mc_samp_after_game_process();
    CWorld::ProcessPedsAfterPreRender();  // tembakan sebenar keluar di sini
    if (Chutes)
        draw_parachutes();
    film();
    watch();
    Shared->line.clock[line::Me].store(line::Now, std::memory_order_release);
}

static void watch()  // MC_WATCH
{
    static const char *const wish = getenv("MC_WATCH");
    char eye[8], who[8];
    double from, to;
    if (!wish || sscanf(wish, "%7s %7s %lf %lf", eye, who, &from, &to) != 4 || strcmp(eye, line::Me ? "Bob" : "Ali") || line::Now < from || line::Now > to)
        return;
    CPed *p = body_of(strcmp(who, "Ali") ? 1 : 0);
    if (!p)
        return;
    std::string text;
    char part[160];
    const auto add = [&](const char *format, auto... values) {
        snprintf(part, sizeof(part), format, values...);
        text += part;
    };
    const CVector at = p->GetPosition(), speed = p->m_vecMoveSpeed * 50.0f;
    add("WATCH %.0f %s: %.2f %.2f %.2f speed %.1f %.1f %.1f heading %.2f wants %.2f move %d", line::Now, who, at.x, at.y, at.z, speed.x, speed.y, speed.z, p->m_fCurrentHeading,
        p->m_fDesiredHeading, (int)p->GetMoveState());
    add(" | stands %d was %d on %p collides %d gravity %d skip line %d half speed %d attached %d head stuck %d", (int)p->GetIsStanding(), (int)p->GetWasStanding(), (void *)p->m_pGroundPhysical,
        (int)p->GetUsesCollision(), (int)p->m_nPhysicalFlags.bDoGravity, (int)p->m_nPhysicalFlags.bSkipLineCol, (int)p->m_nPhysicalFlags.bHalfSpeedCollision, p->m_pAttachToEntity != NULL,
        (int)p->m_nPedFlags.bHeadStuckInCollision);
    CTaskManager *m = p->GetPedIntelligence()->GetTaskManager();
    add(" passes through %p static %d waits for ground %d in vehicle %d of %p", (void *)p->m_pNOCollisionVehicle, (int)p->GetIsStatic(), (int)p->m_nFlags.bIsStaticWaitingForCollision,
        (int)p->m_nPedFlags.bInVehicle, (void *)p->m_pMyVehicle);
    add(" | tasks");
    for (int i = 0; i < CTaskManager::TASK_PRIORITY_MAX; ++i)
        for (CTask *t = m->GetTask(i); t; t = t->GetSubTask())
            add(" %s%d", t == m->GetTask(i) ? "p" : ">", (int)t->GetTaskType());
    for (int i = 0; i < CTaskManager::TASK_SECONDARY_MAX; ++i)
        if (CTask *t = m->GetTaskSecondary(i))
            add(" s%d:%d", i, (int)t->GetTaskType());
    add(" | animations");
    for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation((RpClump *)p->m_pRwObject); a; a = RpAnimBlendGetNextAssociation(a))
        add(" %d %.2f %+.1f t%.2f", (int)a->GetAnimId(), a->GetBlendAmount(), a->GetBlendDelta(), a->GetCurrentTime());
    for (uint16_t car = 1; car <= 2; ++car)  // pintu yang GTA kira sedang dipakai orang
        if (const CVehicle *v = mcsamp::game::vehicle_of(car))
            if (v->m_nGettingInFlags || v->m_nGettingOutFlags || v->m_nNumGettingIn)
                add(" | car %u: getting in %d through %d, out through %d", (unsigned)car, (int)v->m_nNumGettingIn, (int)v->m_nGettingInFlags, (int)v->m_nGettingOutFlags);
    printf("%s\n", text.c_str());
}

// surat yang sampai sebelum hujung frame ni dihantar paling lewat `lag` lebih awal: telefon lain mesti sudah sampai situ
static void wait_for_other(int ms)
{
    const double need = line::Now + ms - line::net.lag;
    while (Shared->line.clock[1 - line::Me].load(std::memory_order_acquire) < need && !Shared->line.gone[1 - line::Me].load())
        usleep(20);
}

// landasan keretapi tanpa data/paths/tracks*.dat: bulatan 300 m di timur, titik paling barat (1100, 1016)
u_native CFileMgr::LoadFile(const char *name, uint8 *data, int32 size, const char *)
{
    const int Nodes = 96;
    int n = snprintf((char *)data, size, "%d\n", Nodes);
    for (int i = 0; i < Nodes && strstr(name, "tracks"); ++i)
    {
        const float a = 6.2831853f * i / Nodes;
        n += snprintf((char *)data + n, size - n, "%.3f %.3f %.3f 0\n", 1400.0f - 300.0f * std::cos(a), 1016.0f + 300.0f * std::sin(a), 21.0f);
    }
    return n;
}
CPed *CPopulation::AddPedInCar(CVehicle *, bool, Int32, int32, bool, bool)  // pemandu AI: jambatan buang dia terus
{
    return NULL;
}

// jetpack di belakang ped, senjata di tangan
static std::map<const RpClump *, CClumpModelInfo *> ClumpModel;
RwObject *CClumpModelInfo::CreateInstance()
{
    RpClump *c = new_clump();
    ClumpModel[c] = this;
    return (RwObject *)c;
}
CClumpModelInfo *CVisibilityPlugins::GetClumpModelInfo(RpClump *c)
{
    return ClumpModel[c];
}

// tumbukan tanpa data/melee.dat: setiap set kena pada 0.2 s, 0.7 m di depan, angka bulat
static void start_fists()
{
    for (tMeleeComboSet &c : CTaskSimpleFight::m_aComboData)
    {
        memset((void *)&c, 0, sizeof(c));
        const int style = (int)(&c - CTaskSimpleFight::m_aComboData);
        c.nAnimGroup = (AssocGroupId)(ANIM_MELEE_UNARMED_1 + (style < 4 ? style : 0));  // biasa, tinju, kung fu, lutut
        c.fGroupRange = 1.6f;
        for (int i = 0; i < 5; ++i)
        {
            c.aFireTime[i] = 0.2f;
            c.aComboTime[i] = 0.4f;
            c.aRadius[i] = 0.4f;
            c.aHitLevel[i] = MHIT_LEVEL_HIGH;
            c.aDamage[i] = 8;
        }
        c.aBlockLoopStart = 0.2f;
        c.aBlockLoopEnd = 0.4f;
        c.nFlags = 0x60f;
    }
    for (int type = WEAPONTYPE_UNARMED; type <= WEAPONTYPE_CANE; ++type)
        CWeaponInfo::GetWeaponInfo((eWeaponType)type, WEAPONSKILL_STD)->m_defaultCombo = MCOMBO_UNARMED_1;
    for (CVector &at : CTaskSimpleFight::m_aHitOffset)
        at = CVector(0.0f, 0.7f, 0.0f);
}

static const char *Program;
static void crashed(int number)
{
    void *at[60];
    const int n = backtrace(at, 60);
    char text[3000];
    int used = snprintf(text, sizeof(text), "addr2line -Cfpse %s", Program);
    for (int i = 2; i < n && used < (int)sizeof(text) - 24; ++i)
        used += snprintf(text + used, sizeof(text) - used, " %p", (void *)((char *)at[i] - 1));
    printf("%s's phone: %s at %.0f ms\n", line::Me ? "Bob" : "Ali", strsignal(number), line::Now);
    if (system(text) != 0)
        printf("%s\n", text);
    Shared->line.gone[line::Me].store(1);
    signal(number, SIG_DFL);
    raise(number);
}

// ---------------------------------------------------------------- babak

static const float FloorTop = 20.0f;
static const int Ali = 0, Bob = 1;
static double Before;  // masa frame lepas
static bool Paused, WasPaused;  // app di latar: tiada frame, tiada paket
static bool at(double when)
{
    return Before < when && when <= line::Now;
}
static bool between_ms(double a, double b)
{
    return line::Now >= a && line::Now < b;
}

// kayu bedik ke arah dunia ni (kamera di mana pun); push 0..1
static void walk(float heading, float push = 1.0f)
{
    const float a = -(heading + TheCamera.Orientation);
    Hand.ud = (int)(-128.0f * push * std::cos(a));
    Hand.lr = (int)(128.0f * push * std::sin(a));
}
static void walk_to(const CVector &goal, float push = 1.0f)
{
    const CVector way = goal - FindPlayerPed(-1)->GetPosition();
    walk(std::atan2(-way.x, way.y), push);
}

// jari memusing kamera sampai silang bidik kena titik ni
static void aim_at(const CVector &goal)
{
    CVector from, to;
    TheCamera.Find3rdPersonCamTargetVector(30.0f, FindPlayerPed(-1)->GetPosition() + CVector(0.0f, 0.0f, 0.7f), from, to);
    CVector have = to - from;
    if (TheCamera.Using1stPersonWeaponMode())  // teropong: silang di tengah skrin
        from = TheCamera.Cams[TheCamera.ActiveCam].Source, have = TheCamera.Cams[TheCamera.ActiveCam].Front;
    const CVector want = goal - from;
    const float yaw = CGeneral::LimitRadianAngle(std::atan2(-want.x, want.y) - std::atan2(-have.x, have.y));
    const float pitch = std::atan2(want.z, want.Magnitude2D()) - std::atan2(have.z, have.Magnitude2D());
    Finger = CVector2D(std::min(std::max(yaw * -240.0f, -60.0f), 60.0f), std::min(std::max(pitch * -400.0f, -60.0f), 60.0f));
}

// brek sampai berhenti (bukan undur)
static void note(const char *deed)  // apa yang dia buat (permainan rawak), atau perintah server (own_orders)
{
    Deeds &d = Shared->deeds[line::Me];
    if (d.count < (int)(sizeof(d.all) / sizeof(*d.all)))
        d.all[d.count++] = {line::Now, deed};
}
static void stop_car()
{
    CVehicle *v = FindPlayerPed(-1)->m_pMyVehicle;
    if (!v)
        return;
    const float speed = DotProduct(v->m_vecMoveSpeed, v->GetMatrix().GetForward());
    Hand.brake = speed > 0.02f ? 255 : 0;
    Hand.gas = speed < -0.02f ? 255 : 0;
    Hand.hand = std::fabs(speed) <= 0.02f ? 255 : 0;
}

static void make_wall(float x, float y, float floor)  // 20 x 1 m, tinggi 4 m, melintang
{
    CBuilding *b = new CBuilding();
    b->SetModelIndexNoCreate(3002);
    b->SetPosition(CVector(x, y, floor));
    CWorld::Add(b);
}

struct Story
{
    const char *name;
    float seconds;
    std::function<void()> script;  // sebelum setiap frame, dua-dua telefon
    std::vector<std::pair<double, double>> skip;  // server sendiri memindahkan benda di sini: tak dibanding
    float slack = 0.0f;                           // ms tambahan, lewat atau awal, sebelum keadaan ya / tidak dikira salah
    struct Limits  // m, darjah; didarab dengan kelonggaran talian (Run::allow)
    {
        float foot = 0.5f, foot_most = 2.0f, car = 0.6f, car_most = 1.6f, angle = 2.0f, aim = 3.0f, doors = 900.0f;  // doors: ms; pintu yang dibuka di satu telefon sampai ke yang lain selepas lag, dan itu dikira setiap kali
        float stalled = 0.0f;  // ms keadaan salah tambahan bila talian tersekat setengah saat
    } limits;
};
struct Run
{
    const line::Net &net;
    int ali, bob;  // ms setiap frame
    float allow;
};

// Kenderaan yang Ali pandu ikut laluan yang diketahui (fizik terbang / berlayar perlukan data kenderaan sebenar; yang diuji di sini
// ialah apa yang dihantar dan apa yang orang lain nampak). Kedudukan ditulis lepas fizik GTA, macam hasil fizik tu sendiri.
struct Way
{
    CVector pos;
    float heading, pitch, roll;
};
typedef std::function<Way(float)> Route;  // saat -> tempat
static void axes(const Way &w, CMatrix &m)
{
    m.SetRotateY(w.roll);
    m.RotateX(w.pitch);
    m.RotateZ(w.heading);
}
static void guide(uint16_t id, const Route &route, double from)
{
    if (line::Now < from)
        return;
    AfterPhysics = [id, route, from](int ms) {
        CVehicle *v = game::vehicle_of(id);
        if (!v || !v->pDriver)
            return;
        const float t = (float)(line::Now - from) / 1000.0f, step = 0.02f;  // 1 frame GTA = 20 ms
        const Way now = route(t), before = route(std::max(t - step, 0.0f));
        CMatrix &m = v->GetMatrix(), old;
        axes(before, old);
        axes(now, m);
        v->SetPosition(now.pos);
        v->UpdateRwMatrix();
        v->SetIsStatic(false);
        v->SetMoveSpeed(now.pos - before.pos);
        mcsamp::Vec turn;
        mcsamp::turn_between(axes_of(old), axes_of(m), turn);
        v->SetTurnSpeed(turn.x, turn.y, turn.z);
        (void)ms;
    };
}

static void meet(const CVector &ali, const CVector &bob)
{
    const CVector &mine = line::Me == Ali ? ali : bob, &other = line::Me == Ali ? bob : ali;
    line::spawn_me(mine.x, mine.y, mine.z, 0.0f);
    line::stream_player(1 - line::Me, other.x, other.y, other.z, 0.0f);
}

static bool play(const Story &s, const line::Net &net, int ali_ms, int bob_ms)
{
    if (Shared)
        munmap(Shared, sizeof(World));
    Shared = (World *)mmap(NULL, sizeof(World), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    line::shared = &Shared->line;
    pid_t child[2];
    for (int who = 0; who < 2; ++who)
    {
        child[who] = fork();
        if (child[who])
            continue;
        alarm(240);
        for (int sig : {SIGSEGV, SIGBUS, SIGABRT, SIGFPE, SIGILL, SIGALRM})
            signal(sig, crashed);
        line::net = net;
        line::Now = 0.0;
        LogClock = &line::Now;
        LogName = who ? "Bob" : "Ali";
        line::CjWalk = strstr(s.name, "like CJ") != NULL;
        PcNames = strstr(net.name, "PC") != NULL;
        line::start(who, who ? "Bob" : "Ali", true);
        const int ms = who ? bob_ms : ali_ms;
        Before = -1.0;
        while (line::Now < s.seconds * 1000.0)
        {
            wait_for_other(ms);
            LastHand = Hand;
            Hand = Hands();
            FreeAim = true;
            AfterPhysics = nullptr;
            Finger = CVector2D(0.0f, 0.0f);
            WasPaused = Paused;
            Paused = false;
            s.script();
            CPad::GetPad(0)->NewState.RightStickY = (int16)Hand.arm;
            MobileSettings::settings[MS_Targeting].value = FreeAim ? MobileSettings::TM_FREE_AIM : MobileSettings::TM_LOCK_ON;
            Before = line::Now;
            if (Paused)
            {
                if (!WasPaused)
                    mc_samp_app_left();
                line::Now += ms;
                BootAhead += ms;
                Shared->line.clock[line::Me].store(line::Now, std::memory_order_release);
            }
            else
                frame(ms);
        }
        memcpy(Shared->sent[who], line::Sent, sizeof(line::Sent));
        Shared->given[who] = line::Given;
        Shared->taken[who] = line::Taken;
        Shared->line.gone[who].store(1);
        fflush(stdout);
        _exit(0);
    }
    bool ok = true;
    for (int who = 0; who < 2; ++who)
    {
        int status = 0;
        waitpid(child[who], &status, 0);
        ok = ok && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }
    return ok;
}

// ---------------------------------------------------------------- banding

struct Pose
{
    bool there;
    CVector pos;
    float heading;
    mcsamp::Axes at;
};
typedef std::function<Pose(const View &)> Look;

static const View &view_at(int phone, double t, int *index = NULL)
{
    const Film &f = Shared->film[phone];
    int lo = 0, hi = f.count.load() - 1;
    while (lo < hi)
    {
        const int mid = (lo + hi + 1) / 2;
        if (f.views[mid].t <= t)
            lo = mid;
        else
            hi = mid - 1;
    }
    if (index)
        *index = lo;
    return f.views[lo];
}

static Pose pose_at(int phone, double t, const Look &look)
{
    int i = 0;
    const View &a = view_at(phone, t, &i);
    Pose p = look(a);
    if (i + 1 < Shared->film[phone].count.load())
    {
        const View &b = Shared->film[phone].views[i + 1];
        const Pose q = look(b);
        const float k = (float)std::min(std::max((t - a.t) / (b.t - a.t), 0.0), 1.0);
        if (p.there && q.there)
        {
            p.pos = p.pos + (q.pos - p.pos) * k;
            if (k > 0.5f)
                p.heading = q.heading, p.at = q.at;
        }
    }
    return p;
}

struct Result
{
    int n = 0;
    float away = 0, p95 = 0, most = 0, height = 0, angle = 0, angle_most = 0, jerk = 0, jerk_most = 0;
    float level_ms = 0, level = 0;  // berdiri diam di kedua-dua telefon, tapi kakinya lain tinggi: paling lama, dan berapa
    double worst_at = 0, jerk_at = 0, level_at = 0;
};

// telefon `eye` tengok sesuatu yang dikawal telefon `real`
static const Story *Told;
static bool skipped(double t)
{
    for (const auto &w : Told->skip)
        if (t >= w.first && t <= w.second)
            return true;
    return false;
}
static Result compare(int real, int eye, float lag, const Look &look, double from, double to, bool whole_axes)
{
    Result r;
    std::vector<float> all;
    const Film &f = Shared->film[eye];
    CVector last_step(0, 0, 0), last_real(0, 0, 0);
    bool warm = false;
    double squares = 0.0, still = 0.0;
    for (int i = 1; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        if (v.t < from || v.t > to || skipped(v.t))
        {
            warm = false;
            continue;
        }
        const Pose seen = look(v), before = look(f.views[i - 1]);
        const double ms = v.t - f.views[i - 1].t;
        const Pose truth = pose_at(real, v.t - lag, look), truth_before = pose_at(real, v.t - ms - lag, look);
        if (!seen.there || !before.there || !truth.there || !truth_before.there)
        {
            warm = false;
            continue;
        }
        const float away = (seen.pos - truth.pos).Magnitude();
        r.away += away;
        if (away > r.most)
            r.most = away, r.worst_at = v.t;
        r.height = std::max(r.height, std::fabs(seen.pos.z - truth.pos.z));
        const bool stands = (seen.pos - before.pos).Magnitude() < 0.002f && (truth.pos - truth_before.pos).Magnitude() < 0.002f;
        still = stands && std::fabs(seen.pos.z - truth.pos.z) > 0.12f ? still + ms : 0.0;
        if (still > r.level_ms)
            r.level_ms = (float)still, r.level = seen.pos.z - truth.pos.z, r.level_at = v.t;
        all.push_back(away);
        const float angle = whole_axes ? degrees_between(seen.at, truth.at) : std::fabs(CGeneral::LimitRadianAngle(seen.heading - truth.heading)) * 57.29578f;
        r.angle += angle;
        r.angle_most = std::max(r.angle_most, angle);
        const CVector step = (seen.pos - before.pos) * (float)(1.0 / ms), real_step = (truth.pos - truth_before.pos) * (float)(1.0 / ms);  // m / ms
        if (warm)
        {
            const float jerk = ((step - last_step) - (real_step - last_real)).Magnitude() * 1000.0f;  // perubahan laju yang tak betul, m/s
            squares += jerk * jerk;
            if (jerk > r.jerk_most)
                r.jerk_most = jerk, r.jerk_at = v.t;
        }
        last_step = step;
        last_real = real_step;
        warm = true;
        ++r.n;
    }
    if (!r.n)
        return r;
    r.away /= r.n;
    r.angle /= r.n;
    r.jerk = (float)std::sqrt(squares / r.n);
    std::sort(all.begin(), all.end());
    r.p95 = all[all.size() * 95 / 100];
    return r;
}

static float Stalled;  // ms: talian teruk tersekat selama ni, jadi setiap perubahan boleh lewat selama tu
static const int Absent = -1000000;  // orang / kereta tu tiada di telefon ni
static const int Either = -1000001;  // belum boleh dibanding di telefon ni
// keadaan ya / tidak atau nombor (senjata, kerusi ...): berapa ms telefon `eye` tunjuk nilai yang tak pernah berlaku di
// telefon `real` dalam tempoh slack yang lepas
static float disagree(int real, int eye, float lag, float slack, const std::function<int(const View &)> &value, double from, double to, double *first = NULL)
{
    float wrong = 0.0f;
    const Film &f = Shared->film[eye], &g = Shared->film[real];
    if (first)
        *first = -1.0;
    for (int i = 1; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        if (v.t < from || v.t > to)
            continue;
        const int seen = value(v);
        if (seen == Absent || seen == Either || skipped(v.t))
            continue;
        int k = 0;
        view_at(real, v.t - lag + Told->slack, &k);
        const auto like = [&value, seen](const View &then) { return value(then) == seen || value(then) == Either; };
        bool same = like(g.views[k]);  // app dijeda: yang terakhir sebelum jeda
        for (--k; k >= 0 && g.views[k].t >= v.t - lag - slack - Told->slack - Stalled - 40.0 && !same; --k)
            same = like(g.views[k]);
        if (same)
            continue;
        wrong += (float)(v.t - f.views[i - 1].t);
        if (first && *first < 0.0)
            *first = v.t;
    }
    return wrong;
}

// Berapa lama badannya menghadap atau condong lebih `most` darjah daripada setiap saat yang hampir di telefonnya sendiri
static float turned_away(int who, int eye, float lag, float slack, float most, double from, double to, double &first, float &worst)
{
    const Film &f = Shared->film[eye], &g = Shared->film[who];
    const auto stands_free = [](const Body &b) { return b.there && b.vehicle < 0 && !b.enters && !b.exits; };
    float wrong = 0.0f;
    worst = 0.0f;
    for (int i = 1; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        const Body &seen = v.body[who];
        if (v.t < from || v.t > to || skipped(v.t) || !stands_free(seen))
            continue;
        int k = 0;
        view_at(who, v.t - lag + Told->slack + 40.0, &k);
        const auto apart = [&](const Body &real) { return stands_free(real) ? degrees_between(real.at, seen.at) : 0.0f; };
        float least = apart(g.views[k].body[who]);  // app dijeda: yang terakhir sebelum jeda
        for (--k; k >= 0 && least > most && g.views[k].t >= v.t - lag - slack - Told->slack - Stalled - 40.0; --k)
            least = std::min(least, apart(g.views[k].body[who]));
        if (least <= most)
            continue;
        if (wrong == 0.0f)
            first = v.t;
        worst = std::max(worst, least);
        wrong += (float)(v.t - f.views[i - 1].t);
    }
    return wrong;
}

// Sama untuk meriam atau pancutan air di atas kenderaannya
static float gun_away(int car, int who, int eye, float lag, float slack, float most, double from, double to, double &first, float &worst)
{
    const Film &f = Shared->film[eye], &g = Shared->film[who];
    float wrong = 0.0f;
    worst = 0.0f;
    for (int i = 1; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        const Car &seen = v.car[car];
        if (v.t < from || v.t > to || skipped(v.t) || !seen.there || seen.driver != who)
            continue;
        int k = 0;
        view_at(who, v.t - lag + Told->slack + 40.0, &k);
        const auto apart = [&](const Car &real) {
            return std::max(std::fabs(CGeneral::LimitRadianAngle((real.looks.gun_turn - seen.looks.gun_turn) / 57.29578f)) * 57.29578f, std::fabs(real.looks.gun_up - seen.looks.gun_up));
        };
        float least = apart(g.views[k].car[car]);
        for (--k; k >= 0 && least > most && g.views[k].t >= v.t - lag - slack - Told->slack - Stalled - 40.0; --k)
            least = std::min(least, apart(g.views[k].car[car]));
        if (least <= most)
            continue;
        if (wrong == 0.0f)
            first = v.t;
        worst = std::max(worst, least);
        wrong += (float)(v.t - f.views[i - 1].t);
    }
    return wrong;
}

// Berapa lama badan dia bergerak di atas kaki tanpa kakinya melangkah, sedangkan di telefon dia sendiri kakinya melangkah
static float slides(int who, int eye, float lag, double from, double to, double &first)
{
    const Film &f = Shared->film[eye];
    const auto walks = [](const Body &b) { return b.there && b.vehicle < 0 && !b.enters && !b.exits && !b.jumps && !b.down; };
    float total = 0.0f;
    for (int i = 1, back = 0; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        while (v.t - f.views[back].t > 200.0)
            ++back;
        const Body &now = v.body[who], &before = f.views[back].body[who], &real = view_at(who, v.t - lag).body[who];
        if (v.t < from || v.t > to || skipped(v.t) || !walks(now) || !walks(before) || now.steps || !walks(real) || !real.steps)
            continue;
        const float away = (CVector(now.x, now.y, 0.0f) - CVector(before.x, before.y, 0.0f)).Magnitude();
        if (away < 0.25f || away > 3.0f)  // perlahan, atau dipindahkan
            continue;
        if (total == 0.0f)
            first = v.t;
        total += (float)(v.t - f.views[i - 1].t);
    }
    return total;
}

static Look body_look(int id)
{
    return [id](const View &v) {
        const Body &b = v.body[id];
        Pose p;
        p.there = b.there;
        p.pos = CVector(b.x, b.y, b.z);
        p.heading = b.heading;
        return p;
    };
}
static Look car_look(int id)
{
    return [id](const View &v) {
        const Car &c = v.car[id - 1];
        Pose p;
        p.there = c.there;
        p.pos = CVector(c.x, c.y, c.z);
        p.heading = 0.0f;
        p.at = c.at;
        return p;
    };
}

static void header()
{
    printf("     %-34s %-12s %4s | %6s %6s %6s %6s %6s | %6s %6s | %6s %6s %6s\n", "what Bob sees", "network", "fps", "away", "95%", "most", "at", "height", "angle", "most", "jerk", "most", "at");
}
static void row(const char *what, const line::Net &net, int ms, const Result &r)
{
    printf("     %-34s %-12s %4d | %6.2f %6.2f %6.2f %6.0f %6.2f | %6.1f %6.1f | %6.2f %6.2f %6.0f\n", what, net.name, 1000 / ms, r.away, r.p95, r.most, r.worst_at, r.height, r.angle, r.angle_most, r.jerk, r.jerk_most, r.jerk_at);
}

static const char *const Names[2] = {"Ali", "Bob"};

// ---- laporan satu larian: jadual (babak dipilih) atau hanya yang melebihi had
static bool Table;
struct Worst
{
    float foot = 0, foot_most = 0, car = 0, car_most = 0;
};
static Worst Good, Bad;  // talian biasa, talian teruk
static std::string RunName;
static void problem(bool wrong, const char *format, ...)
{
    if (!wrong)
        return;
    char text[400];
    va_list a;
    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    check(false, "%s: %s", RunName.c_str(), text);
}

// tempoh salah yang paling lama tanpa putus
struct Stretch
{
    float ms = 0.0f;
    double at = 0.0;
};
template <typename F> static Stretch longest(int eye, F wrong, double after_pause = 0.0)
{
    Stretch best;
    double since = -1.0, back = -1e9;  // telefon ni baru kembali dari latar
    const Film &f = Shared->film[eye];
    for (int i = 1; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        if (v.t - f.views[i - 1].t > 200.0)
            back = v.t;
        if (v.t < 1000.0 || v.t - back <= after_pause || !wrong(v))
        {
            since = -1.0;
            continue;
        }
        if (since < 0.0)
            since = f.views[i - 1].t;
        if ((float)(v.t - since) > best.ms)
            best.ms = (float)(v.t - since), best.at = since;
    }
    return best;
}

// Perintah server di telefonnya SENDIRI: angkat tangan, telefon dan minuman kekal sampai server menghentikannya (note() seterusnya)
static void own_orders(const Run &run, const std::function<void(double, const std::string &)> &complain)
{
    for (int who = 0; who < 2; ++who)
        for (int i = 0; i + 1 < Shared->deeds[who].count; ++i)
            for (size_t k = 0; k < sizeof(Specials) / sizeof(*Specials); ++k)
            {
                const auto &deed = Shared->deeds[who].all[i], &next = Shared->deeds[who].all[i + 1];
                const int action = !strcmp(deed.what, "hands up") ? 10 : !strcmp(deed.what, "phone") ? 11 : !strcmp(deed.what, "drink") ? 20 : -1;
                if (Specials[k].action != action)
                    continue;
                if (view_at(who, next.t).body[who].life < view_at(who, deed.t).body[who].life)
                    continue;  // tertembak atau dilanggar: animasi kena tembak GTA menurunkan tangannya (PC sama)
                const Body &then = view_at(who, deed.t + 2.0f * run.net.lag).body[who];
                if (then.vehicle >= 0 || then.enters || then.exits)
                    continue;  // ditolak semasa naik atau turun kenderaan (PC sama)
                const Stretch s = longest(who, [&](const View &v) {
                    const Body &b = v.body[who];
                    return v.t > deed.t + 900.0 && v.t < next.t - 50.0 && b.vehicle < 0 && !b.enters && !b.exits && !b.down && !(b.special >> k & 1);
                });
                char text[200];
                snprintf(text, sizeof(text), "%s was told \"%s\" but does not do it on his own phone for %.0f ms from %.0f", Names[who], deed.what, s.ms, s.at);
                if (s.ms > 300.0f)
                    complain(s.at, text);
            }
}

// arah bidik di skrin orang lain, dan berapa tembakan yang nampak
static void aim_report(int who, int eye, float lag, float limit)
{
    const Film &f = Shared->film[eye];
    float total = 0.0f, most = 0.0f, jump = 0.0f;
    double most_at = 0.0;
    int n = 0;
    for (int i = 1; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        const Body &seen = v.body[who], &real = view_at(who, v.t - lag).body[who], &soon = view_at(who, v.t - lag - 300.0).body[who];
        if (!seen.aims || !real.aims || !soon.aims || seen.reloads || real.reloads || real.lowers)
            continue;
        const float dot = seen.aim_x * real.aim_x + seen.aim_y * real.aim_y + seen.aim_z * real.aim_z;
        const float off = std::acos(std::min(std::max(dot, -1.0f), 1.0f)) * 57.29578f;
        const Body &before = f.views[i - 1].body[who];
        const float turned = std::acos(std::min(std::max(seen.aim_x * before.aim_x + seen.aim_y * before.aim_y + seen.aim_z * before.aim_z, -1.0f), 1.0f)) * 57.29578f;
        if (before.aims && n)
            jump = std::max(jump, turned);
        total += off;
        if (off > most)
            most = off, most_at = v.t;
        if (Table && getenv("LOOKS_AIM") && off > atof(getenv("LOOKS_AIM")))
            printf("AIM %.0f: %.0f degrees off, real %.2f %.2f %.2f, seen %.2f %.2f %.2f, heading %.2f / %.2f\n", v.t, off, real.aim_x, real.aim_y, real.aim_z, seen.aim_x, seen.aim_y, seen.aim_z, real.heading,
                   seen.heading);
        ++n;
    }
    const int real_shots = Shared->film[who].views[Shared->film[who].count - 1].body[who].shots, seen_shots = f.views[f.count - 1].body[who].shots;
    if (!n && !real_shots)
        return;
    if (Table)
        printf("     %34s   aim: %.1f degrees off on average, %.1f at most (at %.0f), biggest step %.1f; %d shots, %d seen\n", "", n ? total / n : 0.0f, most, most_at, jump, real_shots, seen_shots);
    problem(n && total / n > limit, "%s aims %.1f degrees off on average on %s's phone", Names[who], total / n, Names[eye]);
    const bool sprays = strstr(Told->name, "sprays") != NULL;  // api: satu "tembakan" setiap frame
    problem(!sprays && std::abs(real_shots - seen_shots) > 4 + real_shots / 5, "%s fired %d shots, %s saw %d", Names[who], real_shots, Names[eye], seen_shots);
}

// ms animasi lain yang dibenarkan dalam satu babak di wifi. Babak yang memang lain disebut dengan sebabnya; yang lain 500
static float looks_allowed()
{
    static const struct
    {
        const char *story;
        float ms;
    } more[] = {
        {"leaves the app while he", 4400.0f},              // telefonnya sendiri berhenti melukis; di skrin orang lain dia terus berdiri atau duduk
        {"shoots to the side while he drives", 2400.0f},   // di telefonnya senjata diangkat sebelum tembakan pertama; paketnya hanya ada kekuncinya
        {"uses the heavy guns", 1900.0f},                  // mangsa: badan terkena dahulu di telefon penembak, kemudian di telefonnya
        {"has his car changed by the server", 1800.0f},    // animasi turun main di telefonnya sahaja, PC pun sama
        {"is run over by Bob", 1700.0f},                   // dilanggar dahulu di telefon pemandu
        {"aims and shoots", 1600.0f},
        {"shoots with two guns", 900.0f},
        {"wants the same passenger seat as Bob", 6000.0f},  // satu pintu, dua orang: setiap telefon menunjukkan orangnya sendiri masuk dahulu
        {"gets in with Bob through the same back door", 5000.0f},
        {"has the car taken by Bob", 800.0f},              // yang menarik nampak dahulu
        {"kicks while he runs", 1500.0f},
        {"wants the same door as Bob", 1300.0f},           // server memilih seorang; yang seorang lagi sudah menarik pintunya
        {"walks, hovers and shoots with the jetpack", 1200.0f},
        {"fights Bob", 1300.0f},                            // yang dipukul: dahulu di telefon penyerang, kemudian di telefonnya
        {"boxes", 1300.0f},
        {"is punched while he crouches", 1300.0f},
        {"fights with", 1300.0f},
        {"grabs and kicks", 1300.0f},
        {"gets in with his foot on the pedal", 1000.0f},
        {"loses his gun while he aims", 900.0f},
        {"reaches for Bob's car", 900.0f},
        {"shoots like a PC player", 800.0f},
        {"he pulls Bob out", 800.0f},                       // ditarik dahulu di telefon yang menarik
        {"he pulled Bob out", 800.0f},
        {"dives", 800.0f},
    };
    for (const auto &m : more)
        if (strstr(Told->name, m.story))
            return m.ms;
    return 500.0f;
}

// permainan rawak: tempoh paling lama tanpa henti orang lain nampak animasi lain daripada yang main di telefonnya sendiri
static float looks_stuck(int who, int eye, float lag, float late, double &when, std::string &text)
{
    const Film &f = Shared->film[eye], &g = Shared->film[who];
    float now = 0.0f, most = 0.0f;
    double since = 0.0, back = 0.0;
    for (int i = 1; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        const Body &seen = v.body[who], &real = view_at(who, v.t - lag).body[who];
        int k = 0;
        view_at(who, v.t - lag + 60.0, &k);
        const bool away = v.t - lag - g.views[k].t > 100.0;  // app dia di latar: permainannya sendiri terhenti di tengah-tengah
        if (v.t - f.views[i - 1].t > 200.0)
            back = v.t + 6000.0;  // app orang yang melihat baru dibuka semula: naik kereta yang separuh jalan disambung dari tempat ia terhenti
        float best = v.t < 1500.0 || v.t < back || !seen.there || !real.there || away ? 0.0f : 2.0f;
        for (; best > 0.3f && k >= 0 && g.views[k].t >= v.t - lag - 260.0 - late; --k)
            best = std::min(best, unlike(g.views[k].body[who].looks, seen.looks));
        since = now > 0.0f ? since : v.t;
        now = best > 0.3f ? now + (float)(v.t - f.views[i - 1].t) : 0.0f;
        if (now > most)
            most = now, when = since, text = plays_text(real.looks) + "  |  " + plays_text(seen.looks);
    }
    return most;
}

// Badan di skrin orang lain: setiap frame dibanding dengan yang paling serupa di telefonnya sendiri dalam suku saat yang lepas
static void body_report(int who, int eye, float lag, float allow)
{
    const Film &f = Shared->film[eye], &g = Shared->film[who];
    std::map<std::string, float> wrong;
    float total = 0.0f, pace = 0.0f, head = 0.0f, head_most = 0.0f, no_head = 0.0f, dive = 0.0f, roll = 0.0f, waist = 0.0f;
    double first = -1.0;
    float flame = 0.0f, hover = 0.0f, nozzle = 0.0f, legs = 0.0f;
    int paces = 0, heads = 0, dives = 0, jets = 0;
    for (int i = 1; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        const Body &seen = v.body[who], &real = view_at(who, v.t - lag).body[who];
        if (v.t < 1500.0 || skipped(v.t) || !seen.there || !real.there)
            continue;
        const float ms = (float)(v.t - f.views[i - 1].t);
        if (getenv("LOOKS_TIMES"))  // apa yang main, setiap kali berubah
        {
            static std::string last;
            const std::string now = plays_text(real.looks) + "  |  " + plays_text(seen.looks);
            if (now != last)
                printf("       %6.0f  %s\n", v.t, now.c_str());
            last = now;
        }
        int k = 0;
        view_at(who, v.t - lag + 60.0, &k);
        float best = 2.0f;
        for (; k >= 0 && g.views[k].t >= v.t - lag - 260.0 - Told->slack - Stalled; --k)
            best = std::min(best, unlike(g.views[k].body[who].looks, seen.looks));
        if (best > 0.3f)
        {
            total += ms;
            first = first < 0.0 ? v.t : first;
            wrong[plays_text(real.looks) + "  |  " + plays_text(seen.looks)] += ms;
        }
        else if (real.looks.pace > 0.0f && seen.looks.pace > 0.0f && !seen.looks.swim)
            pace += std::fabs(real.looks.pace - seen.looks.pace), ++paces;
        if (real.looks.head && !real.dead)  // kepala mayat mengikut kamera seketika lagi di telefonnya sendiri
        {
            if (seen.looks.head)
            {
                const float off = between(real.looks.head_way, seen.looks.head_way);
                head += off, head_most = std::max(head_most, off), ++heads;
                if (Table && getenv("LOOKS_HEAD") && off > atof(getenv("LOOKS_HEAD")))
                    printf("HEAD %.0f: %.0f degrees off, real %.2f %.2f %.2f, seen %.2f %.2f %.2f\n", v.t, off, real.looks.head_way.x, real.looks.head_way.y, real.looks.head_way.z, seen.looks.head_way.x,
                           seen.looks.head_way.y, seen.looks.head_way.z);
            }
            else
                no_head += ms;
        }
        if (real.looks.jet && seen.looks.jet)
        {
            ++jets;
            flame += (real.looks.thrust != 0 || real.looks.strafe != 0.0f) != (seen.looks.thrust != 0 || seen.looks.strafe != 0.0f) ? ms : 0.0f;
            hover += real.looks.hover != seen.looks.hover || real.looks.thrust != seen.looks.thrust ? ms : 0.0f;
            nozzle += std::fabs(real.looks.nozzle - seen.looks.nozzle) * 57.29578f + 45.0f * std::fabs(real.looks.strafe - seen.looks.strafe);
            legs += std::max(std::fabs(real.looks.leg_fwd - seen.looks.leg_fwd), std::fabs(real.looks.leg_side - seen.looks.leg_side)) * 57.29578f;
        }
        if (real.looks.swim >= 0 && seen.looks.swim >= 0)
        {
            dive += std::fabs(real.looks.dive - seen.looks.dive) * 57.29578f, ++dives;
            roll += std::fabs(real.looks.roll - seen.looks.roll) * 57.29578f;
            waist += std::max(std::fabs(real.looks.waist_roll - seen.looks.waist_roll), std::fabs(real.looks.waist_pitch - seen.looks.waist_pitch)) * 57.29578f;
        }
    }
    problem(total > looks_allowed() * allow, "%s plays another animation on %s's phone for %.0f ms, first at %.0f", Names[who], Names[eye], total, first);
    problem(no_head > (strstr(Told->name, "leaves the app") ? 1500.0f : 400.0f) * allow,
            "%s's head does not turn on %s's phone for %.0f ms", Names[who], Names[eye], no_head);
    // helikopter yang terdampar condong: kamera ujian ni (di belakang muncungnya) berpusing-pusing
    problem(heads > 30 && head / heads > 12.0f * std::max(allow / 3.0f, 1.0f) && !strstr(Told->name, "crashes his helicopter"), "%s's head is %.1f degrees off on %s's phone", Names[who], head / heads, Names[eye]);
    if (!Table)
        return;
    printf("     %34s   body: another animation for %.0f ms, first at %.0f; head %.1f degrees off (most %.1f), not turned for %.0f ms; dive %.1f roll %.1f waist %.1f degrees, pace %.2f\n", "", total, first,
           heads ? head / heads : 0.0f, head_most, no_head, dives ? dive / dives : 0.0f, dives ? roll / dives : 0.0f, dives ? waist / dives : 0.0f, paces ? pace / paces : 0.0f);
    if (jets)
        printf("     %34s   jetpack: flame wrong for %.0f ms, thrust for %.0f ms, nozzles %.1f degrees off, legs %.1f\n", "", flame, hover, nozzle / jets, legs / jets);
    std::vector<std::pair<float, std::string>> list;
    for (const auto &w : wrong)
        list.push_back({w.second, w.first});
    std::sort(list.rbegin(), list.rend());
    for (size_t i = 0; i < list.size() && i < 12 && list[i].first > 60.0f; ++i)
        printf("     %34s     %5.0f ms  %s\n", "", list[i].first, list[i].second.c_str());
}

// Kereta di skrin orang lain: roda yang berpusing di tempat atau terkunci, hendal, condong, badan penunggang
static void car_report(int car, int who, int eye, float lag, float allow)
{
    const Film &f = Shared->film[eye];
    float steer = 0.0f, lean = 0.0f, left = 0.0f, fwd = 0.0f, spin = 0.0f, state_ms = 0.0f, pedals = 0.0f;
    std::map<std::string, float> wrong;
    int n = 0, flown[2] = {0, 0}, wake = 0, longest = 0;
    for (int i = 1; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        const Car &seen = v.car[car], &real = view_at(who, v.t - lag).car[car];
        if (v.t < 1500.0 || skipped(v.t) || !seen.there || !real.there || real.driver != who)
            continue;
        const float ms = (float)(v.t - f.views[i - 1].t);
        const CarLooks &a = real.looks, &b = seen.looks;
        wake = std::max(wake, std::abs(a.wake - b.wake));
        longest = std::max(longest, a.wake);
        if (!b.wheels)
            continue;
        ++n;
        steer += std::fabs(a.steer - b.steer) * 57.29578f;
        lean += std::fabs(a.lean - b.lean) * 57.29578f;
        left += std::fabs(a.rider_left - b.rider_left);
        fwd += std::fabs(a.rider_fwd - b.rider_fwd);
        for (int w = 0; w < a.wheels; ++w)
            spin += std::fabs(a.spin[w] - b.spin[w]) / a.wheels;
        // Yang nampak (CVehicle::DoTailLightEffect, DoExhaustParticles): lampu brek, dan asap ekzos ikut pedal minyak
        const auto brake_light = [](const Car &c) { return c.looks.brake > 0.0f && !c.looks.hand && c.driver >= 0; };
        bool same_pedals = false;
        int from = 0;
        view_at(who, v.t - lag + 60.0, &from);
        for (; from >= 0 && !same_pedals && Shared->film[who].views[from].t >= v.t - lag - 150.0 - Stalled; --from)
        {
            const Car &then = Shared->film[who].views[from].car[car];
            same_pedals = brake_light(then) == brake_light(seen) && (then.driver < 0 || std::fabs(then.looks.gas - b.gas) < 0.3f);
        }
        if (!same_pedals)
        {
            pedals += ms;
            char text[120];
            snprintf(text, sizeof(text), "gas %.1f brake %.1f%s%s | gas %.1f brake %.1f%s%s", a.gas, a.brake, a.hand ? " hand" : "", brake_light(real) ? " LIGHT" : "", b.gas, b.brake, b.hand ? " hand" : "", brake_light(seen) ? " LIGHT" : "");
            wrong[text] += ms;
        }
        std::string real_text, seen_text;
        for (int w = 0; w < a.wheels; ++w)
            real_text += "RSKL"[a.state[w] & 3], seen_text += "RSKL"[b.state[w] & 3];
        int k = 0;
        view_at(who, v.t - lag + 60.0, &k);
        bool same = false, same_parts = false;
        for (int j = k; j >= 0 && !same_parts && Shared->film[who].views[j].t >= v.t - lag - 1000.0 - Stalled; --j)
            same_parts = !memcmp(Shared->film[who].views[j].car[car].looks.part, b.part, sizeof(b.part));
        if (!same_parts)
            for (int p = 0; p < MAX_CAR_NODES; ++p)
                if (a.part[p] != b.part[p])
                    wrong[std::string(part_name(p)) + " " + part_state(a.part[p]) + " | " + part_state(b.part[p])] += ms;
        flown[0] = a.flown, flown[1] = b.flown;
        for (; k >= 0 && !same && Shared->film[who].views[k].t >= v.t - lag - 200.0 - Stalled; --k)
            same = !memcmp(Shared->film[who].views[k].car[car].looks.state, b.state, sizeof(b.state));
        if (!same)
            state_ms += ms, wrong[real_text + " | " + seen_text] += ms;
    }
    if (longest && Table)
        printf("     %34s   wake: %d points long, at most %d points wrong\n", "", longest, wake);
    problem(longest > 15 && wake > 3 + Stalled / 50.0f, "car %d: its wake is %d points shorter or longer than on %s's own phone", car + 1, wake, Names[who]);
    problem(strstr(Told->name, "burns the tyre") && state_ms > 1200.0f * allow, "car %d: its wheels are in another state for %.0f ms", car + 1, state_ms);
    if (!n || !Table)
        return;
    printf("     %34s   looks: steering %.1f, lean %.1f degrees off, rider %.2f left %.2f fwd, wheel turning %.3f, pedals wrong %.0f ms, wheels in another state %.0f ms, parts that flew off %d / %d\n", "", steer / n, lean / n, left / n,
           fwd / n, spin / n, pedals, state_ms, flown[0], flown[1]);
    for (const auto &w : wrong)
        if (w.second > 60.0f)
            printf("     %34s     %5.0f ms  %s\n", "", w.second, w.first.c_str());
}

// Pintu kereta yang sama di kedua-dua skrin, ada pemandu atau tidak. Yang benar = telefon orang yang membukanya: yang lebih dekat dipakai
static void door_report(int car, const line::Net &net, float allowed)
{
    static const char *const names[] = {"bonnet", "boot", "front left door", "front right door", "rear left door", "rear right door"};
    std::map<std::string, float> wrong[2];
    float total[2] = {0.0f, 0.0f}, first[2] = {0.0f, 0.0f};
    for (int who = 0; who < 2; ++who)
    {
        const Film &f = Shared->film[1 - who], &g = Shared->film[who];
        for (int i = 1; i < f.count.load(); ++i)
        {
            const View &v = f.views[i];
            const Car &seen = v.car[car], &real = view_at(who, v.t - net.lag).car[car];
            if (v.t < 1500.0 || skipped(v.t) || !seen.there || !real.there || seen.looks.wheels != 4)
                continue;
            const float ms = (float)(v.t - f.views[i - 1].t);
            bool once = false;
            for (int d = 0; d < 6; ++d)
            {
                int k = 0;
                view_at(who, v.t - net.lag + 100.0, &k);
                bool same = false;
                for (; k >= 0 && !same && g.views[k].t >= v.t - net.lag - 350.0 - Told->slack - Stalled; --k)
                    same = std::fabs(g.views[k].car[car].looks.door[d] - seen.looks.door[d]) < 0.2f;
                if (same)
                    continue;
                char text[80];
                snprintf(text, sizeof(text), "%s %.0f%% open | %.0f%%", names[d], std::round(real.looks.door[d] * 5.0f) * 20.0f, std::round(seen.looks.door[d] * 5.0f) * 20.0f);
                wrong[who][text] += ms;
                if (!once)
                    total[who] += ms, first[who] = first[who] > 0.0f ? first[who] : (float)v.t;
                once = true;
            }
        }
    }
    const int who = total[0] <= total[1] ? 0 : 1;
    if (Table && total[who] > 0.0f)
        printf("     %34s   doors: not the same for %.0f ms, first at %.0f\n", "", total[who], first[who]);
    for (const auto &w : wrong[who])
        if (Table && w.second > 60.0f)
            printf("     %34s     %5.0f ms  %s\n", "", w.second, w.first.c_str());
    problem(total[who] > allowed, "car %d: its doors are not the same on both phones for %.0f ms", car + 1, total[who]);
}

// Setiap orang di skrin orang lain, setiap kereta (pihak yang mengawalnya bertukar, jadi dua-dua arah), keadaan (kerusi, senjata,
// bidik ...) dan keadaan akhir yang mesti sama di dua-dua telefon
static void tell(const Story &s, const Run &run)
{
    const line::Net &net = run.net;
    const double from = 1000.0, to = s.seconds * 1000.0;
    Told = &s;
    Stalled = net.stall >= 500 ? (float)net.stall : 0.0f;
    const int ms[2] = {run.ali, run.bob};
    // ms keadaan salah; satu frame skrin 30 FPS = 33 ms
    const float allowed = 140.0f * run.allow + 2.0f * (std::max(run.ali, run.bob) - 16) + (Stalled > 0.0f ? s.limits.stalled : 0.0f);
    Worst &worst = net.stall >= 500 ? Bad : Good;
    char what[80];
    RunName = std::string("Ali ") + s.name + ", " + net.name + ", " + std::to_string(1000 / run.ali) + " / " + std::to_string(1000 / run.bob) + " FPS";
    for (int who = 0; who < 2; ++who)
    {
        const int eye = 1 - who;
        const auto state = [&](const char *name, float slack, const std::function<int(const Body &)> &value) {
            double when = -1.0;
            const float wrong = disagree(who, eye, net.lag, slack, [who, &value](const View &v) { return v.body[who].there ? value(v.body[who]) : Absent; }, from, to, &when);
            if (Table && wrong > 0.0f)
                printf("     %34s   %s wrong for %.0f ms, first at %.0f\n", "", name, wrong, when);
            // dua orang di kerusi yang sama: setengah saat untuk pasti, kemudian seorang mengalah
            const bool one_seat = !strcmp(name, "seat") && (strstr(s.name, "wants the same passenger seat") || strstr(s.name, "through the same back door"));
            problem(wrong > allowed + (one_seat ? 900.0f : 0.0f), "%s's %s is wrong on %s's phone for %.0f ms, first at %.0f", Names[who], name, Names[eye], wrong, when);
        };
        snprintf(what, sizeof(what), "%s on %s's phone", Names[who], Names[eye]);
        // orang dalam kereta: kereta dia yang dibanding
        const Look on_foot = [who](const View &v) {
            Pose p = body_look(who)(v);
            p.there = p.there && v.body[who].vehicle < 0;
            return p;
        };
        const Result r = compare(who, eye, net.lag, on_foot, from, to, false);
        if (Table)
            row(what, net, ms[eye], r);
        worst.foot = std::max(worst.foot, r.away);
        worst.foot_most = std::max(worst.foot_most, r.most);
        problem(r.away > s.limits.foot * run.allow || r.most > s.limits.foot_most * run.allow, "%s: %.2f m away on average, %.2f m at %.0f ms", what, r.away, r.most, r.worst_at);
        // daya apung GTA ikut panjang frame: mayat terapung sampai 0.2 m lebih tinggi di telefon 30 FPS
        problem(r.level_ms > 2500.0f * run.allow && !(strstr(s.name, "drowns") && std::fabs(r.level) < 0.25f), "%s: stands %.2f m too %s for %.0f ms until %.0f ms", what, std::fabs(r.level), r.level > 0.0f ? "high" : "low", r.level_ms, r.level_at);
        state("seat", 400.0f, [](const Body &b) { return b.vehicle * 16 + b.seat; });
        state("weapon", 400.0f, [](const Body &b) { return (int)b.weapon; });
        // GTA menghabiskan animasi menembak dulu sebelum mengisi semula: sampai 0.7 s lewat di skrin 30 FPS, dan senjatanya turun selepas itu
        state("aiming", 250.0f, [](const Body &b) { return b.reloads ? Either : (int)b.aims; });
        state("crouching", 250.0f, [](const Body &b) { return (int)b.ducks; });
        state("animation", 400.0f, [](const Body &b) { return (int)b.anim; });
        state("fighting", 400.0f, [](const Body &b) { return (int)b.fights; });
        state("goggles", 400.0f, [](const Body &b) { return (int)b.goggles; });
        state("burning", 900.0f, [](const Body &b) { return b.dead ? Either : (int)b.burns; });  // api bermula dan padam ikut GTA di setiap telefon
        state("death", 400.0f, [](const Body &b) { return (int)b.dead; });
        state("jumping", 400.0f, [](const Body &b) { return (int)b.jumps; });
        state("bottle", 400.0f, [](const Body &b) { return (int)b.holds; });
        state("health", 1200.0f, [](const Body &b) { return (int)(b.health / 7.0f); });
        for (size_t k = 0; k < sizeof(Specials) / sizeof(*Specials); ++k)
            state(Specials[k].name, 400.0f, [k](const Body &b) { return (int)(b.special >> k & 1); });
        double when = 0.0;
        const float slid = slides(who, eye, net.lag, from, to, when);
        if (Table && slid > 0.0f)
            printf("     %34s   slides without moving his legs for %.0f ms, first at %.0f\n", "", slid, when);
        problem(slid > 250.0f * run.allow, "%s slides without moving his legs on %s's phone for %.0f ms, first at %.0f", Names[who], Names[eye], slid, when);
        float worst_turn = 0.0f;
        const float away = turned_away(who, eye, net.lag, 250.0f, 20.0f, from, to, when, worst_turn);
        if (Table && away > 0.0f)
            printf("     %34s   faces another way for %.0f ms (at most %.0f degrees), first at %.0f\n", "", away, worst_turn, when);
        problem(away > 250.0f * run.allow, "%s faces another way on %s's phone for %.0f ms (at most %.0f degrees), first at %.0f", Names[who], Names[eye], away, worst_turn, when);
        aim_report(who, eye, net.lag, Told->limits.aim * (net.stall >= 500 ? 2.0f : 1.0f));
        body_report(who, eye, net.lag, run.allow);
    }
    const View &a = Shared->film[Ali].views[Shared->film[Ali].count - 1], &b = Shared->film[Bob].views[Shared->film[Bob].count - 1];
    const auto still = [](const Car &c, const Car &before) { return (CVector(c.x, c.y, c.z) - CVector(before.x, before.y, before.z)).Magnitude() < 0.1f; };
    bool all_still = true;
    for (int i = 0; i < Cars; ++i)
    {
        if (!a.car[i].there && !b.car[i].there && !view_at(Ali, 1000.0).car[i].there)
            continue;
        for (int who = 0; who < 2; ++who)
        {
            const int eye = 1 - who;
            // hanya masa telefon `who` yang mengawal: dia pemandu di telefon dia sendiri
            const Look driven = [i, who](const View &v) {
                Pose p = car_look(i + 1)(v);
                p.there = p.there && v.car[i].driver == who;
                return p;
            };
            const Result r = compare(who, eye, net.lag, driven, from, to, true);
            if (r.n < 30)
                continue;
            snprintf(what, sizeof(what), "car %d of %s on %s's phone", i + 1, Names[who], Names[eye]);
            if (Table)
                row(what, net, ms[eye], r);
            worst.car = std::max(worst.car, r.away);
            worst.car_most = std::max(worst.car_most, r.most);
            problem(r.away > s.limits.car * run.allow || r.most > s.limits.car_most * run.allow || r.angle > s.limits.angle * run.allow, "%s: %.2f m away on average, %.2f m at %.0f ms, %.1f degrees off",
                    what, r.away, r.most, r.worst_at, r.angle);
            const auto state = [&](const char *name, float slack, const std::function<int(const Car &)> &value) {
                double when = -1.0;
                const float wrong = disagree(who, eye, net.lag, slack, [i, &value](const View &v) { return v.car[i].there ? value(v.car[i]) : Absent; }, from, to, &when);
                if (Table && wrong > 0.0f)
                    printf("     %34s   %s wrong for %.0f ms, first at %.0f\n", "", name, wrong, when);
                problem(wrong > allowed, "%s: %s wrong for %.0f ms, first at %.0f", what, name, wrong, when);
            };
            car_report(i, who, eye, net.lag, run.allow);
            state("horn", 200.0f, [](const Car &c) { return (int)c.horn; });
            state("water", 300.0f, [](const Car &c) { return (int)c.looks.water; });
            state("jets", 500.0f, [](const Car &c) { return c.looks.nozzle; });
            state("nitro", 400.0f, [](const Car &c) { return (int)c.looks.nitro; });
            state("arm", 500.0f, [](const Car &c) { return c.looks.arm; });
            double off_at = 0.0;
            float worst_gun = 0.0f;
            const float gun_ms = gun_away(i, who, eye, net.lag, 300.0f, 8.0f, from, to, off_at, worst_gun);
            if (Table && gun_ms > 0.0f)
                printf("     %34s   its gun points another way for %.0f ms (at most %.0f degrees), first at %.0f\n", "", gun_ms, worst_gun, off_at);
            problem(gun_ms > 250.0f * run.allow, "%s: its gun points another way for %.0f ms (at most %.0f degrees), first at %.0f", what, gun_ms, worst_gun, off_at);
            state("siren", 400.0f, [](const Car &c) { return (int)c.siren; });
            // penumpang membuka pintu kereta pemandu: telefonnya sendiri yang nampak dahulu
            if (!strstr(Told->name, "jumps out of Bob's"))
                state("damage", 1000.0f, [](const Car &c) { return (int)(c.damage & 0xFFFFFF); });
            state("smoke", 1000.0f, [](const Car &c) { return c.health < 650.0f ? (int)(c.health / 130.0f) : 5; });  // CVehicle::ProcessOilAndSteam: dari nyawanya
            state("engine fire", 1000.0f, [](const Car &c) { return (int)c.flames; });
        }
        door_report(i, net, Told->limits.doors * run.allow);
        const float apart = (CVector(a.car[i].x, a.car[i].y, a.car[i].z) - CVector(b.car[i].x, b.car[i].y, b.car[i].z)).Magnitude();
        const float turned = degrees_between(a.car[i].at, b.car[i].at);
        const bool stopped = still(a.car[i], view_at(Ali, a.t - 700.0).car[i]) && still(b.car[i], view_at(Bob, b.t - 700.0).car[i]);
        // bangkai tak dihantar sesiapa: campakan letupan membawanya ke tempat yang hampir sama, bangkai helikopter bergolek lebih jauh
        const bool wreck = a.car[i].health <= 0.0f && b.car[i].health <= 0.0f, aircraft = strstr(Told->name, "helicopter") != NULL;
        const float apart_most = !wreck ? 0.35f : aircraft ? 4.0f : 0.5f, turned_most = !wreck ? 8.0f : aircraft ? 181.0f : 15.0f;
        all_still = all_still && stopped;
        if (!a.car[i].there && !b.car[i].there)
            continue;
        problem(a.car[i].there != b.car[i].there || a.car[i].driver != b.car[i].driver || std::fabs(a.car[i].health - b.car[i].health) > 2.0f || a.car[i].damage != b.car[i].damage ||
                    (stopped && (apart > apart_most || turned > turned_most)),
                "in the end car %d is not the same: %.2f m, %.0f degrees apart, driver %d / %d, health %.0f / %.0f, damage %08x / %08x, there %d / %d", i + 1, apart, turned, a.car[i].driver,
                b.car[i].driver, a.car[i].health, b.car[i].health, a.car[i].damage, b.car[i].damage, a.car[i].there, b.car[i].there);
    }
    for (int who = 0; who < 2; ++who)
    {
        const Body &p = a.body[who], &q = b.body[who];
        if (!p.there || !q.there)  // penonton: server buang dia dari strim
            continue;
        const float apart = (CVector(p.x, p.y, p.z) - CVector(q.x, q.y, q.z)).Magnitude();
        const float turned = std::fabs(CGeneral::LimitRadianAngle(p.heading - q.heading)) * 57.29578f;
        problem((all_still && p.vehicle < 0 && (apart > (p.dead ? 0.8f : 0.35f) || turned > 10.0f)) || p.vehicle != q.vehicle || p.seat != q.seat || p.weapon != q.weapon || p.ducks != q.ducks ||
                    p.aims != q.aims || p.jumps != q.jumps,
                "in the end %s is not the same: %.2f m, %.0f degrees apart, vehicle %d.%d / %d.%d, weapon %d / %d, ducks %d / %d, aims %d / %d", Names[who], apart, turned, p.vehicle, p.seat, q.vehicle,
                q.seat, p.weapon, q.weapon, p.ducks, q.ducks, p.aims, q.aims);
        // paket: setiap frame selagi ibu jari bergerak = membazir. Kadar server 41 ms + setiap tekan
        const int sent = Shared->sent[who][207] + Shared->sent[who][200] + Shared->sent[who][211];
        const float most = s.seconds * 1000.0f / (40.0f + net.players) * 1.12f + 40.0f;
        problem(sent > most, "%s sent %d position packets in %.0f s (at most %.0f)", Names[who], sent, s.seconds, most);
    }
    own_orders(run, [](double, const std::string &text) { problem(true, "%s", text.c_str()); });
    if (Table)
        printf("     %34s packets of Ali: 207 %d, 200 %d, 211 %d, 209 %d, 210 %d, 203 %d; of Bob: 207 %d, 200 %d, 211 %d, 209 %d\n", "", Shared->sent[Ali][207], Shared->sent[Ali][200],
               Shared->sent[Ali][211], Shared->sent[Ali][209], Shared->sent[Ali][210], Shared->sent[Ali][203], Shared->sent[Bob][207], Shared->sent[Bob][200], Shared->sent[Bob][211], Shared->sent[Bob][209]);
}

// rosak yang penembak lapor (GiveDamage) dan yang mangsa lapor (TakeDamage), kedua-dua arah
static void harm_report(const Run &run)
{
    for (int who = 0; who < 2; ++who)
    {
        const line::Damage &g = Shared->given[who], &t = Shared->taken[1 - who];
        if (!g.count && !t.count)
            continue;
        if (Table)
            printf("     %34s   %s gave %d hits, %.1f; %s took %d, %.1f\n", "", Names[who], g.count, g.total, Names[1 - who], t.count, t.total);
        problem(std::abs(g.count - t.count) > (run.net.loss > 0.0f ? 2 + g.count / 4 : 1), "%s gave %d hits (%.1f), %s took %d (%.1f)", Names[who], g.count, g.total, Names[1 - who], t.count, t.total);
    }
}

// api / semburan Ali di skrin Bob: arah sama, masa lebih kurang sama
static void spray_report(const Run &run)
{
    const Film &f = Shared->film[Bob];
    float total = 0.0f, most = 0.0f, real_ms = 0.0f, seen_ms = 0.0f;
    int n = 0;
    for (int i = 1; i < f.count.load(); ++i)
    {
        const View &v = f.views[i], &w = view_at(Ali, v.t - run.net.lag);
        const CVector &seen = v.body[Ali].spray, &real = w.body[Ali].spray;
        const float ms = (float)(v.t - f.views[i - 1].t);
        seen_ms += seen.Magnitude() > 0.5f ? ms : 0.0f;
        real_ms += real.Magnitude() > 0.5f ? ms : 0.0f;
        if (seen.Magnitude() < 0.5f || real.Magnitude() < 0.5f)
            continue;
        const float off = std::acos(std::min(std::max(DotProduct(seen, real) / (seen.Magnitude() * real.Magnitude()), -1.0f), 1.0f)) * 57.29578f;
        total += off;
        most = std::max(most, off);
        ++n;
    }
    if (Table)
        printf("     %34s   spray: %.0f ms, %.0f ms seen, %.1f degrees off on average, %.1f at most\n", "", real_ms, seen_ms, n ? total / n : 0.0f, most);
    problem(!n || total / n > 12.0f || std::fabs(real_ms - seen_ms) > 500.0f + Stalled + 0.1f * real_ms, "spray %.0f ms on Ali's phone, %.0f ms on Bob's, %.1f degrees off on average", real_ms, seen_ms, n ? total / n : 0.0f);
}

// letupan yang Ali buat, di skrin Bob: tempat dan masa
static void blast_report(const Run &run, float limit)
{
    const Blasts &a = Shared->blasts[Ali], &b = Shared->blasts[Bob];
    float far = 0.0f, late = 0.0f;
    for (int i = 0; i < std::min(a.count, b.count); ++i)
    {
        const float apart = (a.all[i].pos - b.all[i].pos).Magnitude(), after = (float)(b.all[i].t - a.all[i].t) - run.net.lag;
        far = std::max(far, apart);
        late = std::max(late, std::fabs(after));
        if (Table)
            printf("     %34s   explosion %d: type %d at (%.1f, %.1f, %.1f) / type %d at (%.1f, %.1f, %.1f): %.2f m apart, %.0f ms after the lag\n", "", i + 1, a.all[i].type, a.all[i].pos.x,
                   a.all[i].pos.y, a.all[i].pos.z, b.all[i].type, b.all[i].pos.x, b.all[i].pos.y, b.all[i].pos.z, apart, after);
    }
    problem(!a.count || a.count != b.count, "%d explosions on Ali's phone, %d on Bob's", a.count, b.count);
    problem(far > limit || late > 250.0f * run.allow, "explosions up to %.2f m apart, up to %.0f ms after the lag", far, late);
}

// Ali menonton Bob: kamera Ali mengikut Bob (atau kereta dia) di skrin Ali
static void watch_report()
{
    const Film &f = Shared->film[Ali];
    float near_by = 1e9f, far_away = 0.0f, turned = 0.0f, before = 0.0f;
    for (int i = 0; i < f.count.load(); ++i)
    {
        const View &v = f.views[i];
        if (v.t < 2500.0 || !v.body[Bob].there)
            continue;
        const CVector to = CVector(v.body[Bob].x, v.body[Bob].y, v.body[Bob].z) - v.eye;
        near_by = std::min(near_by, to.Magnitude());
        far_away = std::max(far_away, to.Magnitude());
        // dua frame berturut: dia melompat dari pintu ke tempat duduk dalam satu frame (animasi ujian tak menggerakkan badan)
        const float now = std::acos(std::min(std::max(DotProduct(to, v.front) / std::max(to.Magnitude() * v.front.Magnitude(), 0.001f), -1.0f), 1.0f)) * 57.29578f;
        turned = std::max(turned, std::min(before, now));
        before = now;
    }
    if (Table)
        printf("     %34s   the camera of Ali: %.1f to %.1f m from Bob, at most %.0f degrees beside him\n", "", near_by, far_away, turned);
    problem(near_by < 0.5f || far_away > 25.0f || turned > 45.0f, "the camera of Ali is %.1f to %.1f m from Bob, up to %.0f degrees beside him", near_by, far_away, turned);
}

// orang yang berdiri atas objek yang bergerak
static float lift_apart(int who, double from, double to, float *way)
{
    float most = 0.0f;
    const Film &f = Shared->film[1 - who];
    *way = 0.0f;
    for (int i = 0; i < f.count.load(); ++i)
    {
        const View &v = f.views[i], &w = view_at(who, v.t);
        if (v.t < from || v.t > to)
            continue;
        const CVector here = CVector(v.body[who].x, v.body[who].y, v.body[who].z) - v.lift, there = CVector(w.body[who].x, w.body[who].y, w.body[who].z) - w.lift;
        most = std::max(most, (here - there).Magnitude());
        *way = std::max(*way, (v.lift - view_at(1 - who, from).lift).Magnitude());
    }
    return most;
}

// orang yang berdiri atas kereta: tempat dia atas kereta tu mesti sama di dua-dua telefon
static float riding_apart(int who, double from, double to)
{
    float most = 0.0f;
    const Film &f = Shared->film[1 - who];
    for (int i = 0; i < f.count.load(); ++i)
    {
        const View &v = f.views[i], &w = view_at(who, v.t);
        if (v.t < from || v.t > to || !v.car[0].there || !w.car[0].there)
            continue;
        const auto place = [who](const View &x) {
            const mcsamp::Vec d = {x.body[who].x - x.car[0].x, x.body[who].y - x.car[0].y, x.body[who].z - x.car[0].z};
            return CVector(mcsamp::dot(d, x.car[0].at.right), mcsamp::dot(d, x.car[0].at.forward), mcsamp::dot(d, x.car[0].at.up));
        };
        most = std::max(most, (place(v) - place(w)).Magnitude());
    }
    return most;
}

static void show_body(const Body &b)
{
    printf("%8.2f %8.2f %6.2f h%5.2f %s", b.x, b.y, b.z, b.heading, b.vehicle >= 0 ? "" : "foot");
    if (b.vehicle >= 0)
        printf("%d.%d", b.vehicle, b.seat);
    printf("%s%s%s%s%s%s", b.enters ? " enters" : "", b.exits ? " exits" : "", b.jumps ? " jumps" : "", b.ducks ? " ducks" : "", b.aims ? " aims" : "", b.fights ? " fights" : "");
    if (b.weapon)
        printf(" gun%d", b.weapon);
    for (size_t k = 0; k < sizeof(Specials) / sizeof(*Specials); ++k)
        if (b.special >> k & 1)
            printf(" %s", Specials[k].name);
    if (b.holds)
        printf(" holds%d", b.holds);
}
static void timeline(const Story &s, float lag, int step)  // sebenar | di skrin orang lain
{
    for (double t = 0; t < s.seconds * 1000.0; t += step)
    {
        const View &a = view_at(Ali, t - lag), &b = view_at(Bob, t), &c = view_at(Bob, t - lag), &d = view_at(Ali, t);
        printf("  %6.0f A ", t);
        show_body(a.body[Ali]);
        printf(" | ");
        show_body(b.body[Ali]);
        printf("  || B ");
        show_body(c.body[Bob]);
        printf(" | ");
        show_body(d.body[Bob]);
        printf("\n");
        for (int i = 0; i < Cars; ++i)
            if (a.car[i].there || d.car[i].there)
                printf("         car %d %8.2f %8.2f %6.2f d%d | %8.2f %8.2f %6.2f d%d\n", i + 1, d.car[i].x, d.car[i].y, d.car[i].z, d.car[i].driver, b.car[i].x, b.car[i].y, b.car[i].z, b.car[i].driver);
    }
}

#include "tools/gta_harness/two_phones_stories.h"

#include "tools/gta_harness/two_phones_random.h"

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    Program = argv[0];
    start_game();
    CDraw::ms_fAspectRatio = 16.0f / 9.0f;
    CCamera::m_f3rdPersonCHairMultX = 0.53f;  // Init_overlay.cpp
    CCamera::m_f3rdPersonCHairMultY = 0.4f;
    AnimSeconds["0:" + std::to_string(ANIM_STD_STARTWALK)] = 0.3f;
    AnimSeconds["0:" + std::to_string(ANIM_STD_PHONE_IN)] = 1.6f;  // mesti lebih lama dari masa GTA menunjuk (0.85 s) dan menyorok (1.566 s) telefon
    AnimSeconds["0:" + std::to_string(ANIM_STD_PHONE_OUT)] = 1.9f;
    RoundBodies = true;
    start_vehicles();
    start_weapons();
    start_fists();
    for (const auto &t : {std::make_pair((int)MODEL_STREAK, VT_STREAK), std::make_pair((int)MODEL_STREAKC, VT_STREAKC)})
        handling(t.first, VEHICLE_TYPE_TRAIN, t.second, 25000.0f, 200000.0f);
    CTrain::InitTrains();
    CModelInfo::AddClumpModel(MODEL_JETPACK);
    CStreaming::ms_aInfoForModel[MODEL_JETPACK].SetStatus(STRINFO_LOADED);
    CObjectData::ms_aObjectInfo[0].m_fMass = 99999.0f;
    fast_infernus();
    ((CVehicleModelInfo *)CModelInfo::GetModelInfo(MODEL_INFERNUS))->m_pStructure->m_nFlagDamageModelsAvailable = ~0u;
    game_bike(false);
    game_bike(true);
    handling(MODEL_POLMAV, VEHICLE_TYPE_HELI, VT_POLICEMAV, 4500.0f, 26343.0f)->mFlags = MF_IS_HELI;
    handling(MODEL_STUNT, VEHICLE_TYPE_PLANE, VT_STUNT, 5000.0f, 24000.0f);
    handling(MODEL_PREDATOR, VEHICLE_TYPE_BOAT, VT_PREDATOR, 2200.0f, 20210.0f);
    handling(MODEL_LINERUN, VEHICLE_TYPE_CAR, VT_LINERUN, 3800.0f, 19953.0f);
    handling(MODEL_ARTICT1, VEHICLE_TYPE_TRAILER, VT_ARTICT1, 3800.0f, 30000.0f);
    handling(MODEL_RHINO, VEHICLE_TYPE_CAR, VT_RHINO, 25000.0f, 250000.0f);
    handling(MODEL_PACKER, VEHICLE_TYPE_CAR, VT_PACKER, 8000.0f, 48273.0f);
    handling(MODEL_FIRETRUK, VEHICLE_TYPE_CAR, VT_FIRETRUK, 6500.0f, 36670.0f);
    handling(MODEL_SWATVAN, VEHICLE_TYPE_CAR, VT_SWATVAN, 5000.0f, 20000.0f);
    handling(MODEL_HYDRA, VEHICLE_TYPE_PLANE, VT_HYDRA, 9000.0f, 48000.0f);
    handling(MODEL_HUNTER, VEHICLE_TYPE_HELI, VT_HUNTER, 10000.0f, 150000.0f)->mFlags = MF_IS_HELI;
    handling(MODEL_COPCARLA, VEHICLE_TYPE_CAR, VT_POLICE_LS, 1600.0f, 4500.0f);
    handling(MODEL_TOWTRUCK, VEHICLE_TYPE_CAR, VT_TOWTRUCK, 3500.0f, 12000.0f);
    handling(MODEL_RCBANDIT, VEHICLE_TYPE_CAR, VT_RCBANDIT, 100.0f, 24.1f);
    seats({MODEL_INFERNUS, MODEL_NRG500, MODEL_BMX, MODEL_POLMAV, MODEL_STUNT, MODEL_PREDATOR, MODEL_LINERUN, MODEL_ARTICT1, MODEL_PACKER, MODEL_RHINO, MODEL_FIRETRUK, MODEL_SWATVAN, MODEL_HYDRA, MODEL_HUNTER,
           MODEL_COPCARLA, MODEL_TOWTRUCK, MODEL_RCBANDIT});
    Chutes = load_parachute_script();
    if (Chutes)
        make_parachute_models();
    for (int item : {330, 371, 342, 343, 344, 345, 354, 370, 1484, 1485, 1486, 1543, 1544, 1546, 1665, 1950, 2912, 3027, 3044, 3131, 19896, 19897})
        if (!CModelInfo::GetModelInfo(item))
        {
            CModelInfo::AddAtomicModel(item)->SetColModel(&CModelInfo::GetModelInfo(WeaponModel)->GetColModel(), false);
            CStreaming::ms_aInfoForModel[item].SetStatus(STRINFO_LOADED);
        }
    MI_FLARE = MODEL_FLARE;
    CModelInfo::AddAtomicModel(3003)->SetColModel(box_model(CVector(-2.0f, -2.0f, -0.2f), CVector(2.0f, 2.0f, 0.2f)), false);
    CStreaming::ms_aInfoForModel[3003].SetStatus(STRINFO_LOADED);
    CModelInfo::AddAtomicModel(3002)->SetColModel(box_model(CVector(-10.0f, -0.5f, 0.0f), CVector(10.0f, 0.5f, 4.0f)), false);
    // kepingan bertindih sikit: di celah dua kepingan GTA menyangka orang dan roda berada di udara
    CModelInfo::GetModelInfo(3001)->SetColModel(box_model(CVector(-10.1f, -10.1f, -0.5f), CVector(10.1f, 10.1f, 0.5f)), false);
    for (int i = 0; i < 16; ++i)
        for (int j = 0; j < 32; ++j)
            make_floor(1000.0f + 20.0f * i, 1000.0f + 20.0f * j, FloorTop);
    CPlayerPed::SetupPlayerPed(0);
    Own = CWorld::Players[0].pPed;
    Own->SetPosition(CVector(1104.0f, 1013.0f, FloorTop + 1.0f));
    Own->m_nHealth = 100.0f;

    const line::Net wifi = {"wifi", 50.0f, 4.0f, 0, 0, 0.0f, 1}, busy = {"40 players", 90.0f, 6.0f, 0, 0, 0.0f, 40},
                    mobile = {"4G", 90.0f, 15.0f, 2500, 150, 0.02f, 5}, bad = {"bad 4G", 150.0f, 40.0f, 5000, 900, 0.08f, 5},
                    pc = {"SA-MP PC", 50.0f, 4.0f, 0, 0, 0.0f, 1};  // wifi, tetapi animasi disebut cara client PC asal
    Run runs[] = {{wifi, 16, 16, 1.0f}, {wifi, 33, 16, 1.0f}, {wifi, 16, 33, 1.0f}, {wifi, 16, 8, 1.0f}, {wifi, 8, 16, 1.0f}, {busy, 16, 16, 1.4f}, {mobile, 16, 16, 1.4f}, {bad, 16, 16, 5.0f}, {pc, 16, 16, 1.0f}};
    if (getenv("MC_MS"))  // mesin perlahan: ms setiap frame di kedua-dua telefon
        for (Run &r : runs)
            r.ali = r.bob = atoi(getenv("MC_MS"));
    if (argc > 1 && !strcmp(argv[1], "random"))
    {
        Chutes = false;
        const Story game = {"plays at random", randomly::Seconds, randomly::script};
        const unsigned first = argc > 2 ? (unsigned)atoi(argv[2]) : 1, count = argc > 3 ? (unsigned)atoi(argv[3]) : 40;
        const Run lines[] = {runs[0], runs[6], runs[1], runs[3]};
        Table = argc > 4;
        for (unsigned seed = first; seed < first + count; ++seed)
        {
            randomly::Seed = seed;
            const Run &run = lines[seed % 4];
            const bool ok = play(game, run.net, run.ali, run.bob);
            if (!ok)
                printf("FAIL random game %u: a phone crashed\n", seed), randomly::deeds_before(1e9);
            Failed += !ok || randomly::judge(run) != 0;
            if (argc > 4 && seed == first)
                timeline(game, run.net.lag, atoi(argv[4]));
        }
        printf("two_phones: %d of %u random games went wrong\n", Failed, count);
        return Failed ? 1 : 0;
    }
    const char *only = argc > 1 ? argv[1] : NULL;
    Table = only != NULL;
    for (const Story &s : stories())
    {
        if (only && !strstr(s.name, only))
            continue;
        if (Table)
        {
            printf("---- Ali %s\n", s.name);
            header();
        }
        Good = Bad = Worst();
        const int failed_before = Failed;
        for (const Run &run : runs)
        {
            if (argc > 2 && &run - runs != (argc > 3 ? atoi(argv[3]) : 0))
                continue;
            if (!play(s, run.net, run.ali, run.bob))
            {
                check(false, "Ali %s: a phone crashed (%s, %d / %d FPS)", s.name, run.net.name, 1000 / run.ali, 1000 / run.bob);
                continue;
            }
            tell(s, run);
            harm_report(run);
            if (strstr(s.name, "watches"))
                watch_report();
            if (strstr(s.name, "sprays"))
                spray_report(run);
            if (strstr(s.name, "rockets") || strstr(s.name, "tank and fires"))
                blast_report(run, 2.4f * run.allow);  // roket bergerak 2 m setiap frame 30 FPS
            if (strstr(s.name, "throws"))
                blast_report(run, run.net.loss > 0.0f ? 12.0f : 3.0f);  // jarak ikut lama butang ditekan: talian yang tersekat mengubahnya
            if (strstr(s.name, "rides a moving object"))
            {
                float way = 0.0f;
                const float apart = lift_apart(Ali, 4500.0, 20000.0, &way);
                if (Table)
                    printf("     %34s   on the object: at most %.2f m from where he really stands on it, the object moved %.1f m\n", "", apart, way);
                problem(apart > 0.3f * run.allow || way < 15.0f, "%.2f m from where he really stands on the object, which moved %.1f m", apart, way);
            }
            if (strstr(s.name, "stands on"))
            {
                const float apart = riding_apart(Ali, 9500.0, 24000.0);
                if (Table)
                    printf("     %34s   on the roof: at most %.2f m from where he really stands on it\n", "", apart);
                problem(apart > 0.1f * run.allow, "%.2f m from where he really stands on the roof", apart);
            }
            if (argc > 2)
                timeline(s, run.net.lag, atoi(argv[2]) > 0 ? atoi(argv[2]) : 200);
        }
        if (Failed == failed_before && argc <= 2)
            check(true, "Ali %-36s people %.2f m off (worst %.2f), vehicles %.2f (%.2f) | bad 4G: people %.2f (%.2f), vehicles %.2f (%.2f)", s.name, Good.foot, Good.foot_most, Good.car, Good.car_most,
                  Bad.foot, Bad.foot_most, Bad.car, Bad.car_most);
    }
    printf("two_phones: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
