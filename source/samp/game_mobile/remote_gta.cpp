// C++, source/samp/game_mobile/remote_gta.cpp, semua platform mobile (source GTA 2.10)
// S3 jambatan game: data on-foot pemain sendiri (paket 207 + 205) dan ped pemain lain. Panggil GTA ikut nama, tiada
// hook. Pemain lain = ped skrip (macam COMMAND_CREATE_CHAR: CCivilianPed MISSION_CHAR, task lalai berdiri) yang
// digerak dengan task CTaskSimpleGoToPoint ke arah sync (kakinya: remote_legs_gta.cpp) dan ditarik ke kedudukan sync,
// teleport bila jauh. Client lama guna CPlayerPed + hook CPad (input pemain lain); di sini tiada CPad, jadi lompat,
// tunduk, bidik dan tembak pemain lain dibuat dengan task dalam fasa S5 / S9.
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"
#include "../core/network.h"
#include "../core/object_edit.h"
#include "../core/rotation.h"
#include "../core/sync_report.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Control/script.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Fire.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Objects/CutsceneObject.h"
#include "Code/Objects/Object.h"
#include "Code/Core/player.h"
#include "Code/Event/Events.h"
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/FrontEnd/Radar.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Peds/CivilianPed.h"
#include "Code/Peds/copped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PedType.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Peds/population.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskBasic.h"
#include "Code/Task/TaskGoTo.h"
#include "Code/Task/TaskJumpFall.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskPlayer.h"
#include "Code/Task/TaskSecondary.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Heli.h"    // kolam kenderaan: slot = CHeli pada 32-bit, CPlane pada 64-bit (Pools.h)
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Vehicles/WaterLevel.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <vector>

namespace
{
using mcsamp::OnFoot;

constexpr int Slots = 1004;               // MAX_PLAYERS 0.3.7
constexpr float TeleportDistance = 4.0f;  // m: ped jauh dari kedudukan sync = terus pindah
constexpr float GoRadius = 0.5f;          // m: jejari sasaran task jalan
constexpr float GoAhead = 3.0f;           // m: sasaran task jalan di depan dia, supaya task tak habis di tengah jalan
constexpr float AirTeleportDistance = 6.0f;  // m: di udara / dalam air ped ikut laju sync; lebih jauh = terus pindah
constexpr uint32 GroundCheckMs = 200;
constexpr uint32 FloatMs = 150;
constexpr float SwimDepth = 0.65f;
constexpr uint32 SilentMs = 1000;  // tiada paket selama ni (lag, AFK): berdiri di kedudukan terakhir
constexpr uint32 EnterStartMs = 1000;  // RPC 26 sampai dulu, aksi "masuk kenderaan" dalam 207 menyusul
constexpr uint32 EnterQuitMs = 300;    // aksi "masuk kenderaan" hilang selama ni = dia batal
constexpr float EnterQuitDistance = 3.0f;  // m: client yang tak pernah hantar aksi tu: batal bila dia sudah di tempat lain
constexpr float WalkOffSpeed = 1.0f;       // m/s
constexpr uint32 OutsideMs = 3000;         // dia berdiri di luar, animasi keluar di sini belum habis (biasa 2 s)
constexpr float HeightSame = 0.35f, HeightMost = 1.0f;  // m: beza tinggi kaki yang biasa (cerun, tangga); SA-MP PC: lebih 1 m terus diletak
constexpr uint32 HeightMs = 300;           // beza tu mesti kekal selama ni
constexpr uint32 ChasesDoor = 15000;  // ms
constexpr float OtherDoor = 1.0f;     // m, ditambah lag
constexpr uint8_t SpecialDuck = 1, SpecialEnterVehicle = 3, SpecialExitVehicle = 4, SpecialCellphone = 11;  // SPECIAL_ACTION_*
constexpr uint16_t KeyFire = 4, KeySprint = 8, KeyEnterExit = 16, KeyJump = 32, KeyAim = 128;
constexpr int32 PedBlipSize = 3, MarkerSize = 2;  // PC: 0187 = 3 (dalam strim), 0168 = 2 (luar strim)
char BlipOwner[] = "samp";

struct RemotePed
{
    int32 handle = -1;      // indeks kolam ped (CPools::GetPedPool().GetIndex)
    int32 blip = 0;         // blip ikut ped
    int32 marker = 0;       // blip koordinat bila luar strim (208)
    uint32 color = 0;
    bool has_sync = false;
    bool dead = false;      // S9a: RPC 166 (mati sampai strim semula)
    bool thrown = false;    // tempat dan laju badannya semasa dia mati sudah dipakai
    uint32 died_ms = 0;
    uint32 seat_ms = 0;     // mati di tempat duduknya: bila, 0 = cara matinya sudah dipilih
    bool lies = false;      // badannya di atas tanah, bukan lagi di kerusi
    uint32 under_ms = 0;    // tanah di bawah mayatnya terakhir diperiksa
    float fall_time = 0.0f;  // dia mati semasa sudah jatuh: animasi itu disambung dari sini
    OnFoot sync;
    uint32 sync_ms = 0;
    bool surfing = false;  // S8c: ped diletak atas kenderaan ikut offset sync, kolisi ped dimatikan
    bool jump_key = false;  // KEY_JUMP dalam sync frame lepas (lompat bila baru ditekan)
    bool leaps = false;     // paketnya menyebut animasi melompat
    unsigned jumps = 0, air_frames = 0, water_frames = 0;
    bool rc_hidden = false;  // memandu kenderaan RC: tak dilukis
    bool ground = true;  // tanah di tempat dia sudah dimuat (disemak setiap GroundCheckMs)
    uint32 ground_ms = 0;
    uint32 hit_anim_until = 0;  // animasi kena tembak seterusnya (GTA pemain: 1.5 s / 2.5 s M4)
    uint32 float_ms = 0;  // mula terapung di permukaan tanpa task berenang, 0 = tidak
    bool seated = false;  // paket terakhir 200 / 211: 207 yang lama ialah tempat dia NAIK, tak dipakai lagi
    uint32 enter_ms = 0;  // task masuk kenderaan mula, 0 = tiada
    uint32 entering_ms = 0;  // kali terakhir 207 dia kata sedang masuk (aksi 3), 0 = belum pernah
    bool ghost = false;  // aksi 3 dia bukan animasi masuk: TogglePlayerGhostMode open.mp (server tulis 3 dalam setiap 207)
    bool ghost_sure = false;  // sesaat penuh begitu tanpa RPC 26. Baru turun dan aksi 3 = mungkin hantu, mungkin terus naik semula
    uint32 action3_ms = 0;  // aksi 3 tanpa animasi masuk di sini sejak bila, 0 = tiada
    uint32 outside_ms = 0;  // 207 dia kata sudah di luar sedangkan ped kita masih keluar, 0 = tidak
    uint8 held_back = 0;  // berapa paket berturut dia "berlari" di tempat yang sama: ditahan dinding, kenderaan atau orang
    bool lifted = false;  // berdiri atas benda yang tiada di sini: ped kita ditahan setinggi dia
    bool look_down = true;  // baru dicipta / dipindahkan: semak lantainya dulu sebelum dia sempat jatuh
    uint8 height_tries = 0;  // berapa kali diletak semula dan ditolak lagi
    uint32 height_ms = 0;    // kakinya lain tinggi sejak bila, 0 = sama
    uint32 floor_ms = 0;     // kali terakhir lantainya dicari
    uint32 height_ok_ms = 0;
    uint32 settled_ms = 0;  // kali terakhir lantainya disemak semula semasa dia berdiri diam
    uint16_t lost_door = 0xFFFF;  // kenderaan yang pintunya terlepas di sini (ia bergerak); di telefonnya dia masih mengejarnya
    bool lost_passenger = false;
    uint32 lost_ms = 0;
};
RemotePed Remotes[Slots];
uint32 HandleChanges = 1;  // bertambah setiap kali handle mana-mana slot berubah (remote_id_of)

// Aksi khas 3 (masuk kenderaan): orang dan kenderaan lalu menembusinya. Disusun semula setiap frame (remote_process);
// penunjuk ped dibanding sahaja, tak dibaca
struct Ghost
{
    const void *ped;
    CVector feet;  // ikut sync
};
std::vector<Ghost> Ghosts;

const Ghost *ghost_of(const void *ped)
{
    for (const Ghost &g : Ghosts)
        if (g.ped == ped)
            return &g;
    return NULL;
}

// Dia berdiri atas kenderaan yang diam (bumbung kereta kosong: client dia tak hantar id surf): kenderaan tu menahan dia
bool stands_on(const Ghost &g, const CPhysical *vehicle)
{
    if (vehicle->m_vecMoveSpeed.MagnitudeSqr() > 0.05f * 0.05f)
        return false;
    CVector up = vehicle->GetMatrix().GetUp();
    if (up.z < 0.5f)  // terbalik / terbaring
        up = CVector(0.0f, 0.0f, 1.0f);
    return DotProduct(g.feet - vehicle->GetPosition(), up) > 0.0f;
}

uint32 now_ms()
{
    return (uint32)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

CPed *remote_ped(uint16_t id)
{
    if (id >= Slots || Remotes[id].handle < 0)
        return NULL;
    return CPools::GetPedPool().GetAt(Remotes[id].handle);
}

// arah hadapan ped dari quaternion SA-MP (client lama CQuaternion::GetMatrix: lajur "up" RW = hadapan GTA)
float heading_of(const OnFoot &d)
{
    const float fx = 2.0f * (d.qx * d.qy + d.qz * d.qw);
    const float fy = d.qw * d.qw - d.qx * d.qx + d.qy * d.qy - d.qz * d.qz;
    return std::atan2(-fx, fy);
}

// warna pemain RGBA; alfa 0 = server sorok blip (SA-MP)
bool blip_visible(uint32 rgba)
{
    return (rgba & 0xFF) != 0 && mcsamp::settings().player_markers != 0;
}

void clear_blip(int32 &blip)
{
    if (blip)
        CRadar::ClearBlip(blip);
    blip = 0;
}

// GTA abaikan warna yang diberi masa blip dicipta (ped = merah ancaman, koordinat = kuning destinasi), jadi warna SA-MP
// ditulis selepas tu, macam client PC (0165 warna, 0168 saiz). Alfa warna dipakai: 20 = hampir tak nampak (pasukan lawan
// dalam mini game), FF = penuh. -1 = 250 slot radar penuh: tiada blip.
void dress_blip(int32 &blip, uint32 rgba, int32 size)
{
    if (blip == -1)
        blip = 0;
    if (!blip)
        return;
    CRadar::ChangeBlipColour(blip, rgba);
    CRadar::ChangeBlipScale(blip, size);
}

// Blip yang dibuat masa peta jeda terbuka dipaksa saiz 1 oleh GTA; saiz SA-MP dipasang semula bila peta ditutup
void blip_sizes_after_map()
{
    static bool map_open = false;
    const bool was_open = map_open;
    map_open = gMobileMenu.DisplayingMap;
    if (!was_open || map_open)
        return;
    for (RemotePed &r : Remotes)
    {
        if (r.blip)
            CRadar::ChangeBlipScale(r.blip, PedBlipSize);
        if (r.marker)
            CRadar::ChangeBlipScale(r.marker, MarkerSize);
    }
}

void set_ped_blip(uint16_t id, CPed *ped)
{
    RemotePed &r = Remotes[id];
    clear_blip(r.blip);
    if (!ped || !blip_visible(r.color))
        return;
    r.blip = CRadar::SetEntityBlip(BLIPTYPE_CHAR, CPools::GetPedPool().GetIndex(ped), 0, BLIPDISPLAY_BLIPONLY, BlipOwner);
    dress_blip(r.blip, r.color, PedBlipSize);
}

// Task jalan = CTaskSimpleGoToPoint terus sebagai task utama (bukan CTaskComplexGoToPointAndStandStill: task kompleks
// pilih lari bila sasaran < 10 m walaupun diminta pecut). Sampai sasaran = task habis, task lalai (berdiri) ambil alih.
void go_to(CPed *ped, CTask *primary, const CVector &goal, eMoveState state)
{
    if (primary && primary->GetTaskType() == CTaskTypes::TASK_SIMPLE_GO_TO_POINT)
    {
        CTaskSimpleGoToPoint *go = (CTaskSimpleGoToPoint *)primary;
        if ((go->GetTarget() - goal).Magnitude() > 0.3f)
            go->SetTarget(goal, GoRadius, false);
        go->SetMoveState(state);
        return;
    }
    ped->GetPedIntelligence()->GetTaskManager()->SetTask(new CTaskSimpleGoToPoint(state, goal, GoRadius, false, false),
                                                         CTaskManager::TASK_PRIORITY_PRIMARY, false);
}

void stop_going(CPed *ped)
{
    CTaskManager *tm = ped->GetPedIntelligence()->GetTaskManager();
    CTask *primary = tm->GetTask(CTaskManager::TASK_PRIORITY_PRIMARY);
    if (primary && primary->GetTaskType() == CTaskTypes::TASK_SIMPLE_GO_TO_POINT)
        tm->SetTask(NULL, CTaskManager::TASK_PRIORITY_PRIMARY, false);
}

// S8c: pemain ni menumpang kenderaan (S12b: atau objek server, id 2000 + objek; client lama CRemotePlayer::
// ProcessSurfing): ped diletak di matriks kenderaan / objek x
// offset sync setiap frame, laju = laju kenderaan, arah ikut sync. Kolisi ped dimatikan semasa menumpang (client lama
// SetCollisionChecking(false)): kenderaan tak tolak ped, dan GTA tak mula jatuh (CEventInAir abaikan ped tanpa kolisi).
// Offset tak sah (NaN / >= 100 m, wiki SA-MP "invisible" cheat) atau kenderaan tiada = gerak biasa ikut kedudukan sync.
CPhysical *surf_target(const OnFoot &d)
{
    const bool offset_ok = std::isfinite(d.sx) && std::isfinite(d.sy) && std::isfinite(d.sz) &&
                           std::fabs(d.sx) < 100.0f && std::fabs(d.sy) < 100.0f && std::fabs(d.sz) < 100.0f;
    if (offset_ok && d.surf_id >= 1 && d.surf_id < 2000)
        return mcsamp::game::vehicle_of(d.surf_id);
    if (offset_ok && d.surf_id >= 2000 && d.surf_id < 4000)
        return (CPhysical *)mcsamp::game::object_entity((uint16_t)(d.surf_id - 2000));  // S12b: objek server bergerak
    return NULL;
}

bool surf_remote(uint16_t id, CPed *ped)
{
    RemotePed &r = Remotes[id];
    const OnFoot &d = r.sync;
    CPhysical *v = surf_target(d);
    if (!v)
    {
        if (r.surfing)
        {
            ped->SetUsesCollision(true);
            r.surfing = false;
        }
        return false;
    }
    if (!mcsamp::game::ride_on(ped, v, CVector(d.sx, d.sy, d.sz)))
        return false;
    if (!r.surfing)
    {
        r.surfing = true;
        ped->SetUsesCollision(false);
        // jalan / lari ke kedudukan sync lama dihentikan: ped berdiri atas kenderaan (task lalai berdiri)
        stop_going(ped);
    }
    const float heading = heading_of(d);
    ped->SetHeading(heading);
    ped->m_fCurrentHeading = heading;
    ped->m_fDesiredHeading = heading;
    return true;
}

float synced_speed(const OnFoot &d)
{
    return std::sqrt(d.vx * d.vx + d.vy * d.vy) * 50.0f;
}

// Laju ped pemain lain di udara / dalam air = laju sync + 10% beza kedudukan setiap frame (SA-MP PC UpdateOnFootPosition;
// graviti GTA kemudian tolak 0.008, jadi beza tetap < 10 cm).
void follow_speed(CPed *ped, const OnFoot &d, const CVector &target)
{
    const CVector pos = ped->GetPosition();
    ped->SetMoveSpeed(d.vx + (target.x - pos.x) * 0.1f, d.vy + (target.y - pos.y) * 0.1f,
                      d.vz + (target.z - pos.z) * 0.1f);
}

// Di udara GTA tak menulis arah ke badan ped (CPed::UpdatePosition): dia kekal menghadap ke mana dia menghadap semasa kakinya terangkat, dan
// skrip payung terjun memusing serta mencondongkan badannya terus. Paketnya membawa putaran badannya yang penuh: 25% setiap 20 ms
void turn_in_air(CPed *ped, const OnFoot &d)
{
    if (ped->GetIsStanding() || d.qw * d.qw + d.qx * d.qx + d.qy * d.qy + d.qz * d.qz < 0.5f)
        return;
    const auto axes = [](const CVector &right, const CVector &forward, const CVector &up) {
        mcsamp::Axes a;
        a.right = {right.x, right.y, right.z};
        a.forward = {forward.x, forward.y, forward.z};
        a.up = {up.x, up.y, up.z};
        return a;
    };
    const auto write = [](CVector &to, const mcsamp::Vec &v) { to = CVector(v.x, v.y, v.z); };
    CVector right, forward, up;
    mcsamp::game::matrix_from_quat(d.qw, d.qx, d.qy, d.qz, right, forward, up);
    CMatrix &m = ped->GetMatrix();
    const mcsamp::Axes at = axes(m.GetRight(), m.GetForward(), m.GetUp()), want = axes(right, forward, up);
    mcsamp::Vec turn;
    const mcsamp::Axes next = mcsamp::turn_between(at, want, turn) ? mcsamp::turned(at, turn * (1.0f - std::pow(0.75f, CTimer::GetTimeStep()))) : want;
    write(m.GetRight(), next.right);
    write(m.GetForward(), next.forward);
    write(m.GetUp(), next.up);
    ped->m_fCurrentHeading = std::atan2(-next.forward.x, next.forward.y);  // mendarat: GTA menulisnya semula ke badan
}

void place_at(CPed *ped, const CVector &target, float heading)
{
    ped->Teleport(target, false);  // ped skrip: task (termasuk animasi S5) tak dibuang oleh Teleport
    ped->SetHeading(heading);
    ped->m_fCurrentHeading = heading;
    ped->m_fDesiredHeading = heading;
}

// Di tanah GTA gerakkan ped ikut langkah animasinya, dan laju langkah tu tak pernah tepat sama dengan laju dia: pemain yang
// berlari nampak sampai 3 m dari tempat dia, kemudian berjalan balik bila dia berhenti. Beza mendatar ditarik 10% setiap frame
// 50 fps macam SA-MP PC (PC tulis laju ped; di sini GTA kira semula laju tu dari animasi, jadi kedudukan yang ditarik).
void pull_to(CPed *ped, const CVector &target, float dist, float left = 0.9f)
{
    if (dist < 0.02f || !ped->GetIsStanding())
        return;
    const float part = 1.0f - std::pow(left, CTimer::GetTimeStep());
    const CVector pos = ped->GetPosition();
    ped->SetPosition(CVector(pos.x + (target.x - pos.x) * part, pos.y + (target.y - pos.y) * part, pos.z));
}

// GTA mula berenang hanya bila ped tenggelam 0.6 m (CPed::ProcessBuoyancy). Pemain yang masuk strim semasa sudah berenang laju
// di permukaan (0.2 m) tak pernah sampai ke situ: ped terapung dan "berlari" atas air. Dia terapung = diturunkan sekali ke had
// tu, GTA mula task berenang, dan kedudukannya kembali ke sync.
void start_swimming(RemotePed &r, CPed *ped, const CVector &target, uint32 now)
{
    float level = 0.0f;
    const bool floats = !ped->GetIsStanding() && ped->m_nPhysicalFlags.bIsInWater && std::fabs(r.sync.vz) < 0.02f &&
                        CWaterLevel::GetWaterLevel(target.x, target.y, target.z, &level, true, NULL) &&
                        level > target.z + 0.1f;
    if (!floats)
    {
        r.float_ms = 0;
        return;
    }
    if (!r.float_ms)
        r.float_ms = now ? now : 1;
    if (now - r.float_ms < FloatMs)
        return;
    r.float_ms = 0;
    const CVector pos = ped->GetPosition();
    ped->SetPosition(CVector(pos.x, pos.y, level - SwimDepth));
}

// Audit R4: pemain lain berenang. GTA beri ped skrip task berenang sendiri (CTaskComplexInWater); sasaran + gaya renang
// ikut sync, kedudukan ditarik ke sync. Tanpa ni ped berenang ke mana-mana dan dilompatkan setiap 3 m.
bool move_in_water(RemotePed &r, CPed *ped, const CVector &target, float dist, float dz, float heading, uint32 now)
{
    CTask *task = ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_SWIM);
    if (!task)
    {
        start_swimming(r, ped, target, now);
        return false;
    }
    const OnFoot &d = r.sync;
    ++r.water_frames;
    const bool jump_key = (d.keys & KeyJump) != 0;
    if (jump_key && !r.jump_key)
        mcsamp::game::remote_swim_jump((uint16_t)(&r - Remotes));  // keluar dari air: panjat dermaga / bot
    r.jump_key = jump_key;
    if (ped->m_pFire)
        ped->m_pFire->Extinguish();  // CTaskSimplePlayerOnFire: pemain yang berenang tak terbakar
    if (dist > AirTeleportDistance || std::fabs(dz) > AirTeleportDistance)
    {
        place_at(ped, target, heading);
        mcsamp::SyncOnFoot.jump();
        return true;
    }
    const float speed = std::sqrt(d.vx * d.vx + d.vy * d.vy) * 50.0f;
    CTaskSimpleSwim *swim = (CTaskSimpleSwim *)task;
    // laju renang dikira task dari animasi setiap frame (ProcessSwimmingResistance tulis semula laju ped), jadi beza
    // kedudukan dibetulkan terus, 10% setiap frame di 60 FPS
    const float part = 1.0f - std::pow(0.877f, CTimer::GetTimeStep());
    const CVector pos = ped->GetPosition() + part * (target - ped->GetPosition());
    ped->SetPosition(pos);
    // Task renang memusingkan ped ke arah sasarannya, jadi sasaran = depan arah muka dia. Dulu dia yang terapung di tempat
    // tak pernah berpusing. Jauh lebih 2 m = boleh renang laju, 0.1 m = terapung
    const float reach = speed > 0.3f ? 3.0f : 0.1f;
    CVector ahead(pos.x - std::sin(heading) * reach, pos.y + std::cos(heading) * reach, target.z);
    swim->SetTargetPos(ahead);
    swim->SetSwimSpeed((d.keys & KeySprint) || speed > 2.5f ? 2.0f : 1.0f);
    ped->m_fDesiredHeading = heading;
    return true;
}

// Audit R3: pemain lain di udara (lompat, jatuh, payung terjun, ditolak SetPlayerVelocity). Task jalan cuma gerak
// mendatar, jadi dulu ped jatuh sendiri ikut graviti dan dilompatkan setiap 3 m. Sekarang laju sync terus, termasuk masa
// animasi payung terjun (TASK_SIMPLE_NAMED_ANIM) main. Mendarat = GTA sendiri (kolisi tanah set bIsStanding).
bool move_in_air(RemotePed &r, CPed *ped, const CVector &target, float dist, float dz, float heading)
{
    const OnFoot &d = r.sync;
    const bool rising = d.vz > 0.03f, falling = d.vz < -0.05f;
    if (ped->GetIsStanding())
    {
        // dia di udara tapi ped kita masih berdiri (dia terjun dari bumbung / ditolak ke atas): lepaskan dari tanah bila
        // beza tinggi sudah nyata. Lompat biasa ditangani jump().
        if (!((falling && dz < -1.0f) || (rising && dz > 1.5f)))
            return false;
        ped->SetIsStanding(false);
    }
    else if (std::fabs(d.vz) < 0.01f && dist < 1.0f && std::fabs(dz) < 0.7f)
        return false;  // dia sudah di tanah dan ped hampir sampai: biar GTA mendarat
    ++r.air_frames;
    if (dist > AirTeleportDistance || std::fabs(dz) > AirTeleportDistance)
    {
        place_at(ped, target, heading);
        mcsamp::SyncOnFoot.jump();
    }
    follow_speed(ped, d, target);
    ped->m_fDesiredHeading = heading;
    turn_in_air(ped, d);
    return true;
}

// Tanah di tempat dia belum dimuat (lebih ~120 m dari kita, ground_gta.cpp): ped GTA jatuh tembus peta dan main animasi
// jatuh. Graviti ped tu dimatikan, laju ikut sync + pembetulan sampai tanah ada.
bool hold_over_missing_ground(RemotePed &r, CPed *ped, const CVector &target, float dist, float dz, float heading, uint32 now)
{
    if (now - r.ground_ms > GroundCheckMs)
    {
        r.ground_ms = now;
        r.ground = mcsamp::game::ground_ready(ped);
        ped->m_nPhysicalFlags.bDoGravity = r.ground;
    }
    if (r.ground)
        return false;
    if (dist > AirTeleportDistance || std::fabs(dz) > AirTeleportDistance)
    {
        place_at(ped, target, heading);
        mcsamp::SyncOnFoot.jump();
    }
    follow_speed(ped, r.sync, target);
    ped->m_fDesiredHeading = heading;
    turn_in_air(ped, r.sync);
    return true;
}

// peta, objek atau kenderaan di bawah kaki dia?
bool floor_under(const CVector &body)
{
    CColPoint point;
    CEntity *hit = NULL;
    return CWorld::ProcessVerticalLine(body, body.z - 1.0f - HeightSame, point, hit, true, true, false, true, false, false, NULL);
}

void lift(RemotePed &r, CPed *ped, bool on)
{
    if (r.lifted == on)
        return;
    r.lifted = on;
    ped->m_nPhysicalFlags.bDoGravity = !on;
    if (!on)
        ped->SetIsStanding(false);  // kalau tidak GTA membiarkan dia berdiri sampai 0.25 m di atas tanah
    static unsigned logs = 0;
    if (on && ++logs <= 20)
        mc_samp_log("remote player %d: nothing under his feet here at (%.1f, %.1f, %.1f), held at his height", (int)(&r - Remotes), r.sync.x, r.sync.y,
                    r.sync.z);
}

// Dia berdiri, tetapi kakinya lebih tinggi atau lebih rendah daripada ped kita: objek di bawahnya lambat sampai atau tiada di sini,
// SetPlayerPos menaikkan dia kurang daripada had pindah, atau ped kita terperangkap di bawah / di atas sesuatu. Dulu beza sampai 3 m
// kekal selamanya. SA-MP PC: lebih 1 m = terus diletak, kurang = ditarik setiap frame (terapung tepat di atas objek yang belum ada).
// Benar = dia ditahan di udara sekarang; baki gerakan (kaki, pusing) tetap macam di tanah.
bool stand_at_his_height(RemotePed &r, CPed *ped, const CVector &target, float dist, float dz, float heading, uint32 now)
{
    const bool stands = std::fabs(r.sync.vz) < 0.01f && dist < TeleportDistance && !ped->m_nPhysicalFlags.bIsInWater;
    if (!stands || (!r.lifted && !r.look_down && std::fabs(dz) < HeightSame))
    {
        lift(r, ped, false);
        r.height_ms = 0;
        if (!r.height_ok_ms)
            r.height_ok_ms = now ? now : 1;
        if (now - r.height_ok_ms > 2000)
            r.height_tries = 0;
        return false;
    }
    r.height_ok_ms = 0;
    if (r.lifted || r.look_down)
    {
        if (r.look_down || now - r.floor_ms > GroundCheckMs)
        {
            r.floor_ms = now;
            lift(r, ped, !floor_under(target));
        }
        r.look_down = false;
        if (!r.lifted)
            return false;
        const CVector pos = ped->GetPosition(), speed = ped->GetMoveSpeed();
        ped->SetMoveSpeed(speed.x, speed.y, 0.0f);
        ped->SetPosition(CVector(pos.x, pos.y, pos.z + dz * (1.0f - std::pow(0.8f, CTimer::GetTimeStep()))));
        ped->SetIsStanding(true);
        return true;
    }
    if (!r.height_ms)
        r.height_ms = now ? now : 1;
    // kedua-duanya berdiri, lebih 1 m bezanya: bukan cerun yang lewat sikit. Menunggu = ped kita merempuh apa yang dia pijak
    const bool other_level = std::fabs(dz) > HeightMost && ped->GetIsStanding() && !r.height_tries;
    if (!other_level && now - r.height_ms < HeightMs << (2 * r.height_tries))
        return false;
    if (dz > 0.0f && !floor_under(target))
    {
        r.look_down = true;
        return stand_at_his_height(r, ped, target, dist, dz, heading, now);
    }
    if (std::fabs(dz) > HeightMost || (synced_speed(r.sync) < 0.5f && dist < 0.5f))
    {
        // ada lantai, tapi ped kita di tingkat lain. Kalau sesuatu di sini terus menolaknya, cubaan seterusnya makin jarang
        place_at(ped, target, heading);
        mcsamp::SyncOnFoot.jump();
        r.height_ms = 0;
        r.height_tries = (uint8)std::min(r.height_tries + 1, 3);
    }
    return false;
}

// GTA tak menyemak lantai orang yang berdiri diam (CPhysical::ProcessCollision, pemain sahaja disemak): yang diletak separuh tenggelam dalam
// bumbung kereta atau sejengkal di atas tanah kekal begitu. Disemak semula selagi kakinya tak sama tinggi dengan dia
void settle(RemotePed &r, CPed *ped, float dz, uint32 now)
{
    if (r.lifted || !ped->GetIsStanding() || std::fabs(dz) < 0.06f || std::fabs(r.sync.vz) > 0.01f || ped->m_vecMoveSpeed.Magnitude() > 0.001f ||
        now - r.settled_ms < 500)
        return;
    r.settled_ms = now;
    ped->SetIsStanding(false);
    ped->SetWasStanding(true);
}

// Audit R1 + R2: KEY_JUMP baru ditekan = lompat GTA sebenar (CTaskComplexJump: lompat, panjat dinding / pagar kalau ada
// tepi, mendarat), daya lompat pemain. Dulu ped pemain lain meluncur atas tanah masa dia melompat. Tepi dicari macam
// pemain lewat pintu MC_SAMP_AS_PLAYER (remote_body_gta.cpp), panjat = remote_climb.
bool jump(uint16_t id, CPed *ped)
{
    RemotePed &r = Remotes[id];
    CPedIntelligence *in = ped->GetPedIntelligence();
    const bool key = (r.sync.keys & KeyJump) != 0;
    // di telefon, orang yang membidik bebas boleh melompat juga: paketnya menyebut lompatan tu
    const mcsamp::game::HisAnimation his = mcsamp::game::his_animation(r.sync);
    const bool leaps = his.ours && his.partial >= ANIM_STD_JUMP_LAUNCH && his.partial <= ANIM_STD_JUMP_GLIDE;
    const bool pressed = (key && !r.jump_key) || (leaps && !r.leaps);
    r.jump_key = key;
    r.leaps = leaps;
    if (in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_JUMP))
    {
        mcsamp::game::remote_landing(ped, r.sync.keys);
        return true;  // sedang melompat / memanjat: task jalan tak boleh ganti
    }
    if (!pressed || !ped->GetIsStanding() || ped->m_nPedFlags.bIsDucking)
        return false;
    // CTaskSimplePlayerOnFoot::PlayerControlZelda: tiada lompat masa bidik (bidik + lompat = tangkis tumbukan) atau
    // pegang senjata berat (minigun, pelancar roket, flamethrower)
    const CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, WEAPONSKILL_STD);
    if (((r.sync.keys & KeyAim) && !leaps) || (wi && (wi->m_nFlags & WEAPONINFO_HEAVY)))
        return false;
    CTaskComplexJump *task = new CTaskComplexJump(0);
    task->SetUsePlayerLaunchForce(true);
    in->GetTaskManager()->SetTask(task, CTaskManager::TASK_PRIORITY_PRIMARY, false);
    if (++r.jumps <= 3)
        mc_samp_log("remote player %u: jump #%u", (unsigned)id, r.jumps);
    return true;
}

// Dia batal naik kenderaan (stik ditolak ke tempat lain, kenderaan dipandu orang). SA-MP PC: stik dia ada dalam ped tu, jadi
// task GTA berhenti sendiri; ped kita akan terus mengejar pintu sampai 30 saat
bool gave_up_entering(RemotePed &r, const CPed *ped, uint32 now)
{
    if (!r.enter_ms)
    {
        r.enter_ms = now ? now : 1;
        r.entering_ms = 0;
    }
    if (r.seated || now - r.sync_ms > SilentMs)
        return false;
    if (r.sync.special_action == SpecialEnterVehicle && !r.ghost)
    {
        r.entering_ms = now ? now : 1;
        return false;
    }
    if (r.entering_ms)
        return mcsamp::game::his_animation(r.sync).ours || now - r.entering_ms > EnterQuitMs;
    if (now - r.enter_ms < EnterStartMs)
        return false;
    return (CVector(r.sync.x, r.sync.y, r.sync.z) - ped->GetPosition()).Magnitude2D() > EnterQuitDistance;
}

// Dia sudah di luar, ped kita masih main animasi keluar / tutup pintu: dia berjalan pergi (pemain GTA yang menolak stik pun tak
// tutup pintu), server pindahkan dia, atau ped kita tersekat (terbaring di bawah kenderaan tu, GTA tak bangunkan dia)
bool out_already(uint16_t id, RemotePed &r, const CPed *ped, uint32 now)
{
    const bool lies = r.has_sync && mcsamp::game::remote_names_partial(id, mcsamp::game::his_animation(r.sync)) && mcsamp::game::remote_lies_outside(r.sync) &&
                      (CVector(r.sync.x, r.sync.y, r.sync.z) - ped->GetPosition()).Magnitude2D() < TeleportDistance;
    if (!r.has_sync || r.seated || lies || now - r.sync_ms >= SilentMs || r.sync.special_action == SpecialExitVehicle ||
        (r.sync.special_action == SpecialEnterVehicle && !r.ghost))
    {
        r.outside_ms = 0;
        return false;
    }
    if (!r.outside_ms)
        r.outside_ms = now ? now : 1;
    return synced_speed(r.sync) > WalkOffSpeed || now - r.outside_ms > OutsideMs || mcsamp::game::remote_left_door_open(id, r.sync) ||
           (CVector(r.sync.x, r.sync.y, r.sync.z) - ped->GetPosition()).Magnitude2D() > TeleportDistance;
}

// task kenderaan dihentikan serta-merta (pintu dibebaskan, dia dikeluarkan) dan dia berada di tempat sync dia
void leave_vehicle_now(uint16_t id, CPed *ped, const char *why)
{
    const RemotePed &r = Remotes[id];
    mcsamp::game::remote_cut_vehicle_task(id, ped, true, &r.sync);
    place_at(ped, CVector(r.sync.x, r.sync.y, r.sync.z), heading_of(r.sync));
    static unsigned logs = 0;
    if (++logs <= 20 || logs % 50 == 0)
        mc_samp_log("remote player %u: %s", (unsigned)id, why);
}

// Berjalan ke pintu, atau keluar dari kenderaan yang bergerak (lompat, server keluarkan dia): animasi dari task GTA, tempatnya
// mengikut dia. Kalau dibiar, ped kita sampai 5 m di hadapan atau di belakang dia sampai dia duduk / bangun.
// close: tepat di tempatnya. Dekat dengan pintu, 0.3 m ke hadapan sudah cukup untuk ped ni mula membuka pintu, sedangkan dia mungkin masih
// dihalang orang
void follow_beside(const RemotePed &r, CPed *ped, uint32 now, bool close = false)
{
    if (r.seated || now - r.sync_ms > SilentMs)
        return;
    const float frames = r.held_back >= 2 ? 0.0f : std::fmin((float)(now - r.sync_ms) / 20.0f, 10.0f);
    const CVector pos = ped->GetPosition();
    const float dx = r.sync.x + r.sync.vx * frames - pos.x, dy = r.sync.y + r.sync.vy * frames - pos.y;
    const float dist = std::sqrt(dx * dx + dy * dy);
    if (dist > TeleportDistance)
    {
        // Dia melompat dari kereta KITA, yang di skrin ni sudah beberapa meter lebih jauh. Teleport GTA membuang animasi keluarnya
        if (!ped->m_nPedFlags.bInVehicle && ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_CAR_JUMP_OUT))
            ped->SetPosition(CVector(pos.x + dx, pos.y + dy, pos.z));
        else
            place_at(ped, CVector(r.sync.x, r.sync.y, r.sync.z), heading_of(r.sync));
    }
    if (dist < (close ? 0.02f : 0.3f) || dist > TeleportDistance)
        return;
    const float part = 1.0f - std::pow(close ? 0.7f : 0.9f, CTimer::GetTimeStep());
    ped->SetPosition(CVector(pos.x + dx * part, pos.y + dy * part, pos.z));
}

// S5b jetpack. Di udara laju diberi terus: laju sync + pembetulan ke kedudukan sync (macam client R5 lerp laju pemain lain). Di tanah dia
// berjalan dan berlari macam biasa (CTaskSimpleJetPack::ProcessAnims: SetRealMoveAnim)
void move_with_jetpack(uint16_t id, CPed *ped, const CVector &target, float dist, float dz, float heading)
{
    const OnFoot &d = Remotes[id].sync;
    const bool walks = mcsamp::game::remote_doing(d, ped) == mcsamp::game::Doing::Steps && std::fabs(dz) < 1.0f;
    mcsamp::game::remote_jetpack(ped, d, walks);
    ped->m_fDesiredHeading = heading;
    if (dist > AirTeleportDistance || std::fabs(dz) > AirTeleportDistance)
    {
        ped->Teleport(target, false);
        mcsamp::SyncOnFoot.jump();
        return;
    }
    ped->SetIsStanding(walks);
    if (!walks)
        return follow_speed(ped, d, target);
    mcsamp::game::remote_legs(id, ped, d, synced_speed(d));
    pull_to(ped, target, dist);
}

void move_remote(uint16_t id, CPed *ped, uint32 now)
{
    RemotePed &r = Remotes[id];
    if (now - r.sync_ms > SilentMs)
    {
        r.sync.vx = r.sync.vy = r.sync.vz = 0.0f;
        r.sync.keys &= (uint16_t)~(KeySprint | KeyJump);
    }
    const OnFoot &d = r.sync;
    // renang + task lain pulangkan kadar pusing pedstats (CPed::RestoreHeadingRate)
    ped->SetHeadingChangeRate(mcsamp::game::PlayerHeadingRate);
    // CPed::CalculateNewVelocity: pemain pusing laju penuh terus, ped biasa mula 10% (nampak lambat pusing)
    ped->m_fHeadingChangeRateAccel =
        CGeneral::LimitRadianAngle(ped->m_fDesiredHeading - ped->m_fCurrentHeading) < 0.0f ? -1.0f : 1.0f;
    if (surf_remote(id, ped))
        return;
    // ramalan ringkas sampai 10 frame (200 ms) selepas paket terakhir
    float frames = (float)(now - r.sync_ms) / 20.0f;
    if (frames > 10.0f)
        frames = 10.0f;
    if (r.held_back >= 2)
        frames = 0.0f;
    const CVector target(d.x + d.vx * frames, d.y + d.vy * frames, d.z + d.vz * frames);
    const CVector pos = ped->GetPosition();
    const float dx = target.x - pos.x, dy = target.y - pos.y, dz = target.z - pos.z;
    const float dist = std::sqrt(dx * dx + dy * dy);
    const float heading = heading_of(d);
    mcsamp::SyncOnFoot.add(id, std::sqrt(dist * dist + dz * dz));
    CPedIntelligence *in = ped->GetPedIntelligence();
    if (in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_JETPACK))
        return move_with_jetpack(id, ped, target, dist, dz, heading);
    if (in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_STEALTH_KILL))
        return;  // pisau dari belakang (penyerang / mangsa): GTA gerakkan kedua-dua ped
    if (ped->GetPedState() == PED_DIE_BY_STEALTH)
        ped->SetPedState(PED_IDLE);  // mangsa yang server biarkan hidup
    if (mcsamp::game::remote_climb(ped, d.keys, dist, dz))
        return;
    if (hold_over_missing_ground(r, ped, target, dist, dz, heading, now))
        return;
    if (move_in_water(r, ped, target, dist, dz, heading, now))
        return;
    if (!stand_at_his_height(r, ped, target, dist, dz, heading, now) && move_in_air(r, ped, target, dist, dz, heading))
        return;
    settle(r, ped, dz, now);
    if (dist > TeleportDistance || std::fabs(dz) > 3.0f)
    {
        ped->Teleport(target, false);  // ped skrip: task (termasuk animasi S5) tak dibuang oleh Teleport
        r.look_down = true;
        mcsamp::game::weapon_end_fight(ped);
        // SetPlayerPos di telefonnya membuang task telefon juga (kalau dia masih bercakap, ia dimulakan semula)
        if (CTask *phone = d.special_action == SpecialCellphone ? NULL : in->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE))
            if (phone->MakeAbortable(ped, CTask::ABORT_PRIORITY_IMMEDIATE, NULL))
                in->GetTaskManager()->SetTask(NULL, CTaskManager::TASK_PRIORITY_PRIMARY, false);
        ped->SetHeading(heading);
        ped->m_fCurrentHeading = heading;
        ped->m_fDesiredHeading = heading;
        mcsamp::SyncOnFoot.jump();
        // Lantainya disemak sekarang juga: satu frame tanpa lantai sudah cukup untuk GTA memulakan jatuh, dan dia mendarat di udara
        stand_at_his_height(r, ped, target, 0.0f, 0.0f, heading, now);
        return;
    }
    pull_to(ped, target, dist);
    // S5 ApplyAnimation pada pemain ni: animasi dibiar habis / ClearAnimations; tiada task jalan yang menggantinya.
    if (in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_NAMED_ANIM))
    {
        ped->m_fDesiredHeading = heading;  // SetPlayerFacingAngle
        return;
    }
    if (in->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE) || in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_HANDS_UP))
    {
        // Pemain GTA boleh berjalan sambil bertelefon dan menyimpan telefonnya (animasi separuh badan sahaja). Yang diangkat tangannya semasa
        // berjalan pun terus bergerak
        mcsamp::game::remote_legs(id, ped, d, synced_speed(d));
        ped->m_fDesiredHeading = heading;
        return;
    }
    if (jump(id, ped))
    {
        ped->m_fDesiredHeading = heading;
        return;
    }
    CTaskManager *tasks = in->GetTaskManager();
    for (const int k : {CTaskManager::TASK_PRIORITY_PHYSICAL_RESPONSE, CTaskManager::TASK_PRIORITY_EVENT_RESPONSE_TEMP,
                        CTaskManager::TASK_PRIORITY_EVENT_RESPONSE_NONTEMP})
        if (tasks->GetTask(k))
        {
            // jatuh, mendarat, bangun semula: animasi GTA memegang seluruh badannya, kaki di bawahnya kekal (macam pemain GTA)
            mcsamp::game::remote_landing(ped, d.keys);
            // Dipukul sambil duduk: GTA menamatkan duduk yang tak dipegang selama 5 frame, dan di sini ia bermula semula setiap kali
            if (CTaskSimpleDuck *duck = in->GetTaskDuck(true))
                duck->ForceStopMove();
            ped->m_fDesiredHeading = heading;
            return;
        }
    const float speed = synced_speed(d);
    const bool moving = speed > 0.5f;
    const float ahead = moving ? GoAhead * 50.0f / speed : 0.0f;
    const CVector goal(target.x + d.vx * ahead, target.y + d.vy * ahead, target.z);
    // S5c bidik: gerak strafe ikut task senjata
    if (mcsamp::game::weapon_remote_strafe(id, ped, goal, heading))
    {
        if (ped->m_nPedFlags.bIsDucking)
            mcsamp::game::remote_crouch(id, ped, d);  // membidik sambil mencangkung: berguling ke sisi, merangkak ke depan dan ke belakang
        return;
    }
    ped->m_fDesiredHeading = heading;
    if (ped->m_nPedFlags.bIsDucking)
    {
        mcsamp::game::remote_crouch(id, ped, d);
        stop_going(ped);
        return;
    }
    // Turutan CTaskSimplePlayerOnFoot::ProcessPed: kuda-kuda tumbuk dan senjata dua tangan menggerakkan kakinya sendiri
    using mcsamp::game::Doing;
    CTaskSimpleUseGun *gun = in->GetTaskUseGun();
    // Kuda-kuda yang baru bermula tak disentuh kakinya: kaki yang berdiri semula memadam kuda-kuda tu, dan GTA hanya menyambungnya selepas
    // semua tumbukannya habis
    const bool stands = !d.lr && !d.ud;
    const Doing doing = !in->GetTaskFighting() ? Doing::Steps : stands && mcsamp::game::weapon_fight_new(id) ? Doing::Fights : mcsamp::game::remote_doing(d, ped);
    if ((doing != Doing::Steps && (doing != Doing::Unknown || !moving)) ||
        (gun && gun->GetWeaponInfo() && !gun->GetWeaponInfo()->IsWeaponFlagSet(WEAPONINFO_AIMWITHARM)))
    {
        stop_going(ped);
        return;
    }
    if (!mcsamp::game::remote_legs(id, ped, d, speed))
    {
        stop_going(ped);  // task lalai = berdiri; pusing ikut arah sync (CPed::CalculateNewVelocity pusing ke m_fDesiredHeading)
        return;
    }
    if (speed < 0.5f)
        pull_to(ped, target, dist, 0.5f);  // kakinya berlari di tempat (dinding, kenderaan): ped ni tak boleh pergi tanpa dia
    // Task jalan menyimpan keadaan gerak dan arah muka sepanjang frame GTA; kakinya sudah diuruskan (pintu mc_samp_legs)
    go_to(ped, tasks->GetTask(CTaskManager::TASK_PRIORITY_PRIMARY), CVector(pos.x - std::sin(heading) * GoAhead, pos.y + std::cos(heading) * GoAhead, target.z),
          std::max(ped->GetMoveState(), PEDMOVE_WALK));
}
}  // namespace

namespace mcsamp
{
namespace game
{
// client lama CQuaternion::SetFromMatrix (RwMatrix: right = kanan, up = hadapan GTA, at = atas GTA), dinormal
void quat_from_matrix(const CMatrix &m, float &qw, float &qx, float &qy, float &qz)
{
    const CVector &right = m.GetRight(), &fwd = m.GetForward(), &up = m.GetUp();
    qw = std::sqrt(std::fmax(0.0f, 1.0f + right.x + fwd.y + up.z)) * 0.5f;
    qx = std::sqrt(std::fmax(0.0f, 1.0f + right.x - fwd.y - up.z)) * 0.5f;
    qy = std::sqrt(std::fmax(0.0f, 1.0f - right.x + fwd.y - up.z)) * 0.5f;
    qz = std::sqrt(std::fmax(0.0f, 1.0f - right.x - fwd.y + up.z)) * 0.5f;
    qx = std::copysign(qx, up.y - fwd.z);
    qy = std::copysign(qy, right.z - up.x);
    qz = std::copysign(qz, fwd.x - right.y);
    const float n = std::sqrt(qw * qw + qx * qx + qy * qy + qz * qz);
    if (n > 0.0001f)
    {
        qw /= n;
        qx /= n;
        qy /= n;
        qz /= n;
    }
}

// client lama CQuaternion::GetMatrix (RwMatrix right / up / at = GTA kanan / hadapan / atas), songsang
// quat_from_matrix (S6b kenderaan pemain lain, S7b treler)
void matrix_from_quat(float w, float x, float y, float z, CVector &right, CVector &fwd, CVector &up)
{
    const float sqw = w * w, sqx = x * x, sqy = y * y, sqz = z * z;
    right.x = sqx - sqy - sqz + sqw;
    fwd.y = -sqx + sqy - sqz + sqw;
    up.z = -sqx - sqy + sqz + sqw;
    fwd.x = 2.0f * (x * y + z * w);
    right.y = 2.0f * (x * y - z * w);
    up.x = 2.0f * (x * z - y * w);
    right.z = 2.0f * (x * z + y * w);
    up.y = 2.0f * (y * z + x * w);
    fwd.z = 2.0f * (y * z - x * w);
}

bool shoot_button()
{
    return CTouchInterface::IsTouched(CTouchInterface::WIDGET_ATTACK, NULL, 0) ||
           CTouchInterface::IsTouched(CTouchInterface::WIDGET_VC_SHOOT, NULL, 0) ||
           CTouchInterface::IsTouched(CTouchInterface::WIDGET_VC_SHOOT_ALT, NULL, 0);
}

// KEY_FIRE = jari pada butang serang / tembak, macam butang tetikus di PC. Task senjata GTA sendiri kekal "menembak" sampai
// animasinya habis (setengah saat selepas jari diangkat), jadi ia bukan ukuran: orang lain nampak api atau tembakan lebihan.
// Senjata teropong dan roket (yang melepaskan tembakan bila jari DIANGKAT): dari saat tu sampai animasi tembaknya habis.
static bool fire_key(CPlayerPed *p)
{
    const CWeapon *w = p->GetWeapon();
    static int32 Type = -1, Ammo;
    static uint32 Frame;
    static bool Shot;  // peluru berkurang sejak frame lepas: tembakan akhir selepas jari diangkat, butang joypad
    if (Frame != CTimer::m_FrameCounter)
    {
        // bom tangan dan satchel lepas dari tangan lama selepas jari diangkat: kalau dikira, orang lain nampak dua balingan.
        // Peluru yang habis semasa dalam kenderaan (fungsi ni tak dipanggil) pun bukan tembakan baru
        Shot = CTimer::m_FrameCounter - Frame == 1 && Type == (int32)w->m_eWeaponType && (int32)w->m_nAmmoTotal < Ammo &&
               Type >= WEAPONTYPE_PISTOL && Type != WEAPONTYPE_REMOTE_SATCHEL_CHARGE;
        Type = (int32)w->m_eWeaponType;
        Ammo = (int32)w->m_nAmmoTotal;
        Frame = CTimer::m_FrameCounter;
    }
    if (Type >= WEAPONTYPE_COUNTRYRIFLE && Type <= WEAPONTYPE_ROCKETLAUNCHER_HS)
    {
        const CTaskSimpleUseGun *gun = p->GetPedIntelligence()->GetTaskUseGun();
        return gun && gun->GetIsFiring();
    }
    return shoot_button() || Shot;
}

// Telefon dan gamepad: kekunci dikira dari butang GTA dan apa yang ped sedang buat
static void touch_keys(CPlayerPed *p, CPedIntelligence *in, OnFoot &d)
{
    // Butang ditekan = kekunci, walau GTA tak guna (PC baca pad terus: tenaga habis, sedang animasi). Semasa animasi
    // server (ApplyAnimation) GTA sorok butang lari + tumbuk; server biasa minta "SPACE / klik untuk berhenti", jadi
    // butang tu kekal di skrin selagi animasi main.
    if (local_animation_ours() && !special_local_restricted() && !object_editing())
    {
        keep_sprint_button();
        keep_attack_button();
    }
    if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_BUTTON_SPRINT, NULL, 0) ||
        CTouchInterface::IsTouched(CTouchInterface::WIDGET_SPRINT, NULL, 0) || p->GetMoveState() == PEDMOVE_SPRINT)
        d.keys |= KeySprint;
    if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_ENTER_CAR, NULL, 0))
        d.keys |= KeyEnterExit;
    if (in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_JUMP))
        d.keys |= KeyJump;
    if (const CTaskSimpleSwim *swim = in->GetTaskSwim())
    {
        // butang renang mudah alih lain dari butang lari; menyelam = KEY_FIRE, lompat keluar air = KEY_JUMP (pad PC):
        // pemain lain main animasi renang ikut kekunci ni
        if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_BUTTON_SWIM, NULL, 0) || swim->m_nSwimState == SWIM_CRAWL)
            d.keys |= KeySprint;
        if (swim->m_nSwimState == SWIM_DIVE)
            d.keys |= KeyFire;
        if (swim->m_nSwimState == SWIM_JUMP)
            d.keys |= KeyJump;
    }
    if (in->GetTaskJetPack())
    {
        // pad PC: pecut = naik, lompat = turun
        CPad *pad = CPad::GetPad(0);
        d.keys |= (uint16_t)((pad->GetAccelerate() ? KeySprint : 0) | (pad->GetBrake() ? KeyJump : 0));
    }
    const CTaskSimpleFight *fight = in->GetTaskFighting();
    if (fight && fight->GetCurrentCommand() == MCOMMAND_BLOCK)
        d.keys |= KeyAim | KeyJump;  // tangkis (joypad)
    // S5c: bidik (KEY_HANDBRAKE) + tembak / tumbuk (KEY_FIRE) macam pad PC: pemain lain bidik + tembak ikut kekunci ni
    if (TheCamera.IsTargetingActive(p))
        d.keys |= KeyAim;
    // butang payung terjun = KEY_FIRE di PC
    if (fire_key(p) || CTouchInterface::IsTouched(CTouchInterface::WIDGET_PARACHUTE, NULL, 0))
        d.keys |= KeyFire;
    gamepad_keys(d.keys, d.weapon);
}

// client lama CLocalPlayer::SendOnFootFullSyncData (CQuaternion::SetFromMatrix, GetKeys, GetCurrentWeapon)
bool local_onfoot(OnFoot &d, bool dying)
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p || p->m_nPedFlags.bInVehicle || (p->m_nHealth <= 0.0f && !dying))
        return false;
    d = OnFoot();
    const CMatrix &m = p->GetMatrix();
    const CVector &pos = p->GetPosition();
    d.x = pos.x;
    d.y = pos.y;
    d.z = pos.z;
    quat_from_matrix(m, d.qw, d.qx, d.qy, d.qz);
    d.vx = p->m_vecMoveSpeed.x;
    d.vy = p->m_vecMoveSpeed.y;
    d.vz = p->m_vecMoveSpeed.z;
    const float h = p->m_nHealth, a = p->m_nArmour;
    d.health = h <= 0.0f ? 0 : h >= 255.0f ? 255 : (uint8_t)h;
    d.armour = a <= 0.0f ? 0 : a >= 255.0f ? 255 : (uint8_t)a;
    d.weapon = (uint8_t)(p->GetWeapon()->m_eWeaponType & 0x3F);
    CPad *pad = CPad::GetPad(0);
    d.lr = (uint16_t)pad->GetPedWalkLeftRight();
    d.ud = (uint16_t)pad->GetPedWalkUpDown();
    CPedIntelligence *in = p->GetPedIntelligence();
    d.keyboard = keyboard_sync(p, d);
    if (!d.keyboard)
        touch_keys(p, in, d);
    d.ducking = p->m_nPedFlags.bIsDucking;
    d.entering = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER) ||
                 in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER);
    if (d.ducking)
        d.special_action = SpecialDuck;
    return true;
}

// S4 /save /rs (client lama MC_SavePos): kenderaan yang dinaiki atau ped, sudut darjah (CPlaceable::GetHeading)
bool local_place(Place &p)
{
    CPlayerPed *ped = FindPlayerPed(-1);
    if (!ped)
        return false;
    p = Place();
    CVehicle *v = ped->m_nPedFlags.bInVehicle ? FindPlayerVehicle(-1, false) : NULL;
    CPlaceable *e = v ? (CPlaceable *)v : (CPlaceable *)ped;
    const CVector &pos = e->GetPosition();
    p.x = pos.x;
    p.y = pos.y;
    p.z = pos.z;
    p.heading = e->GetHeading() * 57.29578f;
    if (v)
    {
        p.vehicle = true;
        p.model = v->GetModelIndex();
        p.color1 = v->m_colour1;
        p.color2 = v->m_colour2;
    }
    else
        p.model = ped->GetModelIndex();
    return true;
}

int32_t money()
{
    return CWorld::Players[0].Score;
}

bool is_ped_skin(int model)
{
    return model >= 0 && model < NUM_MODEL_INFOS && CModelInfo::GetModelInfo(model) &&
           CModelInfo::GetModelInfo(model)->GetModelType() == MI_TYPE_PED;
}

bool load_ped_model(int model)
{
    return is_ped_skin(model) && require_model(model);
}

bool ped_room()
{
    return CPools::GetPedPool().GetNoOfFreeSpaces() > 0 && CPools::GetPedIntelligencePool().GetNoOfFreeSpaces() > 0;
}

// COMMAND_CREATE_CHAR: CCivilianPed MISSION_CHAR + task lalai berdiri. Ped boleh kena tembak / tumbuk macam ped biasa (audit
// R25): bendera kalis rosak buat GTA pulang sebelum ComputeDamageResponse, jadi pintu #38 tak pernah hantar GiveDamage bila
// kita tembak dia. Nyawa ped dia tetap tak berubah: pintu #38 pulang 1 untuk ped pemain lain (nyawa = sync dia).
// Otak ped = DECISION_MAKER_PED_EMPTY + pintu CEventGroup::Add: tiada lari / lawan / elak sendiri (audit R7).
bool remote_create(const RemoteInfo &info)
{
    if (info.id >= Slots)
        return false;
    remote_destroy(info.id);
    int32 model = info.skin;
    if (!load_ped_model(model))
    {
        mc_samp_log("remote player %u: skin %d could not be loaded, using skin 0", (unsigned)info.id, (int)model);
        model = 0;
        if (!load_ped_model(model))
            return false;
    }
    if (!ped_room())
    {
        mc_samp_log("remote player %u: GTA has no room for another ped", (unsigned)info.id);
        return false;
    }
    CCivilianPed *ped = new CCivilianPed(PEDTYPE_CIVMALE, model);
    ped->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(999999, true, false, 8.0f), false);
    ped->SetCharCreatedBy(MISSION_CHAR);
    remote_player_rules(ped, player(info.id).npc);
    ped->GetPedIntelligence()->SetPedDecisionMakerType(CDecisionMakerTypes::DECISION_MAKER_PED_EMPTY);
    if (settings().cj_walk)
        ped->m_motionAnimGroup = ANIM_PLAYER_PED;
    const float heading = info.angle * 3.14159265f / 180.0f;
    ped->SetPosition(CVector(info.x, info.y, info.z));
    ped->SetHeading(heading);
    ped->m_fCurrentHeading = heading;
    ped->m_fDesiredHeading = heading;
    CWorld::Add(ped);
    // model dipegang ped (rujukan RwObject); tanda "misi perlukan" dibuang supaya skin yang tak dipakai lagi boleh dibuang
    // dari memori (dulu setiap skin yang pernah nampak kekal dimuat)
    release_model(model);
    CPopulation::ms_nTotalMissionPeds++;
    RemotePed &r = Remotes[info.id];
    r = RemotePed();
    r.handle = CPools::GetPedPool().GetIndex(ped);
    ++HandleChanges;
    r.color = info.color;
    set_ped_blip(info.id, ped);
    return true;
}

void remote_destroy(uint16_t id)
{
    if (id >= Slots)
        return;
    RemotePed &r = Remotes[id];
    clear_blip(r.blip);
    CPed *ped = remote_ped(id);
    special_remote_cleanup(id, ped);  // S5b: objek di tangan, kesan kencing, gari, jetpack
    weapon_remote_cleanup(id, ped);   // S5c: task bidik, model senjata
    head_look_reset(id);
    remote_body_reset(id);
    remote_legs_reset(id);
    remote_door_reset(id);
    vehicle_remote_cleanup(id);       // S6b: kenderaan yang dipandu kembali ke GTA (RemoveThisPed: STATUS_ABANDONED)
    vehicle_weapon_cleanup(id);       // S9g
    turret_cleanup(id);               // S9h
    if (ped)
        CTheScripts::RemoveThisPed(ped);
    const int32 marker = r.marker;
    r = RemotePed();
    ++HandleChanges;
    r.marker = marker;  // blip luar strim diurus oleh remote_marker
}

void remote_onfoot(uint16_t id, const OnFoot &d)
{
    if (id >= Slots)
        return;
    RemotePed &r = Remotes[id];
    const uint32 now = now_ms();
    if (r.has_sync && now != r.sync_ms)
    {
        const float moved = std::hypot(d.x - r.sync.x, d.y - r.sync.y), could = std::hypot(d.vx, d.vy) * (float)(now - r.sync_ms) / 20.0f;
        r.held_back = could > 0.05f && moved < 0.2f * could ? (uint8)std::min(r.held_back + 1, 2) : 0;
    }
    r.sync = d;
    r.sync_ms = now;
    r.has_sync = true;
    if (r.seated && d.special_action == SpecialEnterVehicle)
        r.ghost = true;  // baru keluar dari kenderaan dan "sedang masuk" lagi
    r.seated = false;
    if (CPed *ped = remote_ped(id))
    {
        // nyawa tak pernah 0 di sini: mati pemain lain ikut server (S9)
        ped->m_nHealth = d.health > 0 ? (float)d.health : 1.0f;
        ped->m_nArmour = (float)d.armour;
    }
}

void remote_seated(uint16_t id)
{
    if (id < Slots)
        Remotes[id].seated = true;
}

bool remote_has_died(uint16_t id)
{
    return id < Slots && Remotes[id].died_ms;
}

void remote_enters(uint16_t id)
{
    if (id < Slots)
        Remotes[id].enter_ms = Remotes[id].entering_ms = 0;
}

void remote_skin(uint16_t id, int32_t skin)
{
    CPed *ped = remote_ped(id);
    if (!ped || (int32)ped->GetModelIndex() == skin)
        return;
    if (!load_ped_model(skin))
    {
        mc_samp_log("remote player %u: skin %d could not be loaded", (unsigned)id, (int)skin);
        return;
    }
    swap_ped_model(ped, skin);
    release_model(skin);
    remote_player_rules(ped, player(id).npc);
    ped->GetPedIntelligence()->SetPedDecisionMakerType(CDecisionMakerTypes::DECISION_MAKER_PED_EMPTY);  // SetModelIndex tukar
    if (settings().cj_walk)
        ped->m_motionAnimGroup = ANIM_PLAYER_PED;
}

void remote_color(uint16_t id, uint32_t rgba)
{
    if (id >= Slots)
        return;
    RemotePed &r = Remotes[id];
    r.color = rgba;
    set_ped_blip(id, remote_ped(id));
    if (r.marker && blip_visible(rgba))
        dress_blip(r.marker, rgba, MarkerSize);
    else
        clear_blip(r.marker);
}

void remote_marker(uint16_t id, bool show, float x, float y, float z, uint32_t rgba)
{
    if (id >= Slots)
        return;
    RemotePed &r = Remotes[id];
    if (!show || !blip_visible(rgba))
    {
        clear_blip(r.marker);
        return;
    }
    clear_blip(r.marker);
    r.marker = CRadar::SetCoordBlip(BLIPTYPE_COORDS, CVector(x, y, z), 0, BLIPDISPLAY_BLIPONLY, BlipOwner);
    dress_blip(r.marker, rgba, MarkerSize);
}

bool remote_give_up_marker()
{
    for (int id = Slots - 1; id >= 0; id--)
    {
        int32 &marker = Remotes[id].marker;
        if (marker && CRadar::GetActualBlipArrayIndex(marker) != -1)
        {
            clear_blip(marker);
            return true;
        }
    }
    return false;
}

CPed *remote_ped_of(uint16_t id)
{
    return remote_ped(id);
}

void swap_ped_model(CPed *ped, int model)
{
    // cara GTA CClothes::RebuildPlayer: senarai animasi dikeluarkan dari klump lama dan diberi kepada klump baru. Task
    // (tari, tumbuk, bidik, telefon) simpan penunjuk animasi; kalau klump lama dibuang terus, penunjuk tu berjuntai dan
    // GTA crash masa task habis. Task IK (pandang kepala) pegang tulang klump lama: dibuang dulu.
    RpClump *old_clump = (RpClump *)ped->GetRwObject();
    CAnimBlendAssociation *anims =
        old_clump && RpAnimBlendClumpGetFirstAssociation(old_clump) ? RpAnimBlendClumpExtractAssociations(old_clump) : NULL;
    ped->GetPedIntelligence()->GetTaskManager()->SetTaskSecondary(NULL, CTaskManager::TASK_SECONDARY_IK);
    ped->DeleteRwObject();
    ped->m_nModelIndex = -1;
    ped->SetModelIndex(model);
    if (anims)
        RpAnimBlendClumpGiveAssociations((RpClump *)ped->GetRwObject(), anims);
    // suara (sakit, langgar, gaduh) ikut skin baru: SA-MP PC panggil Initialise selepas setiap tukar skin
    ped->m_PedSpeechAudioEntity.Terminate();
    ped->m_PedSpeechAudioEntity.Initialise(ped);
}

// S9a: RPC 166 pemain lain mati (client lama CRemotePlayer::HandleDeath -> SetDead: Teleport ke tempat sendiri = task
// dibuang, nyawa 0, ScriptCommand kill_actor 0x321). 0x321 dalam source ni = EXPLODE_CHAR_HEAD (tembakan kepala
// sniper): PC / R5 guna CPlayerPed (kepala pemain tak pecah) tapi ped kita CCivilianPed kalis rosak, jadi guna TASK_DIE
// (1470: CTaskComplexDie KO depan lewat GivePedScriptedTask) = jatuh mati tanpa kepala pecah. Mayat kekal sampai strim semula
// masa dia spawn (open.mp / 0.3.7).
// Dalam kenderaan: badannya kekal di situ. Task GTA yang sama berjalan di telefonnya sendiri: terkulai di kerusi, jatuh keluar bila
// kenderaan itu perlahan, hangus bersama kenderaan yang meletup (R5 menariknya keluar dahulu, jadi orang lain nampak dia mati di
// sebelah kereta). Kenderaan itu sendiri kosong bagi sync: lihat vehicle_unoccupied
// WEAPONTYPE_EXPLOSION = terus terkulai di kerusinya
static void fall_dead(CPed *ped, eWeaponType cause, AnimationId falls = ANIM_STD_KO_FRONT)
{
    CTaskComplexDie *task = new CTaskComplexDie(cause, ANIM_STD_PED, falls, falls == ANIM_STD_KO_FRONT ? 4.0f : 1000.0f, 0.0f, false, false, 0, false);
    CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, task, true);
    ped->GetPedIntelligence()->AddEvent(e, false);
}

// Animasi jatuh yang sedang main (dilanggar): dia mati terbaring, tak bangun dahulu untuk jatuh sekali lagi
static CAnimBlendAssociation *falling(CPed *ped)
{
    for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation((RpClump *)ped->GetRwObject()); a; a = RpAnimBlendGetNextAssociation(a))
        if (a->GetAnimGrp() == ANIM_STD_PED && a->GetAnimId() >= ANIM_STD_KO_FRONT && a->GetAnimId() <= ANIM_STD_HIGHIMPACT_RIGHT && a->GetAnimId() != ANIM_STD_CHOKING_GAS &&
            a->GetBlendAmount() > 0.5f)
            return a;
    return NULL;
}

// Letupan dan langgaran mencampaknya di telefonnya sendiri: dari tempat dan laju yang sama, fizik GTA membawa badannya ke tempat yang sama
static void throw_body(CPed *ped, const OnFoot &d)
{
    const CVector at(d.x, d.y, d.z);
    if ((at - ped->GetPosition()).MagnitudeSqr() < 10.0f * 10.0f)
        ped->SetPosition(at);
    ped->SetMoveSpeed(d.vx, d.vy, d.vz);
    if (std::fabs(d.vz) > 0.01f)  // ped yang "berdiri" tak dikira jatuhnya: dia tergantung di udara
        ped->SetIsStanding(false);
}

// Cara dia mati di tempat duduknya, sama dengan pilihan GTA untuk pemain (CTaskComplexDieInCar). false = tunggu dahulu:
// - sekejap, sebab berita keretanya meletup boleh tiba selepas berita matinya
// - 2 s untuk pemandu kereta yang laju: kereta itu mungkin sempat berhenti. GTA mengira 2 s itu sendiri, tetapi ped skrip (semua ped
//   kita) dijatuhkannya dari kereta yang masih laju
static bool dies_in_seat(CPed *ped, uint32 waited)
{
    constexpr uint32 NewsMs = 100, FuseMs = 500, SlumpMs = 2000;
    CVehicle *v = ped->m_nPedFlags.bInVehicle ? ped->m_pMyVehicle : NULL;
    if (!v)
        return true;
    if (waited < (v->DelayedExplosion ? FuseMs : NewsMs))
        return false;
    if (v->GetStatus() != STATUS_WRECKED && v->m_nHealth <= 0.0f && !v->DelayedExplosion)
        v->BlowUpCar(v->pLastDamageEntity, false);  // di telefonnya ia sudah meletup, dan itu yang membunuhnya
    const bool burnt = v->GetStatus() == STATUS_WRECKED;
    const bool rolls = !burnt && !v->CanPedStepOutCar(false) && v->pDriver == ped && v->GetVehicleAppearance() == APR_CAR;
    if (rolls && waited < SlumpMs)
        return false;
    fall_dead(ped, burnt || rolls ? WEAPONTYPE_EXPLOSION : WEAPONTYPE_UNARMED);
    return true;
}

static bool ground_below(const CPed *ped, float &height)
{
    const CVector at = ped->GetPosition();
    CColPoint ground;
    CEntity *hit = NULL;
    if (!CWorld::ProcessVerticalLine(at, at.z - 1.0f - HeightSame, ground, hit, true, true, false, true, false, false, NULL))
        return false;
    height = ground.GetPosition().z;
    return true;
}

// Setiap frame selepas dia mati. Yang ditarik keluar dari kerusinya (orang lain mengambil kereta itu) "hidup" semula bagi GTA: dia
// terbaring lagi
static void stays_dead(RemotePed &r, CPed *ped, uint32 now)
{
    constexpr uint32 DyingMs = 500;   // task matinya baru dihantar
    constexpr uint32 GroundMs = 100;  // berapa kerap tanah di bawah mayat diperiksa
    CPedIntelligence *in = ped->GetPedIntelligence();
    if (r.seat_ms)
    {
        if (!dies_in_seat(ped, now - r.seat_ms))
            return;
        r.seat_ms = 0;
    }
    if (ped->m_nPedFlags.bInVehicle)
        return;
    if (!r.lies)  // keluar dari kerusinya: GTA tak mengira tanah untuk ped biasa yang "berdiri" diam, jadi badannya separuh tenggelam
    {
        r.lies = true;
        const CVector at = ped->GetPosition();
        float height;
        if (ground_below(ped, height))
            ped->SetPosition(CVector(at.x, at.y, height + 1.0f));
        else
            ped->SetIsStanding(false);
    }
    else if (ped->GetIsStanding() && now - r.under_ms > GroundMs)  // kereta atau objek di bawah mayatnya sudah pergi: ia tergantung di udara
    {
        float height;
        r.under_ms = now;
        if (!ground_below(ped, height))
            ped->SetIsStanding(false);
    }
    if (r.fall_time > 0.0f)
        if (CAnimBlendAssociation *a = falling(ped))
        {
            a->SetCurrentTime(r.fall_time);
            r.fall_time = 0.0f;
        }
    if (now - r.died_ms < DyingMs || !ped->IsAlive() || in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_DIE) ||
        in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_CAR_SLOW_BE_DRAGGED_OUT_AND_STAND_UP) || in->GetCurrentEvent())
        return;
    in->FlushImmediately(false);
    fall_dead(ped, WEAPONTYPE_UNARMED);
}

void remote_body(uint16_t id, const OnFoot &d)
{
    CPed *ped = remote_ped(id);
    if (ped && Remotes[id].dead && !Remotes[id].thrown && !ped->m_nPedFlags.bInVehicle)
        throw_body(ped, d);
    if (id < Slots)
        Remotes[id].thrown = true;
}

bool remote_die(uint16_t id)
{
    if (id >= Slots)
        return false;
    RemotePed &r = Remotes[id];
    CPed *ped = remote_ped(id);
    if (!ped)
        return false;
    if (r.dead)
        return true;
    if (r.surfing)  // tanpa kolisi mayat dia tergantung di udara bila kenderaan tu pergi
    {
        r.surfing = false;
        ped->SetUsesCollision(true);
    }
    if (CVehicle *v = ped->m_nPedFlags.bInVehicle ? ped->m_pMyVehicle : NULL)
    {
        weapon_lean_in(ped);
        vehicle_remote_cleanup(id);
        if (v->pDriver == ped && v->GetStatus() == STATUS_PLAYER_PLAYBACKFROMBUFFER)
            v->SetStatus(STATUS_ABANDONED);
        r.seat_ms = std::max<uint32>(now_ms(), 1);
        ped->SetPedState(PED_DIE);
    }
    AnimationId falls = ANIM_STD_KO_FRONT;
    if (!r.seat_ms)
    {
        if (CAnimBlendAssociation *a = falling(ped))
            falls = (AnimationId)a->GetAnimId(), r.fall_time = a->GetCurrentTime();
        if (!ped->GetPedIntelligence()->GetTaskSwim())
            ped->GetPedIntelligence()->FlushImmediately(false);
        r.lies = true;
        ped->m_nPhysicalFlags.bDoGravity = true;
        r.thrown = r.has_sync && now_ms() - r.sync_ms < 100;
        if (r.thrown)
            throw_body(ped, r.sync);
    }
    ped->m_nHealth = 0.0f;
    if (!r.seat_ms)
        fall_dead(ped, WEAPONTYPE_UNARMED, falls);
    r.dead = true;
    r.died_ms = now_ms();
    return true;
}

// Lompat yang diganti task lain masa ped mendarat (animasi server, naik kenderaan) tinggalkan bendera mendarat: GTA anggap dia
// belum terkawal (api dan gas tak kena dia), dan crash masa dia mati (CPed::PlayFootSteps baca task mendarat yang tiada)
static void landing_done(CPed *ped)
{
    if (!ped || !ped->m_nPedFlags.bIsLanding)
        return;
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTask *task = in->GetTaskActiveSimplest();
    if (!in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_JUMP) && (!task || task->GetTaskType() != CTaskTypes::TASK_SIMPLE_LAND))
        ped->m_nPedFlags.bIsLanding = false;
}

// Ped yang dilanggar atau melompat keluar tak dilanggar oleh kenderaan tu (m_pNOCollisionVehicle) sampai task bangun GTA
// habis. Task yang diganti di tengah jalan (animasi server, naik kenderaan lain, sync dia sudah berlari) tinggalkannya: ped
// tembus kenderaan tu selama-lamanya. Dia sudah berdiri dan tak menyentuhnya lagi = kolisi biasa semula.
// feet: tempat dia berdiri ikut sync (pemain lain). Dia di atas kenderaan tu (dikeluarkan ke bumbung sebab pintu dihalang, atau terus
// naik ke bumbung selepas turun): tanpa kolisi ped kita tenggelam ke dalamnya dan melantun di situ.
static void touch_vehicles_again(CPed *ped, const CVector *feet = NULL)
{
    CEntity *e = ped ? ped->m_pNOCollisionVehicle : NULL;
    if (!e)
        return;
    const bool vehicle = CPools::GetVehiclePool().IsValidPtr((CVehicle *)e);
    CColPoint top;
    CEntity *under = NULL;
    const bool stands_on_it = feet && !ped->m_nPedFlags.bInVehicle &&
                              CWorld::ProcessVerticalLine(CVector(feet->x, feet->y, feet->z + 1.0f), feet->z - HeightSame, top, under, false, true, false, true, false, false, NULL) &&
                              under == e && std::fabs(top.GetPosition().z - feet->z) < HeightSame;
    if (!stands_on_it && (vehicle || CPools::GetObjectPool().IsValidPtr((CObject *)e)))
    {
        CPedIntelligence *in = ped->GetPedIntelligence();
        if (ped->m_nPedFlags.bInVehicle || !ped->GetIsStanding() || ped->m_nPedFlags.bFallenDown || in->GetTaskClimb() ||
            in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_FALL) || in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_GET_UP) ||
            in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR))
            return;
        // kotak kolisinya + 0.6 m (jejari ped)
        const CVector away = ped->GetPosition() - e->GetPosition();
        const CMatrix &m = e->GetMatrix();
        const CVector local(DotProduct(away, m.GetRight()), DotProduct(away, m.GetForward()), DotProduct(away, m.GetUp()));
        const CVector low = e->GetColModel().GetBoundBoxMin(), high = e->GetColModel().GetBoundBoxMax();
        if (local.x > low.x - 0.6f && local.x < high.x + 0.6f && local.y > low.y - 0.6f && local.y < high.y + 0.6f &&
            local.z > low.z - 1.2f && local.z < high.z + 1.2f)
            return;
    }
    ped->m_pNOCollisionVehicle = NULL;  // tak menyentuh, atau sudah dipadam
}

// Kapal terbang yang meletup sorok orang di dalamnya (CPlane::BlowUpCar). Yang keluar hidup-hidup (god mode, dikeluarkan
// server) nampak semula; kita sendiri pun, dulu halimunan sampai mati
static void seen_on_foot(CPed *ped)
{
    if (ped && !ped->m_nPedFlags.bInVehicle)
        ped->m_nPedFlags.bDontRender = false;
}

void remote_process()
{
    const uint32 now = now_ms();
    mcsamp::SyncOnFoot.off = mcsamp::SyncDriving.off = CTimer::m_UserPause || CTimer::m_CodePause;
    number_guard();
    blip_sizes_after_map();
    head_look_local(now);
    own_door_watch(now);
    body_leftovers(LocalPed, FindPlayerPed(-1));
    if (CPed *me = FindPlayerPed(-1))
        if (me->m_nPedFlags.bInVehicle && me->m_pMyVehicle && me->m_pMyVehicle->pDriver == me && me->GetRwObject())
            steering_arms(me, me->m_pMyVehicle);
    landing_done(FindPlayerPed(-1));
    touch_vehicles_again(FindPlayerPed(-1));
    seen_on_foot(FindPlayerPed(-1));
    Ghosts.clear();
    for (int i = 0; i < Slots; ++i)
    {
        RemotePed &r = Remotes[i];
        if (r.handle < 0)
            continue;
        CPed *ped = remote_ped((uint16_t)i);
        if (!ped)
        {
            mc_samp_log("remote player %d: ped removed by GTA, waiting for next stream in", i);
            r.handle = -1;
            ++HandleChanges;
            continue;
        }
        landing_done(ped);
        const CVector feet(r.sync.x, r.sync.y, r.sync.z - 1.0f);
        touch_vehicles_again(ped, r.has_sync && std::fabs(r.sync.vz) < 0.01f ? &feet : NULL);
        seen_on_foot(ped);
        mcsamp::game::body_leftovers(i, ped);
        if (r.dead)  // S9a: mayat: tiada gerak sampai strim semula (remote_create)
        {
            stays_dead(r, ped, now);
            continue;
        }
        if (rc_driver(ped) != r.rc_hidden)
        {
            r.rc_hidden = !r.rc_hidden;
            ped->m_nFlags.bIsVisible = !r.rc_hidden;
        }
        CPedIntelligence *in = ped->GetPedIntelligence();
        const bool leaving = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR) != NULL;
        if (!leaving)
            r.outside_ms = 0;
        remote_door_watch((uint16_t)i, ped, r.has_sync && !r.seated && now - r.sync_ms < SilentMs ? &r.sync : NULL, now);
        if (leaving && out_already((uint16_t)i, r, ped, now))
            leave_vehicle_now((uint16_t)i, ped, "already outside, exit animation cut");
        // S6b: dalam kenderaan = kenderaan ikut sync 200 (pemandu; pemain yang masuk strim sambil memandu tiada sync
        // 207); animasi masuk / keluar (RPC 26 / 154) dibiar jalan
        else if (ped->m_nPedFlags.bInVehicle)
        {
            r.enter_ms = 0;
            vehicle_remote_apply((uint16_t)i, ped, now);
            weapon_remote_driveby((uint16_t)i, ped, now);         // S8d: drive-by penumpang
            vehicle_weapon_remote_apply((uint16_t)i, ped);       // S9g: senjata kenderaan udara
            turret_remote_apply((uint16_t)i, ped);               // S9h: turret Rhino / bomba / SWAT
            head_look_remote((uint16_t)i, ped, now);
            continue;
        }
        mcsamp::game::remote_style(ped);
        if (!r.has_sync)
            continue;
        const bool entering = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER) ||
                              in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER);
        if (r.sync.special_action != SpecialEnterVehicle)
            r.ghost = r.ghost_sure = false;
        // 207 yang lama (dia memandu selepas itu) masih menyebut aksi 3 dari kali terakhir dia naik: bukan hantu
        if (r.sync.special_action != SpecialEnterVehicle || entering || leaving || r.seated || now - r.sync_ms > SilentMs)
            r.action3_ms = 0;
        else if (!r.action3_ms)
            r.action3_ms = now ? now : 1;
        else if (now - r.action3_ms > EnterStartMs)
            r.ghost = r.ghost_sure = true;
        if (entering && !r.enter_ms && !r.ghost_sure)
            r.ghost = false;
        if (!r.seated && r.sync.special_action == SpecialEnterVehicle)
            Ghosts.push_back({ped, CVector(r.sync.x, r.sync.y, r.sync.z - 1.0f)});
        if (entering)
        {
            if (r.surfing)  // dia naik dari bumbungnya: tanpa kolisi dia berjalan di tempat, di atas kereta
            {
                ped->SetUsesCollision(true);
                r.surfing = false;
            }
            const bool quits = gave_up_entering(r, ped, now), says_entering = r.sync.special_action == SpecialEnterVehicle && !r.ghost;
            const bool walks = in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_GO_TO_POINT) != NULL;
            // Kereta yang cuba dirampasnya terus berjalan: di telefon dia, dia melekat di pintunya, dan di sini juga. Tempat yang dia sebut
            // ialah tempat kereta tu sekejap tadi (lag), jadi bezanya ikut laju. Lebih daripada itu, atau ped kita jatuh = terlepas pintu
            const CTask *sub = in->GetTaskManager()->GetActiveTask() ? in->GetTaskManager()->GetActiveTask()->GetSubTask() : NULL;
            const bool fell = sub && sub->GetTaskType() == CTaskTypes::TASK_COMPLEX_FALL_AND_GET_UP;
            // Ped kita sudah memegang satu pintu, dan dia masih berjalan: dia menuju ke pintu yang lain (GTA di telefonnya kata yang ini terhalang)
            const bool goes_on = says_entering && !walks && mcsamp::game::remote_names_partial((uint16_t)i, mcsamp::game::his_animation(r.sync)) &&
                                 mcsamp::game::remote_doing(r.sync, ped) == mcsamp::game::Doing::Steps;
            const bool lost = fell || (says_entering && !walks && !r.seated && now - r.sync_ms < SilentMs &&
                                       (CVector(r.sync.x, r.sync.y, r.sync.z) - ped->GetPosition()).Magnitude2D() > (goes_on ? OtherDoor : TeleportDistance) + synced_speed(r.sync) * 0.6f);
            if (!quits && !lost)
            {
                mcsamp::game::RemoteSeat s;
                if (says_entering && walks && mcsamp::game::remote_seat((uint16_t)i, s))
                {
                    // dia sudah di pintu, ped kita baru sampai: badannya tak boleh menolak kereta tu (GTA sendiri abaikan
                    // perlanggaran masa membuka pintu)
                    CVehicle *v = mcsamp::game::vehicle_of(s.enter_vehicle);
                    ped->m_pNOCollisionVehicle = v;
                    // GTA memindahkannya ke tepi pelana sebaik sahaja dia sampai (hampir semeter dari tempat dia berhenti berjalan): ditarik
                    // ke situ, ped ni tak pernah sampai ke tempat berhentinya sendiri. Jauh lagi = app kita baru dibuka semula
                    const bool behind = (CVector(r.sync.x, r.sync.y, r.sync.z) - ped->GetPosition()).Magnitude2D() > 2.0f;
                    const bool names = mcsamp::game::remote_names_partial((uint16_t)i, mcsamp::game::his_animation(r.sync));
                    if (!v || behind || !mcsamp::game::remote_at_door(r.sync, v))
                        follow_beside(r, ped, now, names && mcsamp::game::remote_near_door(ped, 1.5f));
                    if (names && now - r.sync_ms < SilentMs)
                        mcsamp::game::remote_waits_at_door(ped, r.sync);
                }
                head_look_remote((uint16_t)i, ped, now);
                continue;
            }
            mcsamp::game::RemoteSeat s;
            if (lost && !fell && mcsamp::game::remote_seat((uint16_t)i, s))
            {
                r.lost_door = s.enter_vehicle;
                r.lost_passenger = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER) != NULL;
                r.lost_ms = now;
            }
            leave_vehicle_now((uint16_t)i, ped, lost ? "lost the door of a moving vehicle, enter animation stopped" : "gave up getting in, enter animation stopped");
        }
        else if (r.lost_door != 0xFFFF)
        {
            // dia sudah sampai ke pintunya di telefonnya sendiri
            CVehicle *v = mcsamp::game::vehicle_of(r.lost_door);
            const uint16_t door = r.lost_door;
            if (!v || r.seated || r.sync.special_action != SpecialEnterVehicle || now - r.lost_ms > ChasesDoor)
                r.lost_door = 0xFFFF;
            else if (mcsamp::game::remote_at_door(r.sync, v) && now - r.sync_ms < SilentMs)
            {
                r.lost_door = 0xFFFF;
                if (mcsamp::game::remote_enter_vehicle((uint16_t)i, door, r.lost_passenger))
                    continue;
            }
        }
        r.enter_ms = 0;
        if (in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR))
        {
            follow_beside(r, ped, now);
            head_look_remote((uint16_t)i, ped, now);
            continue;
        }
        if (r.seated)
        {
            head_look_remote((uint16_t)i, ped, now);
            stop_going(ped);  // baru keluar (atau kenderaan dia tiada di sini): berdiri sampai 207 pertama dia
            continue;
        }
        remote_hit_animation((uint16_t)i, ped, r.sync);
        if (now - r.sync_ms < SilentMs)
            remote_hurt((uint16_t)i, ped, r.sync, now);
        move_remote((uint16_t)i, ped, now);
        weapon_remote_apply((uint16_t)i, ped, now);  // S5c: bidik selepas gerak (arah bidik menang)
        remote_goggles((uint16_t)i, ped, r.sync);
        head_look_remote((uint16_t)i, ped, now);
    }
}

// SA-MP PC mematikan kolisi ped pemain lain bila aksi khas dia "masuk kenderaan" (3), dan TogglePlayerGhostMode open.mp
// menghantar aksi tu untuk setiap pemain hantu. Di sini hanya sentuhan orang / kenderaan dilangkau: tanah, dinding dan peluru
// tetap jumpa dia (PC: badan tanpa kolisi, disokong pembetulan sync).
bool passes_through(const CEntity *a, const CEntity *b)
{
    if (Ghosts.empty() || !(a->GetIsTypePed() || b->GetIsTypePed()))
        return false;
    const Ghost *g = ghost_of(a);
    const CEntity *other = g ? b : a;
    if (!g)
        g = ghost_of(b);
    if (!g)
        return false;
    return other->GetIsTypePed() || (other->GetIsTypeVehicle() && !stands_on(*g, (const CPhysical *)other));
}

bool passes_through(const void *ped)
{
    return !Ghosts.empty() && ghost_of(ped);
}

void remote_surf_after_physics()
{
    for (int i = 0; i < Slots; ++i)
    {
        const RemotePed &r = Remotes[i];
        if (!r.surfing || r.dead || r.seated)
            continue;
        CPed *ped = remote_ped((uint16_t)i);
        CPhysical *v = ped && !ped->m_nPedFlags.bInVehicle ? surf_target(r.sync) : NULL;
        if (v)
            ride_on(ped, v, CVector(r.sync.sx, r.sync.sy, r.sync.sz));
    }
}

const OnFoot *remote_sync(uint16_t id)
{
    return id < Slots && Remotes[id].has_sync ? &Remotes[id].sync : NULL;
}

float remote_sync_speed(uint16_t id)
{
    if (id >= Slots || !Remotes[id].has_sync)
        return 0.0f;
    const OnFoot &d = Remotes[id].sync;
    return std::sqrt(d.vx * d.vx + d.vy * d.vy) * 50.0f;
}

int32_t remote_id_of(const CPed *ped)
{
    if (!ped)
        return -1;
    if (!CPools::GetPedPool().IsValidPtr((CPed *)ped))
        return -1;
    const int32 handle = CPools::GetPedPool().GetIndex((CPed *)ped);
    // Ditanya berpuluh kali setiap frame (pintu GTA untuk setiap ped): jawapan terakhir setiap slot kolam diingat
    struct Answer
    {
        int32 handle = -1;
        int16 id = -1;
        uint32 change = 0;
    };
    static Answer Known[256];
    Answer &a = Known[(handle >> 8) & 255];
    if (a.handle == handle && a.change == HandleChanges)
        return a.id;
    a = {handle, -1, HandleChanges};
    for (int i = 0; i < Slots; ++i)
        if (Remotes[i].handle == handle)
        {
            a.id = (int16)i;
            break;
        }
    return a.id;
}
}  // namespace game
}  // namespace mcsamp

// Pintu audit pusingan kedua (23 Dis 2026): peraturan GTA "pemain sahaja" untuk ped pemain lain (source/doors/mc_doors.h)
extern "C" int mc_samp_remote_ped(const void *ped)
{
    return ped && mc_samp_on() && mcsamp::game::remote_id_of((const CPed *)ped) >= 0 ? 1 : 0;
}

extern "C" int mc_samp_is_player(const void *ped)
{
    return ((const CPed *)ped)->IsPlayer() || mc_samp_remote_ped(ped) ? 1 : 0;
}

// Dilanggar kenderaan. Pemain: laju kenderaan ke arah dia mesti lebih 0.1 (CCollisionEventScanner), atau dia tersepit di
// dinding dan kenderaan bergerak (CPhysical::ProcessCollisionSectorList). Ped biasa jatuh walau disentuh perlahan
extern "C" int mc_samp_run_over_skip(const void *ped, const void *vehicle)
{
    if (!vehicle || !mc_samp_remote_ped(ped))
        return 0;
    CPed *p = (CPed *)ped;
    CVehicle *v = (CVehicle *)vehicle;
    const CVector speed = v->m_vecMoveSpeed;
    if (v->GetVehicleType() == VEHICLE_TYPE_TRAIN || (p->m_nFlags.bHasHitWall && speed.MagnitudeSqr() > 0.05f * 0.05f))
        return 0;
    const CVector low = v->GetColModel().GetBoundBoxMin(), high = v->GetColModel().GetBoundBoxMax();
    const CVector centre = v->GetMatrix() * ((low + high) / 2.0f) - p->GetPosition();
    const float side = CGeneral::LimitRadianAngle(v->GetHeading() - std::atan2(-centre.x, centre.y));
    const float corner = std::atan2(high.x - low.x, high.y - low.y);
    CVector towards = p->GetPosition() - v->GetPosition();
    towards.Normalise();
    if (std::fabs(side) >= corner && std::fabs(side) <= PI - corner)
        towards = side > 0.0f ? -1.0f * v->GetMatrix().GetRight() : v->GetMatrix().GetRight();
    return DotProduct(towards, speed) <= 0.1f ? 1 : 0;
}

// Peluru sahaja (letupan, jatuh dan langgar ada animasi sendiri). Pemain GTA: m_nHitAnimDelayTimer
extern "C" int mc_samp_hit_anim_wait(const void *ped, int weapon)
{
    if (!ped || weapon < WEAPONTYPE_PISTOL || weapon > WEAPONTYPE_MINIGUN || !mc_samp_on())
        return 0;
    const int32_t id = mcsamp::game::remote_id_of((const CPed *)ped);
    if (id < 0)
        return 0;
    const uint32 now = CTimer::GetTimeInMilliseconds();
    uint32 &until = Remotes[id].hit_anim_until;
    if (now <= until)
        return 1;
    until = now + (weapon == WEAPONTYPE_M4 || weapon > WEAPONTYPE_COUNTRYRIFLE ? 2500 : 1500);
    return 0;
}

// Pintu CEventGroup::Add (audit R7). Ped pemain lain cuma ambil event fizikal: rosak (animasi kena, terjatuh; berjalan
// kaki sahaja), udara (jatuh + mendarat), air (berenang), arahan skrip (task kita) dan mati. Yang lain ialah akal GTA
// (elak kereta, lari dari tembakan, padam api, jalan keliling dinding) yang melawan kedudukan sync dia. SA-MP PC: pemain
// lain ialah CPlayerPed, jadi GTA memang tak beri event tu kepada mereka.
// Animasi bernama (ApplyAnimation, tari, payung terjun): di telefonnya sendiri jatuh, air dan pukulan tak memutuskannya
// (CTaskSimpleRunNamedAnim::MakeAbortable), jadi di sini pun begitu.
// Pemain sendiri: ped pemain lain di sini berlari dengan task "pergi ke", dan GTA membuat sesiapa yang dilanggar orang berlari
// terhoyong-hayang; angkat tangan, telefon dan animasi server terputus. SA-MP PC: ped pemain lain tiada task tu, jadi tiada kesan.
extern "C" int mc_samp_block_event(const void *ped, int type, const void *event)
{
    if (!ped || !mc_samp_active())
        return 0;
    if (((const CPed *)ped)->IsPlayer())
        return type == CEventTypes::EVENT_PLAYER_COLLISION_WITH_PED || (type == CEventTypes::EVENT_IN_AIR && mcsamp::game::special_keeps_in_air((const CPed *)ped));
    if (mcsamp::game::remote_id_of((const CPed *)ped) < 0)
        return 0;
    const CTask *does = ((const CPed *)ped)->GetPedIntelligence()->GetTaskManager()->GetTask(CTaskManager::TASK_PRIORITY_PRIMARY);
    const bool busy = does && does->GetTaskType() == CTaskTypes::TASK_SIMPLE_NAMED_ANIM;
    switch (type)
    {
    case CEventTypes::EVENT_SCRIPT_COMMAND:
    case CEventTypes::EVENT_DEATH:
        return 0;
    case CEventTypes::EVENT_IN_AIR:
        return busy || mcsamp::game::special_keeps_in_air((const CPed *)ped);
    case CEventTypes::EVENT_IN_WATER:
        return busy;
    case CEventTypes::EVENT_DAMAGE:
    {
        if (busy)
            return 1;
        const eWeaponType by = ((const CEventDamage *)event)->GetWeaponUsed();
        const bool gas = by == WEAPONTYPE_TEARGAS || by == WEAPONTYPE_SPRAYCAN || by == WEAPONTYPE_EXTINGUISHER;
        return ((const CPed *)ped)->m_nPedFlags.bInVehicle || (gas && mcsamp::game::remote_tells_cough((const CPed *)ped)) ? 1 : 0;
    }
    default:
        return 1;
    }
}
