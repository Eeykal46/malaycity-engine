// C++, source/samp/game_mobile/remote_vehicle_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S6b jambatan pemain lain dalam kenderaan (game.h bahagian S6b): ped pemain lain duduk / keluar, animasi masuk / keluar
// (RPC 26 / 154) dan kenderaan yang dipandu pemain lain ikut sync 200. GTA dipanggil ikut nama macam badan arahan skrip
// GTA (WARP_CHAR_INTO_CAR(_AS_PASSENGER), WARP_CHAR_FROM_CAR_TO_COORD, TASK_ENTER_CAR_AS_DRIVER / _AS_PASSENGER,
// TASK_LEAVE_ANY_CAR). Tiada hook.
//
// Kenderaan pemain lain: client R5 ada CPlayerPed + CPad tiruan untuk pemain lain (kekunci sync = pedal + stereng
// GTA). Di sini pemain lain ialah ped skrip (tiada CPad), jadi kenderaannya diletak status
// STATUS_PLAYER_PLAYBACKFROMBUFFER (status main semula rakaman: CAutomobile::ProcessAI / CBike::ProcessAI tak sentuh
// pedal, tiada AI pandu) dan pedal + stereng ditulis setiap frame dari kekunci sync macam
// CAutomobile::ProcessControlInputs. Pembetulan ikut client R5 CRemotePlayer: bila paket sampai = laju sync + tolakan
// ke kedudukan sync (UpdateInCarMatrixAndSpeed + UpdateInCarTargetPosition, lompat bila jauh), setiap frame = putaran
// dilicinkan ke kuaternion sync (UpdateVehicleRotation). Helikopter / kapal terbang / bot: GTA hanya beri tujahan untuk
// status pemain / AI, jadi laju ditulis setiap frame (laju sync + tolakan ke kedudukan ramalan), kipas heli diputar.
// S8e keretapi: client R5 CRemotePlayer::UpdateTrain (laju landasan dari sync, jauh = letak semula atas landasan).
// S9i: muncung Hydra pemain lain (R5 SetHydraThrusters: u32 medan lean = m_nSuspensionHydraulics +
// m_nOldSuspensionHydraulics, CPlane::PreRender pusing muncung dari nilai ni; GTA ubah nilai untuk pemain sendiri
// sahaja), nitro pemain lain (macam cabang STATUS_PHYSICS CAutomobile::NitrousControl: suhu tayar negatif = nitro mula,
// kesan + masa ikut NitrousControl dalam ProcessControl).
#include "../core/game.h"
#include "../core/network.h"
#include "../core/rotation.h"
#include "../core/sync_report.h"
#include "../core/weapons.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Core/ModelIds.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/VehicleModelInfo.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PedType.h"
#include "Code/Task/TaskCar.h"
#include "Code/Task/TaskCarAccessories.h"
#include "Code/Task/TaskCarUtils.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Bike.h"
#include "Code/Vehicles/Boat.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Vehicles/train.h"

#include <chrono>
#include <cmath>
#include <cstring>

using mcsamp::game::engine_off;
using mcsamp::game::InCar;
using mcsamp::game::Passenger;
using mcsamp::game::RemoteSeat;
using mcsamp::game::steer_limit;

namespace
{
constexpr int Slots = 1004;  // MAX_PLAYERS 0.3.7
constexpr uint16_t NoVehicle = 0xFFFF;
// kekunci SA-MP dalam kenderaan (a_samp): KEY_CROUCH hon, KEY_SPRINT pecut, KEY_JUMP brek / undur, KEY_HANDBRAKE
constexpr uint16_t KeyHorn = 2, KeyAccelerate = 8, KeyBrake = 32, KeyHandbrake = 128;
constexpr uint32 StaleMs = 1000;  // tiada sync selama ni = pemain tu AFK / lambat: pedal dilepas
constexpr uint32 PullMs = 100;    // laju tambahan pembetulan tamat kalau paket seterusnya tak sampai dalam masa ni
constexpr uint32 GroundCheckMs = 200;
constexpr float DoorNear = 1.5f;  // m dari badan kenderaan
constexpr float FarOff = 30.0f;  // m: kenderaan yang dipegang setiap frame (udara, air, kawasan belum dimuat)
constexpr float RotorFlies = 0.15f, RotorFull = 0.22f;  // CHeli::ProcessFlyingCarStuff

// Pedal separuh (gamepad): kekunci SA-MP hanya "ditekan". Dalam mana pedalnya dikira dari laju dia: laju yang dia dapat dan yang kereta
// kita dapat di sini antara dua paket, berbanding tenaga penuh enjin / brek. Skrin sentuh dan papan kekunci = penuh. Tanpa ni kereta
// yang dipandu perlahan nampak (dan berbunyi) macam tayarnya berpusing di tempat
constexpr float PedalWindow = 12.5f;  // frame 50 fps (0.25 s)
struct PedalDepth
{
    float depth = 1.0f, guess = 1.0f, before = 1.0f;
    float his = 0.0f, ours = 0.0f, full = 0.0f, frames = 0.0f;  // jumlah dalam tetingkap: laju yang didapat, tenaga penuh, masa
    bool spins = false;                                       // tayar kereta di sini hilang cengkaman: lajunya bukan ukuran pedal lagi
    CVector set = CVector(0.0f, 0.0f, 0.0f);                  // laju yang kita beri pada paket terakhir
    void window()
    {
        his = ours = full = frames = 0.0f;
        spins = false;
    }
};

struct RemoteDrive
{
    bool active = false;  // sync 200 sudah sampai, pemain ni pemandu
    uint16_t vehicle = NoVehicle;
    InCar d, last;  // paket terakhir dan yang sebelumnya
    PedalDepth pedal;
    mcsamp::game::BikeSprint bike;
    uint32 sync_ms = 0;
    uint32 gap_ms = 0;            // antara dua paket terakhir
    uint32 seq = 0, applied = 0;  // paket ke berapa / paket terakhir yang pembetulannya sudah dibuat
    float steer = 0.0f;           // stereng licin (CAutomobile::ProcessControlInputs fSteer)
    unsigned snaps = 0;
    CVector pull = CVector(0.0f, 0.0f, 0.0f);  // laju tambahan pembetulan paket terakhir (correct_position), ditarik balik lepas PullMs
    float fan = 0.0f;    // kelajuan kipas kapal terbang / enjin bot (engine_gta.cpp)
    bool ground = true;  // tanah di bawah kenderaan sudah dimuat (disemak setiap GroundCheckMs)
    uint32 ground_ms = 0;
    mcsamp::SpinFollow spin;  // pesawat, heli, bot: pusingan antara paket
    uint32 horn_ms = 0;  // butang hon ditekan, 0 = tidak

    // tempat dia sekarang: paket terakhir + lajunya (unit setiap 20 ms) sejak itu
    CVector expected(uint32 now, bool stale) const
    {
        const float frames = stale ? 0.0f : (float)(now - sync_ms) / 20.0f;
        return CVector(d.x + d.vx * frames, d.y + d.vy * frames, d.z + d.vz * frames);
    }
};
RemoteDrive Drives[Slots];

uint32 now_ms()
{
    return (uint32)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

// client lama CQuaternion::Slerp (t 0 = a, 1 = b)
void slerp(const float a[4], const float b_in[4], float t, float out[4])
{
    float b[4] = {b_in[0], b_in[1], b_in[2], b_in[3]};
    double cosom = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    if (cosom < 0.0)
    {
        cosom = -cosom;
        for (float &v : b)
            v = -v;
    }
    double s0 = 1.0 - t, s1 = t;
    if (1.0 - cosom > 0.1)
    {
        const double omega = std::acos(cosom), sinom = std::sin(omega);
        s0 = std::sin((1.0 - t) * omega) / sinom;
        s1 = std::sin(t * omega) / sinom;
    }
    double n = 0.0;
    for (int i = 0; i < 4; ++i)
    {
        out[i] = (float)(s0 * a[i] + s1 * b[i]);
        n += (double)out[i] * out[i];
    }
    n = std::sqrt(n);
    if (n > 0.0001)
        for (int i = 0; i < 4; ++i)
            out[i] = (float)(out[i] / n);
}

float clamp_abs(float v, float limit)
{
    return v > limit ? limit : v < -limit ? -limit : v;
}

// kenderaan tanpa kerusi pemandu (treler, gerabak keretapi; macam put_in_vehicle S6a)
bool no_driver_seat(int32 model)
{
    switch (model)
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
        return true;
    default:
        return false;
    }
}

bool flies_or_floats(CVehicle *v)
{
    const int32 t = v->GetVehicleType();
    return t == VEHICLE_TYPE_HELI || t == VEHICLE_TYPE_PLANE || t == VEHICLE_TYPE_BOAT;
}

float forward_speed(const CVehicle *v)
{
    return DotProduct(v->m_vecMoveSpeed, v->GetMatrix().GetForward());
}

// Laju yang pedal penuh beri setiap 20 ms (CAutomobile / CBike::ProcessControl): enjin pada setiap roda pemacu, brek pada setiap roda
float full_pedal(CVehicle *v, uint16_t pedal, float speed)
{
    const bool bike = v->GetBaseVehicleType() == VEHICLE_TYPE_BIKE;
    tHandlingData *h = v->pHandling;
    if (speed > 0.0f ? pedal == KeyBrake : pedal == KeyAccelerate)
        return (pedal == KeyBrake ? -1.0f : 1.0f) * h->fBrakeDeceleration * (bike ? 2.0f : 4.0f);
    const float throttle = pedal == KeyAccelerate ? 1.0f : -1.0f;
    uint8 gear = v->m_nCurrentGear;
    float change = v->m_fGearChangeCount;
    const float wheels = bike ? 1.0f : h->Transmission.m_nDriveType == '4' ? 4.0f : 2.0f;
    return h->Transmission.CalculateDriveAcceleration(throttle, gear, change, speed, NULL, NULL, 0, 0) * wheels /
           (v->m_fMassMultiplier * CTimer::GetTimeStep());
}

bool wheels_slip(const CVehicle *v)
{
    const int32 t = v->GetBaseVehicleType();
    const tWheelState *state = t == VEHICLE_TYPE_CAR ? ((const CAutomobile *)v)->m_aWheelState : t == VEHICLE_TYPE_BIKE ? ((const CBike *)v)->m_aWheelState : NULL;
    for (int i = 0; state && i < (t == VEHICLE_TYPE_CAR ? 4 : 2); ++i)
        if (state[i] != WS_ROLLING)
            return true;
    return false;
}

// bila paket baru sampai, sebelum laju dia dipakai
void measure_pedal(CVehicle *v, RemoteDrive &r)
{
    PedalDepth &p = r.pedal;
    const uint16_t held = KeyAccelerate | KeyBrake | KeyHandbrake, pedal = r.d.keys & held;
    if (!r.gap_ms || r.gap_ms > StaleMs || pedal != (r.last.keys & held))
    {
        p = PedalDepth();
        return;
    }
    const float speed = forward_speed(v), frames = (float)r.gap_ms / 20.0f;
    if ((pedal != KeyAccelerate && pedal != KeyBrake) || std::fabs(speed) < 0.02f || !v->m_nVehicleFlags.bEngineOn || CTimer::GetTimeStep() <= 0.0f)
        return;
    const CVector &way = v->GetMatrix().GetForward();
    const float his = DotProduct(CVector(r.d.vx - r.last.vx, r.d.vy - r.last.vy, r.d.vz - r.last.vz), way);
    const float ours = DotProduct(v->m_vecMoveSpeed - p.set, way);
    if (v->GetVehicleType() == VEHICLE_TYPE_BMX)
    {
        mcsamp::game::bmx_remote_measure(v, r.bike, his, ours, frames);
        return;
    }
    p.his += his;
    p.ours += ours;
    p.full += full_pedal(v, pedal, speed) * frames;
    p.spins = p.spins || wheels_slip(v);
    p.frames += frames;
    if (p.frames < PedalWindow)
        return;
    if (std::fabs(p.full) > 0.01f)
    {
        // Tayar di sini berpusing atau terkunci: laju yang sama = tayar dia pun begitu (penuh); lain = tayarnya bergolek, dan pecutannya
        // terus dari pedal. Satu tetingkap yang pelik (langgar sesuatu, paket berkumpul) tak dikira
        const float off = (p.ours - p.his) / p.full;
        const float now = std::fmin(std::fmax(!p.spins ? p.depth - off : std::fabs(off) < 0.05f ? 1.0f : p.his / p.full, 0.0f), 1.0f);
        p.guess += (std::fmax(now, p.before) - p.guess) * 0.5f;
        p.before = now;
        p.depth = p.guess > 0.8f ? 1.0f : std::fmax(p.guess, 0.15f);
    }
    p.window();
}

// CAutomobile::ProcessControlInputs dengan kekunci sync sebagai pad (client R5: CPad tiruan pemain lain)
void apply_inputs(CVehicle *v, RemoteDrive &r, bool stale)
{
    const InCar &d = r.d;
    uint16_t keys = stale ? 0 : d.keys;
    if (engine_off(r.vehicle))
        keys &= (uint16_t)~(KeyAccelerate | KeyBrake);  // SA-MP PC: enjin mati = pecut + brek dikosongkan
    const float steer_target = stale ? 0.0f : -(float)(int16_t)d.lr / 128.0f;
    r.steer += (steer_target - r.steer) * 0.2f * CTimer::GetTimeStep();  // CAR_STEER_SMOOTH_RATE
    r.steer = clamp_abs(r.steer, 1.0f);
    const float accelerate = (keys & KeyAccelerate) ? 1.0f : 0.0f;
    const float brake = (keys & KeyBrake) ? 1.0f : 0.0f;
    const float forwardness = (accelerate - brake) * r.pedal.depth;
    const float speed = forward_speed(v);
    // Tayar berpusing di tempat: brek tangan mengunci roda belakang, dan client telefon kita menghantarnya sekali dengan kedua-dua pedal
    const bool burnout = !stale && mcsamp::game::remote_burnout(v, keys);
    v->SetIsHandbrakeOn((keys & KeyHandbrake) != 0 && !burnout);
    if (burnout)
    {
        v->SetGasPedal(1.0f);
        v->SetBrakePedal(1.0f);
    }
    else if (std::fabs(speed) < 0.01f)
    {
        v->SetGasPedal(forwardness);
        v->SetBrakePedal(0.0f);
    }
    else if (speed >= 0.0f)
    {
        v->SetGasPedal(forwardness >= 0.0f ? forwardness : 0.0f);
        v->SetBrakePedal(forwardness >= 0.0f ? 0.0f : -forwardness);
    }
    else if (forwardness >= 0.0f)
    {
        // undur lalu tekan pecut: brek dulu (kecuali baru mula undur perlahan)
        if (v->GetGasPedal() > 0.5f && speed > -0.15f)
        {
            v->SetGasPedal(forwardness);
            v->SetBrakePedal(0.0f);
        }
        else
        {
            v->SetGasPedal(0.0f);
            v->SetBrakePedal(forwardness);
        }
    }
    else
    {
        v->SetGasPedal(forwardness);
        v->SetBrakePedal(0.0f);
    }
    if (stale)
    {
        // Dia senyap (app ditinggalkan, talian putus): kereta di telefon dia pun berhenti. Tanpa brek ia meluncur puluhan meter di
        // sini, kemudian melompat balik bila dia kembali
        v->SetGasPedal(0.0f);
        v->SetBrakePedal(1.0f);
        v->SetIsHandbrakeOn(std::fabs(speed) < 0.05f);
    }
    if (CRideAnimData *ride = v->GetRideAnimData())
    {
        // motosikal, basikal, quad: badan penunggang ke depan / belakang (CBike::ProcessControlInputs)
        const float lean = stale ? 0.0f : -(float)(int16_t)d.ud / 128.0f;
        ride->m_fLeanFwd = clamp_abs(ride->m_fLeanFwd + (lean - ride->m_fLeanFwd) * 0.2f * CTimer::GetTimeStep(), 1.0f);
    }
    const float angle = r.steer * (v->pHandling->fSteeringLock * 3.14159265f / 180.0f);
    v->SetSteerAngle(angle * steer_limit(v, angle));  // GTA: status pemain sahaja
}

// terus ke tempat dia (putaran dibetulkan setiap frame)
void put_there(uint16_t id, CVehicle *v, RemoteDrive &r, const CVector &target)
{
    const CVector gap = target - v->GetPosition();
    v->Teleport(target, false);
    v->SetMoveSpeed(r.d.vx, r.d.vy, r.d.vz);
    mcsamp::SyncDriving.jump();
    if (++r.snaps <= 3 || r.snaps % 50 == 0)
        mc_samp_log("remote vehicle %u of player %u: moved to the sync position (%.1f m away, %.1f m up, %u ms between his "
                    "packets%s)",
                    (unsigned)r.vehicle, (unsigned)id, gap.Magnitude(), gap.z, (unsigned)r.gap_ms,
                    mcsamp::SyncDriving.off ? ", game paused" : "");
}

// client R5 UpdateInCarMatrixAndSpeed + UpdateInCarTargetPosition: bila paket baru sampai
void correct_position(uint16_t id, CVehicle *v, RemoteDrive &r)
{
    const InCar &d = r.d;
    const CVector target(d.x, d.y, d.z), speed(d.vx, d.vy, d.vz);
    measure_pedal(v, r);
    v->SetIsStatic(false);
    v->SetMoveSpeed(speed);
    r.pedal.set = speed;
    r.pull = CVector(0.0f, 0.0f, 0.0f);
    const CVector &pos = v->GetPosition();
    const float ex = std::fabs(target.x - pos.x), ey = std::fabs(target.y - pos.y), ez = std::fabs(target.z - pos.z);
    if (ex <= 0.05f && ey <= 0.05f && ez <= 0.05f)
        return;
    const float z_limit = flies_or_floats(v) ? 2.0f : 0.5f;
    if (ex > 8.0f || ey > 8.0f || ez > z_limit)
    {
        put_there(id, v, r, target);
        return;
    }
    r.pull = CVector(ex > 0.05f ? (target.x - pos.x) * 0.06f : 0.0f, ey > 0.05f ? (target.y - pos.y) * 0.06f : 0.0f,
                     ez > 0.05f ? (target.z - pos.z) * 0.06f : 0.0f);
    const CVector s = speed + r.pull;
    if (std::fabs(s.x) > 0.01f || std::fabs(s.y) > 0.01f || std::fabs(s.z) > 0.01f)
        v->SetMoveSpeed(s), r.pedal.set = s;
    else
        r.pull = CVector(0.0f, 0.0f, 0.0f);
}

// Pembetulan tu hanya untuk masa antara dua paket. Paket yang lewat menarik kereta ke belakang; kalau talian terus tersekat, ia tak
// boleh kekal 10 m/s lebih perlahan dari pemandu sebenar (diukur: 8 m ketinggalan selepas 0.9 s tanpa paket). Hanya bahagian yang
// masih ada dibuang: kereta yang ditolak ke dinding sudah hilang laju tu, dia tak boleh melantun
void end_pull(CVehicle *v, RemoteDrive &r, uint32 now)
{
    const float size = r.pull.Magnitude();
    if (now - r.sync_ms <= PullMs || size < 0.0001f)
        return;
    const CVector way = r.pull * (1.0f / size);
    const float left = std::fmin(DotProduct(v->m_vecMoveSpeed - CVector(r.d.vx, r.d.vy, r.d.vz), way), size);
    if (left > 0.0f)
    {
        v->SetMoveSpeed(v->m_vecMoveSpeed - way * left);
        r.pedal.set -= way * left;
    }
    r.pull = CVector(0.0f, 0.0f, 0.0f);
}

// client R5 UpdateVehicleRotation: laju pusing dihad 0.02, putaran 25% ke kuaternion sync setiap frame
void correct_rotation(CVehicle *v, const InCar &d)
{
    const CVector &turn = v->m_vecTurnSpeed;
    v->SetTurnSpeed(clamp_abs(turn.x, 0.02f), clamp_abs(turn.y, 0.02f), clamp_abs(turn.z, 0.02f));
    float cur[4];
    mcsamp::game::quat_from_matrix(v->GetMatrix(), cur[0], cur[1], cur[2], cur[3]);
    float target[4] = {d.qw, d.qx, d.qy, d.qz};
    const float n = std::sqrt(target[0] * target[0] + target[1] * target[1] + target[2] * target[2] +
                              target[3] * target[3]);
    if (n < 0.0001f)
        return;
    for (float &c : target)
        c /= n;
    float q[4];
    slerp(target, cur, 0.75f, q);
    CMatrix &m = v->GetMatrix();
    mcsamp::game::matrix_from_quat(q[0], q[1], q[2], q[3], m.GetRight(), m.GetForward(), m.GetUp());
    v->UpdateRwMatrix();
}

mcsamp::Vec vec_of(const CVector &v)
{
    return {v.x, v.y, v.z};
}

mcsamp::Axes axes_of(const CMatrix &m)
{
    mcsamp::Axes a;
    a.right = vec_of(m.GetRight());
    a.forward = vec_of(m.GetForward());
    a.up = vec_of(m.GetUp());
    return a;
}

void follow_from(RemoteDrive &r, const CMatrix &m)  // pusingan sebelum ni dilupakan
{
    r.spin.reset();
    r.spin.packet(axes_of(m), r.sync_ms);
}

// Pesawat, heli, bot, dan kenderaan darat di kawasan yang petanya belum dimuat (tiada tayar atas tanah yang memusingnya):
// laju pusingan dia diberi kepada fizik GTA (CPhysical::ApplyTurnSpeed), sisa beza 25% setiap frame 50 fps macam PC.
// Penumpang atas geladak pun ikut pusing sebab laju pusingan tu sebenar.
void follow_spin(CVehicle *v, const RemoteDrive &r, uint32 now, bool stale)
{
    const mcsamp::Vec rate = stale ? mcsamp::Vec() : r.spin.rate(now);
    v->SetTurnSpeed(rate.x * 20.0f, rate.y * 20.0f, rate.z * 20.0f);  // radian setiap 20 ms
    CMatrix &m = v->GetMatrix();
    const mcsamp::Axes at = axes_of(m), want = r.spin.target(now);
    mcsamp::Vec turn;
    const mcsamp::Axes next = mcsamp::turn_between(at, want, turn)
                                  ? mcsamp::turned(at, turn * (1.0f - std::pow(0.75f, CTimer::GetTimeStep())))
                                  : want;
    m.GetRight() = CVector(next.right.x, next.right.y, next.right.z);
    m.GetForward() = CVector(next.forward.x, next.forward.y, next.forward.z);
    m.GetUp() = CVector(next.up.x, next.up.y, next.up.z);
    v->UpdateRwMatrix();
}

// helikopter / kapal terbang / bot: laju sync + tolakan ke kedudukan ramalan setiap frame, tarikan graviti satu frame dibalas
// (GTA tiada tujahan untuk status main semula; heli yang kipasnya laju ada daya angkat sendiri lewat MC_STATUS_ROTOR)
void hold_course(uint16_t id, CVehicle *v, RemoteDrive &r, uint32 now, bool stale)
{
    // Paket yang tersekat (rangkaian telefon: 0.2 - 0.5 s, kemudian semuanya serentak): dia terus dengan laju terakhir macam
    // kenderaan atas tanah. Dulu berhenti lepas 0.2 s = tersentak 10 m setiap kali. Senyap lebih 1 s: kembali perlahan ke
    // tempat paket terakhirnya (dia jeda di situ)
    const CVector target = r.expected(now, stale);
    if (!stale && (target - v->GetPosition()).Magnitude() > FarOff)
        put_there(id, v, r, target);  // dipindah server / masuk semula: bukan terbang ke situ menembusi semua benda
    CVector s = (target - v->GetPosition()) * 0.1f;
    if (!stale)
        s += CVector(r.d.vx, r.d.vy, r.d.vz);
    else if (s.Magnitude() > 0.5f)
        s *= 0.5f / s.Magnitude();
    bool lifted = v->GetVehicleType() == VEHICLE_TYPE_BOAT;
    if (lifted)
        ((CBoat *)v)->m_nBoatFlags.bLockedToXY = false;  // bot baru berlabuh; GTA lepaskan untuk pemain / AI sahaja
    if (v->GetVehicleType() == VEHICLE_TYPE_HELI && !engine_off(r.vehicle))
    {
        // kipas (m_aWheelAngularVelocity[1]) dilajukan oleh CHeli::ProcessFlyingCarStuff sendiri: 0 -> 0.22, terbang > 0.15.
        // Masuk strim masa sudah di udara: kipas terus laju
        CAutomobile *h = (CAutomobile *)v;
        if (h->m_aWheelAngularVelocity[1] < RotorFlies && h->nNoOfContactWheels == 0)
            h->m_aWheelAngularVelocity[1] = RotorFull;
        lifted = h->m_aWheelAngularVelocity[1] > RotorFlies;
        v->m_nVehicleFlags.bEngineOn = true;
    }
    if (!lifted)
        s.z += mc_door_gravity * CTimer::GetTimeStep();  // SetGravity server: kenderaan udara tak jatuh antara paket
    v->SetIsStatic(false);
    v->SetMoveSpeed(s);
}

// S8e keretapi pemain lain (client R5 CRemotePlayer::UpdateTrain, client lama UpdateTrainDriverMatrixAndSpeed). Bila
// paket baru sampai: x atau y jauh > 10 m = letak semula atas landasan (R5 CEntity::Teleport keretapi = arahan
// SET_MISSION_TRAIN_COORDINATES = CTrain::SetNewTrainPosition), laju gerak = sync, laju landasan = medan "train speed"
// (had +-100 macam R5 SetTrainSpeed). Kedudukan + putaran dikira GTA dari jarak landasan setiap frame, jadi tiada
// pembetulan matriks / pedal. Ped pemain lain bukan CPlayerPed (status STATUS_PLAYER = keretapi baca pad KITA), jadi
// keretapi kekal status AI GTA (STATUS_TRAIN_NOT_MOVING) yang brek ke kelajuan jelajah 0: laju landasan sync ditulis
// semula setiap frame sampai pemain tu senyap (R5: pad tiruan pemain lain pandu keretapi antara paket).
void train_follow(uint16_t id, CTrain *t, RemoteDrive &r, uint32 now, bool fresh, bool stale)
{
    const InCar &d = r.d;
    if (fresh)
    {
        const CVector &pos = t->GetPosition();
        const float ex = std::fabs(d.x - pos.x), ey = std::fabs(d.y - pos.y);
        if (ex > 10.0f || ey > 10.0f)
        {
            CTrain::SetNewTrainPosition(t, CVector(d.x, d.y, d.z));
            if (++r.snaps <= 3 || r.snaps % 50 == 0)
                mc_samp_log("remote train %u of player %u: put back on the track at the sync position (%.1f m away)",
                            (unsigned)r.vehicle, (unsigned)id, std::sqrt(ex * ex + ey * ey));
        }
        t->SetMoveSpeed(d.vx, d.vy, d.vz);
    }
    if (!stale && d.lean >= -100.0f && d.lean <= 100.0f)
    {
        t->LinearSpeed = clamp_abs(d.lean, 1.0f);  // had sama dengan pintu mc_samp_train_speed (PC: status pemain)
        // Laju sahaja tak cukup: beza kecil setiap paket terkumpul sampai 10 m sebelum ia diletak semula, jadi keretapi berhenti di
        // tempat lain dalam stesen. Beza sepanjang landasan ditarik 10% setiap frame 50 fps, macam kereta
        const float frames = std::fmin((float)(now - r.sync_ms) / 20.0f, 25.0f);
        const CVector ahead = t->GetMatrix().GetForward() * (t->m_nTrainFlags.bDirection ? 1.0f : -1.0f);
        const float off = DotProduct(CVector(d.x, d.y, d.z) - t->GetPosition(), ahead) + t->LinearSpeed * frames;
        if (std::fabs(off) < 15.0f)
            t->PositionOnTrack += off * (1.0f - std::pow(0.9f, CTimer::GetTimeStep()));
    }
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool remote_seat(uint16_t id, RemoteSeat &s)
{
    CPed *ped = remote_ped_of(id);
    if (!ped)
        return false;
    s = RemoteSeat();
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTask *enter = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
    if (!enter)
        enter = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER);
    if (enter)
    {
        CVehicle *target = ((CTaskComplexEnterCar *)enter)->GetTargetVehicle();
        s.entering = true;
        s.enter_vehicle = vehicle_id_of(target);
        s.far_away = target && in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_GO_TO_POINT) &&
                     (target->GetPosition() - ped->GetPosition()).Magnitude2D() > target->GetColModel().GetBoundRadius() + DoorNear;
    }
    s.exiting = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR) != NULL;
    CVehicle *v = ped->m_nPedFlags.bInVehicle ? ped->m_pMyVehicle : NULL;
    if (v)
    {
        s.in_vehicle = true;
        s.vehicle = vehicle_id_of(v);
        if (v->pDriver != ped)
            for (int i = 0; i < 8; ++i)
                if (v->pPassengers[i] == ped)
                    s.seat = (uint8_t)(i + 1);
    }
    return true;
}

bool remote_put_in_vehicle(uint16_t id, uint16_t vehicle, uint8_t seat)
{
    CPed *ped = remote_ped_of(id);
    CVehicle *v = vehicle_of(vehicle);
    if (!ped || !v || seat > 7)
        return false;
    if (seat == 0)
    {
        if (no_driver_seat(v->GetModelIndex()))
            return false;
        // pemandu lain dikeluarkan GTA (CTaskSimpleCarSetPedInAsDriver), pemain sendiri juga: R5 "Car Jacked"
    }
    else if (seat - 1 >= v->m_nMaxPassengers || (v->pPassengers[seat - 1] && v->pPassengers[seat - 1] != ped))
        return false;  // kerusi tiada (fixes.inc FIX_OnPlayerEnterVehicle) atau diduduki orang lain
    if (ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle == v &&
        (seat == 0 ? v->pDriver == ped : v->pPassengers[seat - 1] == ped))
        return true;  // sudah di situ
    special_remote_cleanup(id, ped);  // S5b: objek di tangan, jetpack, kencing
    weapon_remote_cleanup(id, ped);   // S5c: task bidik
    Drives[id] = RemoteDrive();
    // WARP_CHAR_INTO_CAR / WARP_CHAR_INTO_CAR_AS_PASSENGER: task lama dibatal dulu (dalam kenderaan lain = keluar)
    remote_cut_vehicle_task(id, ped, false, NULL);
    if (seat == 0)
    {
        CTaskSimpleCarSetPedInAsDriver task(v, NULL);
        task.SetIsWarpingPedIntoCar();
        task.ProcessPed(ped);
    }
    else
    {
        const int door = CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(*v, seat - 1);
        CTaskSimpleCarSetPedInAsPassenger task(v, door, NULL);
        task.SetIsWarpingPedIntoCar();
        task.ProcessPed(ped);
    }
    return ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle == v;
}

void remote_remove_from_vehicle(uint16_t id, const OnFoot *at)
{
    CPed *ped = remote_ped_of(id);
    if (!ped || !ped->m_nPedFlags.bInVehicle || !ped->m_pMyVehicle)
        return;
    // WARP_CHAR_FROM_CAR_TO_COORD: task dalam kereta dibatal = ped keluar (pemandu: kenderaan jadi STATUS_ABANDONED,
    // pedal dilepas GTA), kemudian diletak di sebelah kiri kenderaan
    CVehicle *v = ped->m_pMyVehicle;
    const CVector pos = v->GetPosition();
    const CVector right = v->GetMatrix().GetRight();
    CVector out(pos.x - right.x * 2.0f, pos.y - right.y * 2.0f, pos.z + 0.5f);
    // Dia keluar di pintunya sendiri. Diletak di sebelah kiri dahulu = ped dia ditarik menembusi kenderaan tu dan menolaknya 2 m
    if (at && (CVector(at->x, at->y, at->z) - pos).MagnitudeSqr() < 15.0f * 15.0f)
        out = CVector(at->x, at->y, at->z);
    remote_cut_vehicle_task(id, ped, true, at);
    ped->Teleport(out, false);
    Drives[id] = RemoteDrive();
}

bool remote_enter_vehicle(uint16_t id, uint16_t vehicle, bool passenger)
{
    CPed *ped = remote_ped_of(id);
    CVehicle *v = vehicle_of(vehicle);
    if (!ped || !v || ped->m_nPedFlags.bInVehicle || remote_has_died(id))
        return false;
    if (!passenger && no_driver_seat(v->GetModelIndex()))
        return false;
    special_remote_cleanup(id, ped);
    weapon_remote_cleanup(id, ped);
    remote_weapon_reset(id);  // teras memberinya semula; jambatan sendiri pun menyambung naik yang terputus (pintu lain, kereta yang bergerak)
    Drives[id] = RemoteDrive();  // paket 200 kali terakhir dia memandu (arah kenderaan masa tu) tak dipakai lagi
    remote_enters(id);
    // TASK_ENTER_CAR_AS_DRIVER / TASK_ENTER_CAR_AS_PASSENGER (kerusi -1 = pintu terdekat): lari ke pintu, buka, duduk
    CTaskComplexEnterCar *task =
        passenger ? (CTaskComplexEnterCar *)new CTaskComplexEnterCarAsPassenger(v, 0, false)
                  : (CTaskComplexEnterCar *)new CTaskComplexEnterCarAsDriver(v);
    task->SetMoveState(PEDMOVE_RUN);
    ped->GetPedIntelligence()->GetTaskManager()->SetTask(task, CTaskManager::TASK_PRIORITY_PRIMARY, false);
    return true;
}

void remote_exit_vehicle(uint16_t id)
{
    CPed *ped = remote_ped_of(id);
    if (!ped || !ped->m_nPedFlags.bInVehicle || remote_has_died(id))
        return;
    // TASK_LEAVE_ANY_CAR (client lama ExitCurrentVehicle): buka pintu, keluar, tutup
    weapon_lean_in(ped);
    ped->GetPedIntelligence()->GetTaskManager()->SetTask(new CTaskComplexLeaveAnyCar(0, true, false),
                                                         CTaskManager::TASK_PRIORITY_PRIMARY, false);
}

// Laju kereta ni di telefon pemandunya, kuasa dua; -1 = tak diketahui. Kereta di sini mungkin masih mengejar tempatnya (talian tersekat, app
// ditinggalkan), sedangkan di sana ia sudah berhenti dan dia turun macam biasa
static float told_speed_sqr(const CVehicle *v)
{
    const int32_t driver = v->pDriver ? remote_id_of(v->pDriver) : -1;
    if (driver < 0 || driver >= Slots || !Drives[driver].active || Drives[driver].vehicle != vehicle_id_of(v))
        return -1.0f;
    const InCar &d = Drives[driver].d;
    return d.vx * d.vx + d.vy * d.vy;
}

bool remote_jump_out(uint16_t id, bool fast)
{
    constexpr float Jumps = 0.05f;  // CVehicle::CanPedJumpOutCar: 0.07 motosikal, 0.1 kereta; kenderaan di sini sedikit berbeza lajunya
    CPed *ped = remote_ped_of(id);
    CVehicle *v = ped && ped->m_nPedFlags.bInVehicle ? ped->m_pMyVehicle : NULL;
    if (!v || remote_has_died(id) || v->CanPedStepOutCar(false) || v->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN || (fast && v->m_vecMoveSpeed.MagnitudeSqr() < Jumps))
        return false;
    const float told = told_speed_sqr(v);
    CPedIntelligence *in = ped->GetPedIntelligence();
    if (in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_CAR_JUMP_OUT) || (fast && told >= 0.0f && told < Jumps))
        return false;
    // bSensibleLeaveCar false = tak tunggu kenderaan perlahan: CTaskComplexLeaveCar pilih TASK_SIMPLE_CAR_JUMP_OUT (berguling)
    weapon_lean_in(ped);
    in->GetTaskManager()->SetTask(new CTaskComplexLeaveAnyCar(0, false, false), CTaskManager::TASK_PRIORITY_PRIMARY, false);
    return true;
}

void remote_incar(uint16_t id, uint16_t vehicle, const InCar &d)
{
    if (id >= Slots)
        return;
    remote_seated(id);
    RemoteDrive &r = Drives[id];
    if (!r.active || r.vehicle != vehicle)
    {
        r = RemoteDrive();
        r.active = true;
        r.vehicle = vehicle;
    }
    if (r.seq && vehicle_of(vehicle))
        engine_remote_keys(vehicle_of(vehicle), r.d.keys, d.keys);
    r.last = r.d;
    r.d = d;
    r.gap_ms = r.seq ? now_ms() - r.sync_ms : 0;
    r.sync_ms = now_ms();
    ++r.seq;
    turret_told(id, d.lean);
    vehicle_state_told(id, vehicle_of(vehicle), d.lean);
    const float n = std::sqrt(d.qw * d.qw + d.qx * d.qx + d.qy * d.qy + d.qz * d.qz);
    if (n > 0.0001f)
    {
        CVector right, forward, up;
        matrix_from_quat(d.qw / n, d.qx / n, d.qy / n, d.qz / n, right, forward, up);
        mcsamp::Axes at;
        at.right = vec_of(right);
        at.forward = vec_of(forward);
        at.up = vec_of(up);
        r.spin.packet(at, r.sync_ms);
    }
    if (CPed *ped = remote_ped_of(id))
    {
        // nyawa tak pernah 0 di sini: mati pemain lain ikut server (S9)
        ped->m_nHealth = d.health > 0 ? (float)d.health : 1.0f;
        ped->m_nArmour = (float)d.armour;
        // client R5 StoreInCarFullSyncData: nyawa kenderaan terus dari sync
        if (ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle && ped->m_pMyVehicle->pDriver == ped &&
            vehicle_of(vehicle) == ped->m_pMyVehicle)
            vehicle_told_by_driver(vehicle, ped->m_pMyVehicle, d.car_health);
    }
}

void remote_passenger(uint16_t id, const Passenger &d)
{
    if (id >= Slots)
        return;
    remote_seated(id);
    Drives[id].active = false;
    if (CPed *ped = remote_ped_of(id))
    {
        ped->m_nHealth = d.health > 0 ? (float)d.health : 1.0f;
        ped->m_nArmour = (float)d.armour;
    }
}

uint16_t remote_drive_keys(uint16_t id)
{
    return id < Slots && Drives[id].active && now_ms() - Drives[id].sync_ms <= StaleMs ? Drives[id].d.keys : 0;
}

// remote_gta.cpp remote_process: setiap frame untuk ped pemain lain yang duduk dalam kenderaan
void vehicle_remote_apply(uint16_t id, CPed *ped, uint32_t now)
{
    if (id >= Slots)
        return;
    RemoteDrive &r = Drives[id];
    if (!r.active)
        return;
    CVehicle *v = vehicle_of(r.vehicle);
    if (!v || !ped->m_nPedFlags.bInVehicle || ped->m_pMyVehicle != v || v->pDriver != ped)
        return;  // pemandu sahaja yang gerakkan kenderaan
    if (v->GetStatus() == STATUS_WRECKED)
        return;
    if (v->m_nFlags.bIsStaticWaitingForCollision)
        vehicle_ground(r.vehicle);  // dibekukan masa kosong di kawasan belum dimuat; semakan berkala teras lewat 0.25 s
    const bool stale = now - r.sync_ms > StaleMs;
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN)
    {
        // S8e: lokomotif / trem sahaja (R5: 538 / 537 / 449); gerabak ikut lokomotif di landasan
        const int32 m = v->GetModelIndex();
        const bool fresh = r.applied != r.seq;
        r.applied = r.seq;
        if (m == 537 || m == 538 || m == 449)
            train_follow(id, (CTrain *)v, r, now, fresh, stale);
        v->m_cHorn = (!stale && (r.d.keys & KeyHorn)) ? 1 : 0;  // hon keretapi (KEY_CROUCH)
        return;
    }
    const int32 mission = v->AutoPilot.Mission;
    if (mission == CAutoPilot::MISSION_PLANE_CRASH_AND_BURN || mission == CAutoPilot::MISSION_HELI_CRASH_AND_BURN)
    {
        // roket habiskan nyawa heli / kapal terbang: GTA suruh pemandu AI jatuh terbakar dulu dan letupkan masa terhempas;
        // sync dia pulihkan nyawa, jadi dia hanya meletup masa mendarat nanti. Status pemain (PC) = meletup terus
        v->AutoPilot.Mission = CAutoPilot::MISSION_NONE;
        v->SetStatus(STATUS_PLAYER);
        v->BlowUpCar(v->pLastDamageEntity, false);
        if (v->GetStatus() == STATUS_WRECKED)
            return;
    }
    if (v->GetStatus() != STATUS_PLAYER_PLAYBACKFROMBUFFER)
        v->SetStatus(STATUS_PLAYER_PLAYBACKFROMBUFFER);  // tiada AI pandu / pedal ikut kita
    if (!stale)
        remote_drives_off(id, v, r.d.keys, r.d.lr);
    steering_arms(ped, v);
    if (!stale)
        mcsamp::SyncDriving.add(id, (r.expected(now, false) - v->GetPosition()).Magnitude());
    if (r.applied != r.seq)
    {
        r.applied = r.seq;
        if (!flies_or_floats(v))
            correct_position(id, v, r);
    }
    end_pull(v, r, now);
    if (now - r.ground_ms > GroundCheckMs)
    {
        r.ground_ms = now;
        r.ground = ground_ready(v);
    }
    // kereta di kawasan yang belum dimuat (jauh): ikut sync sahaja macam kenderaan udara, kalau tidak jatuh tembus peta
    if (flies_or_floats(v) || !r.ground)
    {
        hold_course(id, v, r, now, stale);
        engine_remote(r.vehicle, v, r.d, r.fan, stale);
    }
    else
    {
        apply_inputs(v, r, stale);
        if (r.d.vx == 0.0f && r.d.vy == 0.0f && r.d.vz == 0.0f && mcsamp::player(id).npc)
            v->SetMoveSpeed(0.0f, 0.0f, 0.0f);  // SA-MP PC: NPC yang berhenti tak tergelincir di cerun
        hydraulics_remote_frame(id, v, r.vehicle, stale);  // S9j: kereta berhidraulik (HydraulicControl GTA)
    }
    if (flies_or_floats(v) || !r.ground)
        follow_spin(v, r, now, stale);
    else
        correct_rotation(v, r.d);
    // siren (bait sync), hon (KEY_CROUCH dalam kenderaan) macam CVehicle::ProcessSirenAndHorn pemain sendiri: kereta
    // berhidraulik tiada hon (GTA ProcessSirenAndHorn(!HF_HYDRAULICS_INSTALLED ...): hon = hidraulik naik / turun)
    v->m_nVehicleFlags.bSirenOrAlarm = r.d.siren != 0 && !stale;
    // Kereta bersiren: ketukan menukar sirennya tanpa hon; hon bila butang ditahan 0.2 s dan siren mati
    const bool honks = !stale && (r.d.keys & KeyHorn);
    r.horn_ms = !honks ? 0 : r.horn_ms ? r.horn_ms : std::max<uint32>(now, 1);
    const bool held = now - r.horn_ms > 200 && !r.d.siren;
    v->m_cHorn = honks && (held || !v->UsesSiren()) && !(v->hFlagsLocal & HF_HYDRAULICS_INSTALLED) ? 1 : 0;
    // condong motosikal / basikal ikut sync (SA-MP PC: separuh beza setiap frame, bukan kiraan fizik kita). GTA salin
    // DesiredLeanAngle -> LeanAngle dalam CBike::ProcessControl; badan penunggang ikut sendiri. 0 = client telefon lama
    // yang tak hantar condong: biar GTA kira.
    if (v->GetVehicleType() == VEHICLE_TYPE_BMX)
        bmx_remote_frame(v, ped, stale ? 0 : r.d.keys, r.bike);
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_BIKE && std::fabs(r.d.lean) > 0.0001f && !stale)
    {
        CRideAnimData *ride = v->GetRideAnimData();
        ride->m_fLeanAngle += (clamp_abs(r.d.lean, 1.0f) - ride->m_fLeanAngle) * 0.5f;
        ride->m_fDesiredLeanAngle = ride->m_fLeanAngle;
    }
    // S9i: muncung Hydra (bit medan lean, bukan nombor: memcpy)
    if (v->GetModelIndex() == MODEL_HYDRA && !stale)
    {
        uint32 raw = 0;
        memcpy(&raw, &r.d.lean, sizeof(raw));
        CAutomobile *a = (CAutomobile *)v;
        a->m_nSuspensionHydraulics = (UInt16)(raw & 0xFFFF);
        a->m_nOldSuspensionHydraulics = (UInt16)(raw >> 16);
    }
}

void remote_nitro(uint16_t id, uint16_t vehicle, bool pressed)
{
    CVehicle *v = vehicle_of(vehicle);
    if (!v || v->GetBaseVehicleType() != VEHICLE_TYPE_CAR)
        return;  // CAutomobile sahaja (motosikal / bot / keretapi tiada nitro)
    CAutomobile *a = (CAutomobile *)v;
    const char *result = "no nitro component on this car";
    bool fired = false;
    if (a->hFlagsLocal & HF_NOS_INSTALLED)
    {
        if (a->m_fTyreTemp == 1.0f && a->m_nNitroBoosts > 0)
        {
            // CAutomobile::NitrousControl bila nitro ditekan: suhu negatif = nitro jalan (kesan ekzos + bunyi, GTA
            // kendali dalam ProcessControl), satu tabung dikurangkan (lebih 100 = tanpa had, macam GTA)
            a->m_fTyreTemp = -0.000001f;
            if (a->m_nNitroBoosts <= 100)
                a->m_nNitroBoosts--;
            result = "nitro on (GTA nitro effect)";
            fired = true;
        }
        else
            result = a->m_fTyreTemp < 0.0f ? "nitro already running" : "nitro recharging or empty";
    }
    static unsigned logs = 0;
    if ((fired || pressed) && (++logs <= 40 || logs % 100 == 0))
        mc_samp_log("remote player %u: vehicle %u %s", (unsigned)id, (unsigned)vehicle, result);
}

// SetVehiclePos (159) pada kenderaan yang pemain lain pandu: keadaan sync dia dipindah sekali, kalau tidak kenderaan yang
// ikut paket terakhir setiap frame (pesawat, bot, kawasan belum dimuat) ditarik balik ke tempat lama
void vehicle_remote_moved(uint16_t vehicle, const CVector &to)
{
    for (RemoteDrive &r : Drives)
        if (r.active && r.vehicle == vehicle)
        {
            r.d.x = to.x;
            r.d.y = to.y;
            r.d.z = to.z;
            r.d.vx = r.d.vy = r.d.vz = 0.0f;
            r.sync_ms = now_ms();
            r.applied = r.seq;
        }
}

void vehicle_remote_turned(uint16_t vehicle, const CMatrix &m)  // SetVehicleZAngle (160), sama
{
    for (RemoteDrive &r : Drives)
        if (r.active && r.vehicle == vehicle)
        {
            quat_from_matrix(m, r.d.qw, r.d.qx, r.d.qy, r.d.qz);
            follow_from(r, m);
        }
}

void vehicle_remote_cleanup(uint16_t id)
{
    if (id < Slots)
        Drives[id] = RemoteDrive();
    hydraulics_remote_cleanup(id);  // S9j
}
}  // namespace game
}  // namespace mcsamp
