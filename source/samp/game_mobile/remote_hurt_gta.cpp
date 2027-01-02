// C++, source/samp/game_mobile/remote_hurt_gta.cpp, semua platform (source GTA 2.10: iOS, Android, PC)
// Apa yang berlaku pada badan pemain lain tanpa dia memilihnya: terjatuh, terbaring, bangun, batuk dalam gas, terbakar. GTA mengiranya sendiri
// di setiap telefon (kereta yang melanggarnya tak berada di tempat yang sama, api merebak secara rawak), jadi dia terbaring di skrinnya dan
// berdiri di skrin orang lain. Animasi seluruh badannya disebut dalam setiap paket 207 (body_animation_gta.cpp), dan ped di sini mengikutnya.
// Jatuh di sini tetap dimulakan serta-merta bila kita yang melanggarnya; kalau dia tak jatuh di skrinnya, dia didirikan semula.
// SA-MP PC menyebut animasi yang terakhir DIMULAKAN: jatuh, batuk dan bangun betul, tapi "bangun" kekal disebut lama selepas dia berdiri, dan
// terbakar tak diberitahu. Client telefon lama menyebut animasi utamanya sahaja: task dan api GTA di sini kekal untuknya.
#include "../core/game.h"
#include "remote_gta.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Core/Fire.h"
#include "Code/Core/Timer.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskJumpFall.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskTypes.h"

#include <cmath>

namespace
{
constexpr int Slots = 1004;
// ms: dinyalakan di sini sebelum beritanya sampai; menyala semula satu frame selepas padam; tamatnya sentiasa di hadapan
constexpr uint32_t Untold = 600, Flicker = 150, Ahead = 1000;
constexpr int StayDown = 2000;       // ms: dipanjangkan setiap frame selagi dia terbaring
constexpr uint32_t RisesIn = 1500;  // ms: animasi bangun yang paling lama
constexpr uint32_t FallsFor = 2500;  // ms: jatuh, terbaring dan bangun

enum class Body : uint8_t
{
    Free,
    Down,    // jatuh atau terbaring
    Rising,
    Chokes
};

struct Hurt
{
    Body told = Body::Free;
    int partial = -1;
    uint32_t since_ms = 0;  // animasi tu mula disebut
    uint32_t alone_ms = 0;  // ped ni terbaring atau batuk, dan dia kata tidak
    uint32_t down_ms = 0;   // kali terakhir dia menyebut animasi jatuh
    bool rose = false;      // dan selepas itu animasi bangun
    bool agreed = false;    // dia pernah kata ya
    uint32_t left_ms = 0;   // animasi terbaring tanpa task, sejak bila
    uint32_t outside_ms = 0;  // dia melompat keluar dan masih terbaring (keretanya di atasnya), sedangkan ped ni sudah habis melompat
    uint32_t flames_ms = 0;
    bool burned = false;
};
Hurt Hurts[Slots];

Body body_in(int partial)
{
    if (partial == ANIM_STD_CHOKING_GAS)
        return Body::Chokes;
    if ((partial >= ANIM_STD_KO_FRONT && partial <= ANIM_STD_HIGHIMPACT_RIGHT) || partial == ANIM_STD_HIT_FLOOR || partial == ANIM_STD_HIT_FLOOR_FRONT ||
        partial == ANIM_STD_BIKE_FALLOFF || partial == ANIM_STD_BIKE_FALLBACK || partial == ANIM_STD_FALL_ONBACK || partial == ANIM_STD_FALL_ONFRONT)
        return Body::Down;
    return partial >= ANIM_STD_GET_UP && partial <= ANIM_STD_GET_UP_FRONT ? Body::Rising : Body::Free;
}

// animasi task yang baru dibuang dilunturkan, badannya tak tersentak. look = lihat sahaja
bool fade(CPed *ped, bool look = false)
{
    bool found = false;
    for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation((RpClump *)ped->GetRwObject(), ABA_FLAG_ISPARTIAL); a; a = RpAnimBlendGetNextAssociation(a, ABA_FLAG_ISPARTIAL))
        if (a->GetAnimGrp() == ANIM_STD_PED && body_in(a->GetAnimId()) != Body::Free && a->GetBlendDelta() > (look ? -0.01f : -4.0f))
        {
            found = true;
            if (look)
                continue;
            a->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
            a->SetBlendDelta(-4.0f);
        }
    return found;
}

void respond(CPed *ped, CTask *task)
{
    ped->GetPedIntelligence()->GetTaskManager()->SetTask(task, CTaskManager::TASK_PRIORITY_PHYSICAL_RESPONSE, false);
}

// dia sudah terhempas di telefonnya, ped kita masih di udara: tanpa ini lompatannya disambung selepas bangun, dan dia mendarat sekali lagi
void forget_the_air(CTaskManager *tasks)
{
    CTask *air = tasks->GetTask(CTaskManager::TASK_PRIORITY_EVENT_RESPONSE_TEMP);
    if (air && air->GetTaskType() == CTaskTypes::TASK_COMPLEX_IN_AIR_AND_LAND)
        tasks->SetTask(NULL, CTaskManager::TASK_PRIORITY_EVENT_RESPONSE_TEMP, false);
}

void follow_body(Hurt &h, CPed *ped, int partial, bool ours, bool moves, uint32_t now)
{
    if (partial != h.partial)
        h.since_ms = now;
    if (body_in(partial) == Body::Down)
        h.down_ms = now;
    h.rose = body_in(partial) == Body::Rising || (h.rose && body_in(partial) != Body::Down);
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTask *response = in->GetTaskManager()->GetTask(CTaskManager::TASK_PRIORITY_PHYSICAL_RESPONSE);
    const int type = response ? response->GetTaskType() : (int)CTaskTypes::TASK_NONE;
    CTaskComplexFallAndGetUp *fall = type == CTaskTypes::TASK_COMPLEX_FALL_AND_GET_UP ? (CTaskComplexFallAndGetUp *)response : NULL;
    CTaskSimpleChoking *choke = type == CTaskTypes::TASK_SIMPLE_CHOKING ? (CTaskSimpleChoking *)response : NULL;
    const Body before = h.told, named = body_in(partial), told = !ours && named == Body::Rising && now - h.since_ms > RisesIn ? Body::Free : named;
    const int partial_before = h.partial;
    h.told = told;
    h.partial = partial;
    // mendarat dari tempat tinggi, ditarik keluar dari kereta: jatuh dan bangunnya sebahagian daripada task GTA yang lain
    if (!response && (in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_FALL) || in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_GET_UP) ||
                      in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_CAR_SLOW_BE_DRAGGED_OUT_AND_STAND_UP)))
    {
        h.left_ms = 0;
        return;
    }
    // Task yang membaringkannya dihentikan di tengah jalan (ditarik keluar dari kereta, kemudian dipindahkan): tiada siapa lagi memadam animasinya
    if (!response && told == Body::Rising && fade(ped, true))
    {
        h.left_ms = 0;
        respond(ped, new CTaskSimpleGetUp());
        return;
    }
    // Pemain PC yang ditarik dari motosikalnya: paketnya menyebut "berdiri", dan ped ni dikeluarkan sebelum GTA memberinya task jatuh
    CAnimBlendAssociation *off_bike = !response && !ours && told == Body::Free && !moves ? RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), ANIM_STD_BIKE_FALLOFF) : NULL;
    if (off_bike && off_bike->GetBlendDelta() >= 0.0f)
    {
        h.left_ms = h.alone_ms = 0;
        h.agreed = true;
        h.down_ms = now;
        respond(ped, new CTaskComplexFallAndGetUp(ANIM_STD_NUM, ANIM_STD_PED, 0));  // ANIM_STD_NUM = animasi itu diteruskan
        return;
    }
    if (response || told != Body::Free || !fade(ped, true))
        h.left_ms = 0;
    else if (!h.left_ms)
        h.left_ms = now ? now : 1;
    else if (now - h.left_ms > Flicker)
        fade(ped);
    // ditendang semasa terbaring: GTA memainkannya sendiri di dalam task jatuh
    const bool kicked = partial == ANIM_STD_HIT_FLOOR || partial == ANIM_STD_HIT_FLOOR_FRONT;
    if (told == Body::Down && (!response || choke || (fall && !fall->IsFalling() && before != Body::Down) ||
                               (fall && fall->IsFalling() && !kicked && partial != partial_before && !RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), (AnimationId)partial))))
    {
        fade(ped);
        forget_the_air(in->GetTaskManager());
        fall = new CTaskComplexFallAndGetUp(kicked ? ANIM_STD_KO_FRONT : (AnimationId)partial, ANIM_STD_PED, StayDown);
        respond(ped, fall);
        h.agreed = true;
        h.alone_ms = 0;
        return;  // subtasknya dicipta oleh GTA dalam frame ni
    }
    if (told == Body::Chokes)
    {
        if (choke)
            choke->UpdateChoke(ped, NULL, true);
        else if (!response)
            respond(ped, new CTaskSimpleChoking(NULL, true));
        h.agreed = h.agreed || !fall;
    }
    const bool agrees = fall ? told == Body::Down || told == Body::Rising : !choke || told == Body::Chokes;
    // Client lain belum pernah menyebutnya, atau dia ditarik keluar dari motosikal: PC menyebut "berdiri", yang bermula serentak dengan
    // jatuhnya. Selagi dia tak bergerak, GTA di sini yang menentukan
    const bool unsure = !ours && (!h.agreed || (fall && !moves && !h.rose && now - h.down_ms < FallsFor));
    if (agrees || unsure)
    {
        h.alone_ms = 0;
        h.agreed = h.agreed || (fall && told != Body::Free);
        if (agrees && fall && fall->IsFalling())
            fall->SetDownTime(told == Body::Down ? StayDown : 0);
        return;
    }
    if (!h.alone_ms)
        h.alone_ms = now ? now : 1;
    if (fall && h.agreed && fall->IsFalling())
        fall->SetDownTime(0);
    if (now - h.alone_ms < (h.agreed ? 2 * Flicker : Untold))
        return;
    respond(ped, NULL);
    fade(ped);
    ped->m_nPedFlags.bFallenDown = false;
    ped->m_nPedFlags.bStuckUnderCar = false;
    h.alone_ms = 0;
    h.agreed = false;
}

// Di telefon dia sendiri dia menyala semula selagi ada api di sekelilingnya (rawak, sampai 15 saat); di sini api itu lain, jadi badannya padam
// lebih awal atau menyala sendirian
void follow_flames(Hurt &h, CPed *ped, bool burns, uint32_t now)
{
    if (burns)
    {
        if (!ped->m_pFire)
            gFireManager.StartFire(ped, NULL, 0.8f, false, 7000, 100);  // macam CFire::ProcessFire untuk pemain
        if (ped->m_pFire)
            ped->m_pFire->m_nTimeToBurn = CTimer::GetTimeInMilliseconds() + Ahead;
        h.burned = ped->m_pFire != NULL;
        h.flames_ms = 0;
        return;
    }
    if (!ped->m_pFire)
    {
        h.burned = false;
        h.flames_ms = 0;
        return;
    }
    if (!h.flames_ms)
        h.flames_ms = now ? now : 1;
    if (now - h.flames_ms > (h.burned ? Flicker : Untold))
        ped->m_pFire->Extinguish();
}
}  // namespace

namespace mcsamp
{
namespace game
{
void remote_hurt(uint16_t id, CPed *ped, const OnFoot &d, uint32_t now)
{
    if (id >= Slots || !ped->GetRwObject())
        return;
    const HisAnimation his = his_animation(d);
    if (his.swims || !ped->IsAlive())
    {
        Hurts[id] = Hurt();
        return;
    }
    Hurt &h = Hurts[id];
    // jatuh dari motosikal: animasi keluar motosikal dan animasi jatuhnya satu nama
    const bool outside = his.ours && body_in(his.partial) != Body::Down && remote_lies_outside(d) && !ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR);
    h.outside_ms = !outside ? 0 : h.outside_ms ? h.outside_ms : now ? now : 1;
    follow_body(h, ped, h.outside_ms && now - h.outside_ms > 2 * Flicker ? (int)ANIM_STD_FALL_ONFRONT : his.partial, his.ours, d.lr || d.ud || std::hypot(d.vx, d.vy) > 0.02f, now);
    if (his.ours)
        follow_flames(Hurts[id], ped, his.burns, now);
}

void remote_hurt_reset(uint16_t id)
{
    if (id < Slots)
        Hurts[id] = Hurt();
}

bool remote_tells_cough(const CPed *ped)
{
    const int32_t id = remote_id_of(ped);
    const OnFoot *d = id >= 0 ? remote_sync((uint16_t)id) : NULL;
    return d && his_animation(*d).ours;
}
}  // namespace game
}  // namespace mcsamp
