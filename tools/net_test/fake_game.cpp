// C++17, tools/net_test/fake_game.cpp, Linux (CI / mesin pembangun).
// Game palsu untuk ujian CI tanpa GTA: tulis source/samp/core/game.h dengan ped olok-olok. Setiap arahan dilog
// "PALSU ..." supaya samp_test boleh semak RPC server sampai ke "game". Aliran mati GTA ditiru: bunuh() -> 3 s
// "animasi mati / wasted" -> hidup semula dengan health 100 (macam CGameLogic RestorePlayerStuffDuringResurrection).
#include "mc_samp.h"

#include "../../source/samp/core/camera_target.h"
#include "../../source/samp/core/combat.h"
#include "../../source/samp/core/game.h"
#include "../../source/samp/core/network.h"
#include "../../source/samp/core/objects.h"
#include "../../source/samp/core/pickups.h"
#include "../../source/samp/core/textdraws.h"
#include "../../source/samp/core/player_objects.h"
#include "../../source/samp/core/vehicle_mods.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <strings.h>
#include <string>
#include <vector>

bool fake_actor_at(uint16_t id, float pos[3]);  // fake_actor.cpp (S18a)

namespace
{
struct FakePed
{
    float x = 0.0f, y = 0.0f, z = 0.0f, angle = 0.0f, health = 100.0f, armour = 0.0f;
    int skin = 0, pending_skin = -1;
    uint8_t interior = 0;
    bool set_controllable = true, dead = false;
    double death_time = 0.0;
};
FakePed P;
bool Walk;  // S3: bot berjalan dalam bulatan (arg "walk")
int32_t Money = 500;  // S3 semak "money 500"; S5 GivePlayerMoney / ResetPlayerMoney ubah
int32_t DrunkVisual = -1;

// S5: pustaka animasi palsu. "PED" sentiasa ada; pustaka lain "dimuat" 0.3 s selepas diminta (uji laluan menunggu
// pustaka); pustaka bermula "NOSUCH" tiada.
struct FakeLib
{
    std::string name;
    double requested;
};
std::vector<FakeLib> Libs;

struct FakeRemote
{
    bool present = false;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    unsigned moves = 0;
    // S6b: kenderaan pemain lain (0xFFFF = atas kaki), task masuk palsu 1.5 s, task keluar palsu 1 s
    uint16_t vehicle = 0xFFFF;
    uint8_t seat = 0;
    uint16_t enter_vehicle = 0xFFFF;
    bool enter_passenger = false;
    double enter_done = 0.0, exit_done = 0.0;
    unsigned incar_logs = 0, passenger_logs = 0;
    float car_health = -1.0f;
    int incar_keys = -1;  // kekunci sync 200 terakhir (log bila berubah: mula / henti pandu)
    // S8c: kenderaan yang pemain ni tumpang (sync 207) + kedudukan papar terakhir yang dilog
    uint16_t surf = 0;
    float surf_x = 0.0f, surf_y = 0.0f;
    unsigned surf_logs = 0;
};
FakeRemote Remotes[1004];

// S5b: animasi bernama terakhir setiap ped (pemain sendiri = slot 1004) + special action palsu
struct FakeAnim
{
    bool active = false;
    char lib[16] = {}, name[24] = {};
    float delta = 4.0f;
    bool loop = false, lock_x = false, lock_y = false, freeze = false;
    int time = 0;
    double start = 0.0;
};
std::map<int32_t, FakeAnim> Anims;  // ikut who (game.h): pemain sendiri, pemain lain, aktor S18a
struct FakeSpecial
{
    bool jetpack = false, hands_up = false, phone = false, piss = false, cuffed = false, carry = false, duck = false;
    uint8_t stuff = 0;
};
FakeSpecial Specials[1005];
double StickUntil;   // samp_test "on:...=stick": kayu bedik ke depan (gerak tari)
bool AttackPress;    // samp_test "on:...=attack": butang tumbuk sekali (minum)
mcsamp::game::MenuKeys MenuPress;  // samp_test "press:<u|d|p|x>": atas, bawah, pilih, keluar menu server
mcsamp::game::KeyEdges PadPress;  // samp_test "press:<f|g|h>": kekunci papan kekunci PC / gamepad yang baru ditekan
double SwingUntil;   // S9d: samp_test "swing": KEY_FIRE 0.4 s dengan senjata jarak dekat di tangan
double HoldUntil;    // S9f: samp_test "hold:<s>": KEY_FIRE ditahan tanpa bidik (baling, detonator, sembur)
uint16_t FootKeys;   // samp_test "footkeys:<kekunci>:<saat>": kekunci tambahan dalam sync 207 sendiri (144 = bidik + gaya
double FootKeysUntil;  // khas tumbukan, 160 = bidik + lompat: tangkis)
// S9g: samp_test "carkeys:<kekunci>:<saat>": kekunci tambahan dalam sync 200 sendiri (senjata kenderaan udara: 1 =
// KEY_ACTION senapang / peluru berpandu Hydra, 4 = KEY_FIRE roket Hunter / flare Hydra, 128 = KEY_HANDBRAKE kunci Hydra)
struct CarKeys
{
    uint16_t keys;
    double until;
};
std::vector<CarKeys> CarKeyList;
// S9h: kamera palsu pemandu kenderaan turret (mod 18 MODE_CAM_ON_A_STRING, depan = sudut ni, konvensyen heading SA-MP;
// mula = arah kenderaan; pencetus samp_test "turret:<darjah>:<saat>" pusing kamera perlahan-lahan)
uint16_t TurretCamVehicle = 0xFFFF;
double TurretYawFrom = 0.0, TurretYawDelta = 0.0, TurretSweepStart = 0.0, TurretSweepTime = 0.0;
double DriveByUntil; // S9d: samp_test "driveby:left" / "driveby:right": drive-by pemandu 2 s (LOOK + FIRE)
bool DriveByLeft;

// Teras tak boleh beri nombor rosak dari server kepada GTA: NaN / infiniti merebak ke fizik, kedudukan sangat jauh
// buat gelung sektor dunia GTA tak tamat. Ujian fuzz (tools/fuzz_check) tukar fake_bad_number: gagal terus.
}  // namespace
extern "C" __attribute__((weak)) void fake_bad_number(const char *function, float value)
{
    mc_samp_log("FAKE BAD NUMBER %g given to the game (%s)", value, function);
}
namespace
{
void fake_numbers(const char *function, std::initializer_list<float> position, std::initializer_list<float> other)
{
    for (float v : position)
        if (!std::isfinite(v) || std::fabs(v) > 1.0e6f)
            fake_bad_number(function, v);
    for (float v : other)
        if (!std::isfinite(v))
            fake_bad_number(function, v);
}

double seconds()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// S5c: senjata palsu (13 slot SA-MP) + bidik / tembak dari pencetus samp_test "aim" / "fire"
struct FakeSlot
{
    uint8_t type = 0;
    uint32_t ammo = 0;
};
FakeSlot Slots[13];
uint8_t Armed;          // senjata di tangan (0 tangan kosong)
double AimUntil;        // bidik sampai masa ni
bool FireToo;           // tembak sekali (KEY_FIRE + peluru turun)
double NextShot;        // tembakan palsu seterusnya: peluru -1 setiap 0.25 s
double ReloadFrom;      // semasa menembak: keadaan senjata "isi semula" 1.0 .. 1.6 s selepas mula (aim 203)
struct FakeRemoteGun
{
    int weapon = -1;
    bool aiming = false, firing = false, has_point = false;
};
FakeRemoteGun RemoteGuns[1004];

// jadual slot senjata SA-MP / GTA (0 tangan, 1 jarak dekat, 2 pistol, 3 shotgun, 4 SMG, 5 senapang serang, 6 senapang
// tepat, 7 berat, 8 baling, 9 alat, 10 hadiah, 11 gogal + payung terjun, 12 peledak)
int slot_of(int type)
{
    static const int slots[47] = {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 10, 10, 10, 10, 10, 10, 8, 8, 8, -1, -1, -1, 2, 2,
                                  2, 3, 3, 3, 4, 4, 5, 5, 4, 6, 6, 7, 7, 7, 7, 8, 12, 9, 9, 9, 11, 11, 11};
    return type >= 0 && type <= 46 ? slots[type] : -1;
}

bool aiming_now()
{
    return Armed >= 22 && Armed <= 38 && seconds() < AimUntil;
}

// S6a: kenderaan palsu (StreamIn server) + pemain sendiri dalam kenderaan. Pencetus samp_test: "enter" (naik kenderaan
// terdekat sebagai pemandu: task masuk 1.5 s), "exit" (keluar 1 s), "drive" (pandu ke hadapan 5 m/s selama 3 s),
// "crash" (S7a: kenderaan yang dipandu rosak, macam langgar dinding), "push" (S7b: kenderaan kosong ditolak 2 s).
struct FakeVehicle
{
    bool exists = false;
    int32_t model = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f, angle = 0.0f, health = 1000.0f;
    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    // S7a: kerosakan + keadaan yang terakhir dilog (log bila berubah sahaja)
    mcsamp::game::VehicleDamage damage;
    int engine_on = -1, lights_mode = -2;  // lampu: -1 ikut GTA, 0 padam, 1 nyala
    int proofs = -1;
    // S7b: treler (pautan dua hala macam m_pVehicleBeingTowed / m_pTowingVehicle GTA) + log sync 209 / 210 diterima
    uint16_t trailer = 0xFFFF, towed_by = 0xFFFF;
    unsigned unoccupied_logs = 0, trailer_logs = 0;
    double coast_until = 0.0;  // geseran palsu: laju dari sync dikekal sampai masa ni (vehicle_tick)
    // S8a: mod (komponen, paintjob, warna, siren)
    std::vector<uint16_t> components;
    int paintjob = -1;
    int c1 = -1, c2 = -1;
    bool siren = false;
    // S8e keretapi palsu: lokomotif / trem (engine), gerabak ke-n di belakang lokomotif (train_engine + train_index),
    // bilangan gerabak yang lokomotif boleh beri (GTA jenis 5 / 3 = 3, trem 0)
    bool train = false, engine = false;
    uint16_t train_engine = 0xFFFF;
    uint8_t train_index = 0, carriages = 0;
};
FakeVehicle Vehicles[2000];
uint16_t InVehicle = 0xFFFF;  // kenderaan yang pemain duduk (0xFFFF = berjalan kaki)
uint8_t Seat;
uint16_t EnterTarget = 0xFFFF;
bool EnterPassenger;  // S6c: task naik sebagai penumpang
double EnterAt, ExitAt, DriveUntil, LastDriveTime;
// S7b pencetus "push": kenderaan kosong ditolak (macam dilanggar / ditolak ped) 2 m/s selama 2 s
uint16_t PushId = 0xFFFF;
double PushUntil;
float PushVx, PushVy;
bool PushWalk;  // ped kita jalan ikut kenderaan yang ditolak (macam rempuh motosikal sambil berjalan)
// S8a pencetus "modshop": event skrip carmod1 (09C6) palsu untuk kenderaan yang kita pandu, satu setiap 0.6 s
int ModshopStep = -1;
double ModshopAt;
uint16_t ModshopCar = 0xFFFF;

// S8a: kereta biasa (CAutomobile) sahaja boleh dipasang komponen / paintjob (jambatan GTA: VEHICLE_TYPE_CAR)
bool fake_car_model(int32_t m)
{
    static const int32_t not_cars[] = {
        448, 461, 462, 463, 468, 471, 481, 509, 510, 521, 522, 523, 581, 586,                 // motosikal, basikal, quad
        430, 446, 452, 453, 454, 472, 473, 484, 493, 595,                                      // bot
        417, 425, 447, 465, 469, 487, 488, 497, 501, 548, 563,                                 // heli
        460, 464, 476, 511, 512, 513, 519, 520, 553, 577, 592, 593,                            // kapal terbang
        435, 450, 584, 591, 606, 607, 608, 610, 611, 449, 537, 538, 569, 570, 590, 444, 556, 557};  // treler, keretapi, trak raksasa
    for (int32_t n : not_cars)
        if (n == m)
            return false;
    return m >= 400 && m <= 611;
}

uint8_t max_passengers(int32_t model)
{
    return model == 522 || model == 462 || model == 468 || model == 581 ? 1 : 3;  // motosikal: seorang di belakang
}

void leave_vehicle()
{
    if (InVehicle == 0xFFFF)
        return;
    FakeVehicle &v = Vehicles[InVehicle];
    v.vx = v.vy = v.vz = 0.0f;  // kenderaan palsu berhenti bila ditinggal (tiada sync 209 palsu lepas keluar)
    P.x = v.x + 2.0f;
    P.y = v.y;
    P.z = v.z;
    mc_samp_log("FAKE on foot beside vehicle %u", (unsigned)InVehicle);
    InVehicle = 0xFFFF;
    Seat = 0;
    ExitAt = 0.0;
}

// SA-MP: SetPlayerPos / SetPlayerPosFindZ dalam kenderaan = keluar serta-merta (tiada RPC 154)
void warp_out_for_position()
{
    if (InVehicle == 0xFFFF)
        return;
    mc_samp_log("FAKE set position while in vehicle %u: out of the vehicle", (unsigned)InVehicle);
    leave_vehicle();
}

// S6c: kerusi penumpang pertama yang tiada pemain lain (0 = penuh)
uint8_t free_passenger_seat(uint16_t vehicle)
{
    for (uint8_t seat = 1; seat <= max_passengers(Vehicles[vehicle].model); ++seat)
    {
        bool taken = false;
        for (const FakeRemote &r : Remotes)
            if (r.present && r.vehicle == vehicle && r.seat == seat)
                taken = true;
        if (!taken)
            return seat;
    }
    return 0;
}

// S7b: kenderaan ni ada pemandu (pemain sendiri atau pemain lain)
bool fake_has_driver(uint16_t id)
{
    if (InVehicle == id && Seat == 0)
        return true;
    for (const FakeRemote &r : Remotes)
        if (r.present && r.vehicle == id && r.seat == 0)
            return true;
    return false;
}

// S8c surfing palsu: kenderaan "di bawah" ped = dalam 1.6 m mendatar dan 0.8 - 2.6 m di bawah tengah ped (macam garis
// turun jambatan GTA). Paksi kenderaan palsu: sudut z sahaja (hadapan GTA = (-sin h, cos h), kanan = (cos h, sin h)).
int surf_vehicle_under()
{
    for (int i = 1; i < 2000; ++i)
    {
        const FakeVehicle &v = Vehicles[i];
        if (!v.exists)
            continue;
        const float dx = P.x - v.x, dy = P.y - v.y, dz = P.z - v.z;
        if (dx * dx + dy * dy < 1.6f * 1.6f && dz > 0.8f && dz < 2.6f)
            return i;
    }
    return 0;
}

void surf_world(const FakeVehicle &v, float x, float y, float z, float &wx, float &wy, float &wz)
{
    const float h = v.angle * 3.14159265f / 180.0f;
    wx = v.x + std::cos(h) * x - std::sin(h) * y;
    wy = v.y + std::sin(h) * x + std::cos(h) * y;
    wz = v.z + z;
}

// keadaan task masuk / keluar palsu mengikut masa
void vehicle_tick()
{
    const double now = seconds();
    if (EnterTarget != 0xFFFF && now >= EnterAt)
    {
        const uint8_t seat = EnterPassenger ? free_passenger_seat(EnterTarget) : 0;
        if (Vehicles[EnterTarget].exists && (!EnterPassenger || seat))
        {
            InVehicle = EnterTarget;
            Seat = seat;
            if (EnterPassenger)
                mc_samp_log("FAKE seated in vehicle %u as passenger, seat %u", (unsigned)InVehicle, (unsigned)Seat);
            else
                mc_samp_log("FAKE seated in vehicle %u as driver", (unsigned)InVehicle);
        }
        EnterTarget = 0xFFFF;
        EnterPassenger = false;
    }
    if (InVehicle != 0xFFFF && ExitAt > 0.0 && now >= ExitAt)
        leave_vehicle();
    if (InVehicle != 0xFFFF)
    {
        FakeVehicle &v = Vehicles[InVehicle];
        const double dt = LastDriveTime > 0.0 ? now - LastDriveTime : 0.0;
        if (Seat == 0 && now < DriveUntil && dt > 0.0 && dt < 0.5)
        {
            const float h = v.angle * 3.14159265f / 180.0f;
            v.x += -std::sin(h) * 5.0f * (float)dt;  // hadapan GTA = (-sin h, cos h)
            v.y += std::cos(h) * 5.0f * (float)dt;
            v.vx = -std::sin(h) * 5.0f / 50.0f;
            v.vy = std::cos(h) * 5.0f / 50.0f;
        }
        else if (Seat == 0 && now >= DriveUntil)
            v.vx = v.vy = 0.0f;
        P.x = v.x;
        P.y = v.y;
        P.z = v.z;
        // S8e: gerabak ikut lokomotif yang kita pandu (15 m setiap gerabak di belakang, macam OffsetFromLeader GTA)
        if (Seat == 0 && v.engine)
            for (int i = 1; i < 2000; ++i)
            {
                FakeVehicle &c = Vehicles[i];
                if (!c.exists || c.train_engine != InVehicle)
                    continue;
                const float h = v.angle * 3.14159265f / 180.0f;
                c.x = v.x + std::sin(h) * 15.0f * c.train_index;
                c.y = v.y - std::cos(h) * 15.0f * c.train_index;
                c.z = v.z;
                c.vx = v.vx;
                c.vy = v.vy;
            }
        // S7b: treler ikut di belakang kenderaan yang kita pandu (10 m, sudut sama), macam pautan tunda GTA
        if (Seat == 0 && v.trailer != 0xFFFF && Vehicles[v.trailer].exists && Vehicles[v.trailer].towed_by == InVehicle)
        {
            FakeVehicle &t = Vehicles[v.trailer];
            const float h = v.angle * 3.14159265f / 180.0f;
            t.x = v.x + std::sin(h) * 10.0f;
            t.y = v.y - std::cos(h) * 10.0f;
            t.z = v.z;
            t.angle = v.angle;
            t.vx = v.vx;
            t.vy = v.vy;
            t.vz = v.vz;
        }
    }
    // S7b: kenderaan yang ditolak bergerak sendiri (fizik palsu)
    if (PushId != 0xFFFF)
    {
        FakeVehicle &v = Vehicles[PushId];
        const double dt = LastDriveTime > 0.0 ? now - LastDriveTime : 0.0;
        if (!v.exists || now >= PushUntil)
        {
            v.vx = v.vy = 0.0f;
            mc_samp_log("FAKE push of vehicle %u ended", (unsigned)PushId);
            PushId = 0xFFFF;
        }
        else if (dt > 0.0 && dt < 0.5)
        {
            v.x += PushVx * 50.0f * (float)dt;
            v.y += PushVy * 50.0f * (float)dt;
            v.vx = PushVx;
            v.vy = PushVy;
            if (InVehicle == PushId)
            {
                P.x = v.x;
                P.y = v.y;
            }
            else if (PushWalk)
            {
                P.x += PushVx * 50.0f * (float)dt;
                P.y += PushVy * 50.0f * (float)dt;
            }
        }
    }
    // S8a: bengkel mod palsu (skrip carmod1 SA-MP: 09C6 masuk Loco Low Co, komponen, paintjob, warna, keluar).
    // Komponen / paintjob / warna dipasang dulu pada kereta sendiri, macam skrip GTA sebelum 09C6.
    if (ModshopStep >= 0 && now >= ModshopAt)
    {
        FakeVehicle &v = Vehicles[ModshopCar];
        const uint16_t id = ModshopCar;
        switch (ModshopStep)
        {
        case 0:
            mcsamp::vehicle_mods_script_event(4, id, 1, 2);
            break;
        case 1:
        case 2:
        {
            const uint16_t c = ModshopStep == 1 ? 1010 : 1009;
            if (std::find(v.components.begin(), v.components.end(), c) == v.components.end())
                v.components.push_back(c);
            mcsamp::vehicle_mods_script_event(2, id, c, 0);
            break;
        }
        case 3:
            v.paintjob = 2;
            mcsamp::vehicle_mods_script_event(1, id, 2, 0);
            break;
        case 4:
            v.c1 = 3;
            v.c2 = 1;
            mcsamp::vehicle_mods_script_event(3, id, 3, 1);
            break;
        default:
            mcsamp::vehicle_mods_script_event(4, id, 0, 0);
            break;
        }
        ModshopStep = ModshopStep >= 5 ? -1 : ModshopStep + 1;
        ModshopAt = now + 0.6;
    }
    // S7b: geseran palsu. Kenderaan tanpa pemandu yang tak ditolak / ditarik berhenti 0.3 s lepas laju terakhir dari
    // sync (GTA: kenderaan kosong perlahan lalu pegun, laju jadi sifar), supaya CI tiada sync 209 berbalas tanpa henti.
    for (int i = 1; i < 2000; ++i)
    {
        FakeVehicle &v = Vehicles[i];
        if (!v.exists || (v.vx == 0.0f && v.vy == 0.0f && v.vz == 0.0f) || i == PushId || v.towed_by != 0xFFFF ||
            now < v.coast_until || fake_has_driver((uint16_t)i))
            continue;
        v.vx = v.vy = v.vz = 0.0f;
    }
    LastDriveTime = now;
}

}  // namespace

namespace mcsamp
{
namespace game
{
bool ped_exists()
{
    return true;
}

bool ped_dead()
{
    return P.health <= 0.0f || P.dead;
}

bool ped_dying()
{
    return P.dead;
}

float ped_health()
{
    return P.health;
}

uint8_t interior()
{
    return P.interior;
}

// S9a: pembunuh palsu dari pencetus "shotby" (pemain lain pertama dalam strim, Desert Eagle 24), sekali pakai
static uint16_t FakeKiller = 0xFFFF;

uint8_t death_cause(uint16_t &killer)
{
    killer = FakeKiller;
    FakeKiller = 0xFFFF;
    return killer != 0xFFFF ? 24 : 255;
}

bool remote_die(uint16_t id)
{
    const bool present = id < 1004 && Remotes[id].present;
    mc_samp_log("FAKE remote_die id %u%s", (unsigned)id, present ? "" : " (not streamed)");
    return present;
}

void remote_body(uint16_t, const OnFoot &)
{
}

void explosion(float x, float y, float z, uint32_t type, float camera_shake)
{
    fake_numbers("explosion", {x, y, z}, {camera_shake});
    mc_samp_log("FAKE explosion type %u at (%.2f, %.2f, %.2f), shake %.3f", (unsigned)type, x, y, z, camera_shake);
}

// S9b: pintu #38 palsu (GTA kira rosak, teras hantar RPC 115 atau sekat pasukan sama): rosak mentah x 0.33, nyawa kita
// turun bila tak disekat. Senjata 24 Desert Eagle mentah 140 (46.2 SA-MP), tumbukan mentah 10 (3.3), lain 30.
void fake_damage(bool taking, uint16_t other, uint32_t weapon)
{
    const float raw = weapon == 24 ? 140.0f : weapon == 0 ? 10.0f : 30.0f;
    const float amount = raw * 0.33f;
    const bool blocked = mcsamp::combat_local_damage(taking, other, amount, weapon, 3);
    if (taking && !blocked && !P.dead)
        P.health = std::max(0.0f, P.health - amount);
    mc_samp_log("FAKE damage %s id %u: %.2f (weapon %u)%s, my health %.1f", taking ? "from" : "to", (unsigned)other,
                amount, (unsigned)weapon, blocked ? " blocked by the team check" : "", P.health);
}

// S9b / S9e: peluru pemain lain. Jambatan sebenar: ped penembak tembak semula peluru GTA (pintu #40 paksa garis lalu
// titik kena), rosak kita lewat pintu #38 (pasukan sama disekat di situ). Palsu: kena kita = fake_damage (pintu #38),
// kena kenderaan kita = log sahaja.
bool remote_bullet(uint16_t shooter, const Bullet &b, bool allow_me, bool allow_vehicle)
{
    fake_numbers("remote_bullet", {b.origin[0], b.origin[1], b.origin[2], b.hit[0], b.hit[1], b.hit[2]},
                 {b.offset[0], b.offset[1], b.offset[2]});
    const bool present = shooter < 1004 && Remotes[shooter].present;
    const bool on_me = b.type == 1 && b.id == mcsamp::settings().my_id;
    const bool my_car = b.type == 2 && InVehicle != 0xFFFF && b.id == InVehicle;
    mc_samp_log("FAKE remote_bullet from id %u: type %u id %u weapon %u%s%s%s", (unsigned)shooter, (unsigned)b.type,
                (unsigned)b.id, (unsigned)b.weapon,
                on_me ? (allow_me ? ", hurts me" : ", misses me (not spawned)") : "",
                my_car ? (allow_vehicle ? ", hits my vehicle" : ", passes my vehicle (vehicle friendly fire)") : "",
                present ? "" : " (not streamed)");
    if (!present)
        return false;
    if (on_me && allow_me && !P.dead)
        fake_damage(true, shooter, b.weapon);
    return true;
}

// S9e: mod lag compensation dari InitGame (jambatan sebenar: 0 = tembakan pemain lain jadi peluru GTA dari bidikan dia)
void lag_compensation(int32_t mode)
{
    mc_samp_log("FAKE lag compensation %d (%s)", (int)mode,
                mode ? "bullets of other players from packet 206" : "other players' shots fire their own GTA bullets");
}

// S9b: pencetus samp_test "hit" / "miss" (pintu #37 + #38: tembakan kita kena pemain lain pertama dalam strim / kena
// dinding 20 m timur) dan "hurt" (pintu #38: dia tumbuk kita). S9e: "hitcar" (pintu #37: tembakan kena kenderaan
// pemain lain pertama yang duduk dalam kenderaan, jenis 2, tiada RPC 115 macam SA-MP)
void fake_object_shot(int32_t model);  // S19d "hitobj:<model>"

void fake_combat_action(const char *action)
{
    if (!strncmp(action, "hitobj:", 7))
        return fake_object_shot(atoi(action + 7));
    const bool car = !strcmp(action, "hitcar");
    uint16_t id = 0xFFFF;
    for (uint16_t i = 0; i < 1004 && id == 0xFFFF; ++i)
        if (Remotes[i].present && (!car || Remotes[i].vehicle != 0xFFFF))
            id = i;
    if (id == 0xFFFF)
    {
        mc_samp_log("FAKE %s: no remote player streamed%s", action, car ? " in a vehicle" : "");
        return;
    }
    const FakeRemote &r = Remotes[id];
    const uint8_t weapon = Armed ? Armed : 24;
    Bullet b;
    b.weapon = weapon;
    b.origin[0] = P.x;
    b.origin[1] = P.y;
    b.origin[2] = P.z + 0.6f;
    if (!strcmp(action, "hit"))
    {
        b.type = 1;
        b.id = id;
        b.hit[0] = r.x;
        b.hit[1] = r.y;
        b.hit[2] = r.z + 0.3f;
        b.offset[2] = 0.3f;
        mc_samp_log("FAKE shot hits remote player %u (weapon %u)", (unsigned)id, (unsigned)weapon);
        mcsamp::combat_local_bullet(b);
        fake_damage(false, id, weapon);
    }
    else if (car)
    {
        b.type = 2;
        b.id = r.vehicle;
        b.hit[0] = r.x;
        b.hit[1] = r.y;
        b.hit[2] = r.z + 0.4f;
        b.offset[2] = 0.4f;
        mc_samp_log("FAKE shot hits vehicle %u of remote player %u (weapon %u)", (unsigned)r.vehicle, (unsigned)id,
                    (unsigned)weapon);
        mcsamp::combat_local_bullet(b);
    }
    else if (!strcmp(action, "miss"))
    {
        b.hit[0] = b.offset[0] = P.x + 20.0f;
        b.hit[1] = b.offset[1] = P.y;
        b.hit[2] = b.offset[2] = P.z;
        mc_samp_log("FAKE shot hits a wall 20 m east (weapon %u)", (unsigned)weapon);
        mcsamp::combat_local_bullet(b);
    }
    else
    {
        mc_samp_log("FAKE punched by remote player %u", (unsigned)id);
        fake_damage(true, id, 0);
    }
}

void fake_shot_by_first_remote()
{
    for (uint16_t i = 0; i < 1004; ++i)
        if (Remotes[i].present)
        {
            FakeKiller = i;
            mc_samp_log("FAKE shot by remote player %u (Desert Eagle): the next death reports this killer", (unsigned)i);
            return;
        }
    mc_samp_log("FAKE shot by: no remote player streamed");
}

// ---- S16 kamera palsu. Tanpa skrip: 4 m di selatan ped, 1.6 m lebih tinggi, pandang utara menunduk 0.2 rad (S13).
// Skrip: titik tetap (157 / 158) atau sasaran spectate (4 m di selatan sasaran, 1.6 m lebih tinggi), dengan gerakan skrip
// (82 / 81) menindih kedudukan / titik pandang macam GTA: licin di hujung, kekal di hujung.
struct FakeMove
{
    bool on = false;
    float from[3] = {}, to[3] = {};
    double start = 0.0, time = 0.0;
    void at(float v[3]) const
    {
        const double t = time > 0.0 ? std::min((seconds() - start) / time, 1.0) : 1.0;
        const float k = (float)(0.5 - 0.5 * std::cos(t * 3.14159265));
        for (int i = 0; i < 3; ++i)
            v[i] = from[i] + (to[i] - from[i]) * k;
    }
};
struct FakeCamera
{
    bool script = false;
    int target = 0;  // 0 titik, 1 pemain, 2 kenderaan
    uint16_t id = 0;
    uint8_t mode = 0;
    float pos[3] = {}, look[3] = {};
    FakeMove move, track;
} Cam;
bool Spectate;           // badan sendiri disimpan
bool SpectateBody;
float FollowLogged[3];   // kedudukan terakhir objek yang diikut dalam log
unsigned FollowLogs;

bool target_position(float v[3])
{
    const bool car = Cam.target == 2 || (Cam.target == 1 && Remotes[Cam.id].vehicle != 0xFFFF);
    const uint16_t vehicle = Cam.target == 2 ? Cam.id : Remotes[Cam.id].vehicle;
    if (car ? !Vehicles[vehicle].exists : !Remotes[Cam.id].present)
        return false;
    v[0] = car ? Vehicles[vehicle].x : Remotes[Cam.id].x;
    v[1] = car ? Vehicles[vehicle].y : Remotes[Cam.id].y;
    v[2] = car ? Vehicles[vehicle].z : Remotes[Cam.id].z;
    return true;
}

// Entiti yang kamera ikut dibuang: rujukan GTA jadi kosong dan kamera balik ke ped sendiri (CCamera::Process)
void camera_target_gone(int target, uint16_t id)
{
    if (Cam.target != target || Cam.id != id)
        return;
    Cam = FakeCamera();
    mc_samp_log("FAKE camera target %s %u gone: camera on the own ped", target == 1 ? "player" : "vehicle", (unsigned)id);
}

void fake_camera_view(float pos[3], float forward[3])
{
    // tanpa skrip: arah tepat (bukan beza dua titik jauh dari asal: pembundaran float ubah sudut seretan S13 0.04 darjah)
    float look[3] = {}, ahead[3] = {0.0f, std::cos(0.2f), -std::sin(0.2f)};
    pos[0] = P.x;
    pos[1] = P.y - 4.0f;
    pos[2] = P.z + 1.6f;
    if (Cam.script)
    {
        std::copy(Cam.pos, Cam.pos + 3, pos);
        std::copy(Cam.look, Cam.look + 3, look);
        if (Cam.target && target_position(look) && Cam.mode != 2)
        {
            pos[0] = look[0];
            pos[1] = look[1] - 4.0f;
            pos[2] = look[2] + 1.6f;
        }
        for (int i = 0; i < 3; ++i)
            ahead[i] = look[i] - pos[i];
    }
    if (Cam.move.on)
        Cam.move.at(pos);
    if (Cam.track.on)
    {
        Cam.track.at(look);
        for (int i = 0; i < 3; ++i)
            ahead[i] = look[i] - pos[i];
    }
    const float n = Cam.script || Cam.track.on
                        ? std::sqrt(ahead[0] * ahead[0] + ahead[1] * ahead[1] + ahead[2] * ahead[2])
                        : 1.0f;
    for (int i = 0; i < 3; ++i)
        forward[i] = n > 0.0f ? ahead[i] / n : i == 1 ? 1.0f : 0.0f;
}

bool loading_screen_begin()
{
    Cam = FakeCamera();
    P.set_controllable = false;
    mc_samp_log("FAKE loading_screen_begin");
    return true;
}

void loading_screen()
{
}

// macam jambatan: spawn / pilih kelas sebelum aliran mati habis = aliran tu ditamatkan
void end_death_flow()
{
    if (!P.dead && P.health > 0.0f)
        return;
    P.dead = false;
    P.health = 100.0f;
    mc_samp_log("FAKE death flow ended early");
}

void class_selection()
{
    end_death_flow();
    P.health = 100.0f;
    P.set_controllable = false;
    mc_samp_log("FAKE class_selection");
}

bool spawn(const SpawnInfo &s, bool first)
{
    fake_numbers("spawn", {s.x, s.y, s.z}, {s.angle});
    if (InVehicle != 0xFFFF)
    {
        mc_samp_log("FAKE spawn while in vehicle %u: taken out first", (unsigned)InVehicle);
        leave_vehicle();
    }
    end_death_flow();
    P.x = s.x;
    P.y = s.y;
    P.z = s.z + 0.5f;
    P.angle = s.angle;
    P.skin = s.skin;
    P.set_controllable = true;
    Cam = FakeCamera();
    mc_samp_log("FAKE spawn skin %d pos %.1f %.1f %.1f angle %.1f weapons %d/%d/%d ammo %d%s", (int)s.skin, s.x, s.y,
                s.z, s.angle, (int)s.weapons[0], (int)s.weapons[1], (int)s.weapons[2], (int)s.ammo[0],
                first ? " first" : "");
    return true;
}

void set_position(float x, float y, float z)
{
    fake_numbers("set_position", {x, y, z}, {});
    warp_out_for_position();
    P.x = x;
    P.y = y;
    P.z = z;
    mc_samp_log("FAKE set_position %.1f %.1f %.1f", x, y, z);
}

void set_position_find_z(float x, float y, float z)
{
    fake_numbers("set_position_find_z", {x, y, z}, {});
    warp_out_for_position();
    P.x = x;
    P.y = y;
    P.z = 13.5f;
    mc_samp_log("FAKE find_z %.1f %.1f %.1f", x, y, z);
}

void angle(float degrees)
{
    fake_numbers("angle", {}, {degrees});
    P.angle = degrees;
    mc_samp_log("FAKE angle %.1f", degrees);
}

void skin(int32_t model)
{
    if (P.dead || P.health <= 0.0f)
    {
        P.pending_skin = model;
        mc_samp_log("FAKE skin %d deferred (dead)", (int)model);
        return;
    }
    P.skin = model;
    mc_samp_log("FAKE skin %d", (int)model);
}

static unsigned InteriorOrders;
unsigned interior_orders()
{
    return InteriorOrders;
}

void interior(uint8_t id)
{
    ++InteriorOrders;
    P.interior = id;
    mc_samp_log("FAKE interior %u", (unsigned)id);
}

void set_controllable(bool enabled)
{
    P.set_controllable = enabled;
    mc_samp_log("FAKE set_controllable %d", enabled ? 1 : 0);
}

void health(float h)
{
    fake_numbers("health", {}, {h});
    P.health = h;
    mc_samp_log("FAKE health %.1f", h);
}

void armour(float a)
{
    fake_numbers("armour", {}, {a});
    P.armour = a;
    mc_samp_log("FAKE armour %.1f", a);
}

void clear_weapons()
{
    for (FakeSlot &s : Slots)
        s = FakeSlot();
    Armed = 0;
    mc_samp_log("FAKE clear_weapons");
}

void kill()
{
    P.health = 0.0f;
    P.dead = true;
    P.death_time = seconds();
    mc_samp_log("FAKE kill");
}

void play_sound(int id)
{
    mc_samp_log("FAKE play_sound %d", id);
}

void camera_position(float x, float y, float z)
{
    fake_numbers("camera_position", {x, y, z}, {});
    Cam.move = Cam.track = FakeMove();
    Cam.pos[0] = x;
    Cam.pos[1] = y;
    Cam.pos[2] = z;
    mc_samp_log("FAKE camera_position %.1f %.1f %.1f", x, y, z);
}

void camera_look_at(float x, float y, float z, uint8_t type)
{
    fake_numbers("camera_look_at", {x, y, z}, {});
    Cam.move = Cam.track = FakeMove();
    Cam.script = true;
    Cam.target = 0;
    Cam.look[0] = x;
    Cam.look[1] = y;
    Cam.look[2] = z;
    mc_samp_log("FAKE camera_look_at %.1f %.1f %.1f type %u", x, y, z, (unsigned)type);
}

void camera_behind()
{
    Cam = FakeCamera();
    mc_samp_log("FAKE camera_behind");
}

void camera_move(const float from[3], const float to[3], uint32_t ms)
{
    fake_numbers("camera_move", {from[0], from[1], from[2], to[0], to[1], to[2]}, {});
    Cam.move = Cam.track = FakeMove();
    Cam.move.on = true;
    std::copy(from, from + 3, Cam.move.from);
    std::copy(to, to + 3, Cam.move.to);
    Cam.move.start = seconds();
    Cam.move.time = ms / 1000.0;
    // objek diikut: dipanggil setiap frame dengan dari = ke; log bila sudah bergerak 1 m
    if (!memcmp(from, to, sizeof(float) * 3))
    {
        const float d = std::fabs(from[0] - FollowLogged[0]) + std::fabs(from[1] - FollowLogged[1]) +
                        std::fabs(from[2] - FollowLogged[2]);
        if (d < 1.0f || ++FollowLogs > 40)
            return;
        std::copy(from, from + 3, FollowLogged);
        mc_samp_log("FAKE camera at %.1f %.1f %.1f (%u ms)", from[0], from[1], from[2], (unsigned)ms);
        return;
    }
    mc_samp_log("FAKE camera_move %.1f %.1f %.1f -> %.1f %.1f %.1f in %u ms", from[0], from[1], from[2], to[0], to[1],
                to[2], (unsigned)ms);
}

void camera_track(const float from[3], const float to[3], uint32_t ms)
{
    fake_numbers("camera_track", {from[0], from[1], from[2], to[0], to[1], to[2]}, {});
    Cam.track.on = true;
    std::copy(from, from + 3, Cam.track.from);
    std::copy(to, to + 3, Cam.track.to);
    Cam.track.start = seconds();
    Cam.track.time = ms / 1000.0;
    mc_samp_log("FAKE camera_track %.1f %.1f %.1f -> %.1f %.1f %.1f in %u ms", from[0], from[1], from[2], to[0], to[1],
                to[2], (unsigned)ms);
}

// ---- S16b spectate palsu: badan 20 m atas kamera, kekunci dari pencetus "footkeys" + "stick" samp_test
void spectate_frame(bool body)
{
    if (!Spectate)
        mc_samp_log("FAKE spectate on: HUD hidden");
    Spectate = true;
    if (!body)
        return;
    if (InVehicle != 0xFFFF)
    {
        mc_samp_log("FAKE spectate: taken out of vehicle %u", (unsigned)InVehicle);
        leave_vehicle();
    }
    P.health = 100.0f;
    // kamera masih ikut badan sendiri: badan tak dipindah (jambatan GTA: kalau tak, dua-dua memanjat)
    if (Cam.script || Cam.move.on)
    {
        float pos[3], forward[3];
        fake_camera_view(pos, forward);
        P.x = pos[0];
        P.y = pos[1];
        P.z = pos[2] + 20.0f;
    }
    if (!SpectateBody)
        mc_samp_log("FAKE spectate: own ped parked above the camera, no collision");
    SpectateBody = true;
}

void spectate_end()
{
    if (!Spectate)
        return;
    mc_samp_log("FAKE spectate off: own ped back");
    Spectate = SpectateBody = false;
}

bool spectator_input(SpectatorInput &in)
{
    in = SpectatorInput();
    float forward[3];
    fake_camera_view(in.pos, forward);
    if (seconds() < FootKeysUntil)
        in.keys = FootKeys;
    if (seconds() < StickUntil)
        in.ud = -128;
    return true;
}

bool camera_on_player(uint16_t id, uint8_t mode)
{
    if (id >= 1004 || !Remotes[id].present)
        return false;
    Cam.move = Cam.track = FakeMove();
    Cam.script = true;
    Cam.target = 1;
    Cam.id = id;
    Cam.mode = mode;
    mc_samp_log("FAKE camera_on_player %u mode %u", (unsigned)id, (unsigned)mode);
    return true;
}

bool camera_on_vehicle(uint16_t id, uint8_t mode)
{
    if (id >= 2000 || !Vehicles[id].exists)
        return false;
    Cam.move = Cam.track = FakeMove();
    Cam.script = true;
    Cam.target = 2;
    Cam.id = id;
    Cam.mode = mode;
    mc_samp_log("FAKE camera_on_vehicle %u mode %u", (unsigned)id, (unsigned)mode);
    return true;
}

bool local_onfoot(OnFoot &d, bool dying)
{
    vehicle_tick();
    if (((P.dead || P.health <= 0.0f) && !dying) || InVehicle != 0xFFFF)
        return false;
    d = OnFoot();
    d.x = P.x;
    d.y = P.y;
    d.z = P.z;
    float heading = P.angle * 3.14159265f / 180.0f;
    if (Walk && !surf_vehicle_under())  // S8c: atas kenderaan = berdiri (tak jalan dalam bulatan)
    {
        // bulatan jejari 3 m, satu pusingan 8 s (kira-kira laju jalan kaki)
        const double t = seconds() * 2.0 * 3.14159265 / 8.0;
        d.x = P.x + 3.0f * (float)std::cos(t);
        d.y = P.y + 3.0f * (float)std::sin(t);
        const float speed = 3.0f * 2.0f * 3.14159265f / 8.0f / 50.0f;  // unit GTA = meter setiap frame 50 fps
        d.vx = -speed * (float)std::sin(t);
        d.vy = speed * (float)std::cos(t);
        heading = std::atan2(-d.vx, d.vy);
        d.keys = 0;
        d.ud = 0xFF80;  // kayu bedik ke depan
    }
    // S5c: senjata di tangan + KEY_HANDBRAKE (bidik 128) + KEY_FIRE (4) macam local_onfoot telefon
    d.weapon = Armed;
    if (aiming_now())
        d.keys |= FireToo ? 128 | 4 : 128;
    if (seconds() < SwingUntil)
        d.keys |= 4;  // S9d: KEY_FIRE (butang tumbuk) dengan senjata jarak dekat
    if (seconds() < HoldUntil)
        d.keys |= 4;  // S9f: KEY_FIRE ditahan (bom tangan, satchel, detonator, flamethrower)
    if (seconds() < FootKeysUntil)
        d.keys |= FootKeys;
    // konvensyen quaternion SA-MP (client lama CQuaternion::SetFromMatrix): arah h -> qz = -sin(h / 2)
    d.qw = std::cos(heading * 0.5f);
    d.qz = -std::sin(heading * 0.5f);
    d.health = (uint8_t)std::min(std::max(P.health, 0.0f), 255.0f);
    d.armour = (uint8_t)std::min(std::max(P.armour, 0.0f), 255.0f);
    return true;
}

int32_t money()
{
    return Money;
}

bool ped_position(float pos[3])  // S17b: tanpa log (setiap frame semasa stream berkedudukan)
{
    pos[0] = P.x;
    pos[1] = P.y;
    pos[2] = P.z;
    return true;
}

bool local_place(Place &p)
{
    p = Place();
    p.x = P.x;
    p.y = P.y;
    p.z = P.z;
    p.heading = P.angle;
    p.model = P.skin;
    mc_samp_log("FAKE local_place %.1f %.1f %.1f skin %d", P.x, P.y, P.z, P.skin);
    return true;
}

bool remote_create(const RemoteInfo &r)
{
    fake_numbers("remote_create", {r.x, r.y, r.z}, {r.angle});
    if (r.id >= 1004)
        return false;
    FakeRemote &f = Remotes[r.id];
    f = FakeRemote();
    f.present = true;
    f.x = r.x;
    f.y = r.y;
    f.z = r.z;
    mc_samp_log("FAKE remote_create id %u skin %d pos %.1f %.1f %.1f color %08X", (unsigned)r.id, (int)r.skin, r.x, r.y,
                r.z, (unsigned)r.color);
    return true;
}

void remote_destroy(uint16_t id)
{
    if (id < 1004)
        Remotes[id] = FakeRemote();
    mc_samp_log("FAKE remote_destroy id %u", (unsigned)id);
    camera_target_gone(1, id);
}

void remote_onfoot(uint16_t id, const OnFoot &d)
{
    fake_numbers("remote_onfoot", {d.x, d.y, d.z}, {d.qw, d.qx, d.qy, d.qz, d.vx, d.vy, d.vz});
    if (id >= 1004 || !Remotes[id].present)
        return;
    FakeRemote &f = Remotes[id];
    // S8c: menumpang kenderaan = papar di kenderaan palsu x offset (macam jambatan GTA remote_gta.cpp surf_remote)
    const uint16_t surf = d.surf_id >= 1 && d.surf_id < 2000 && Vehicles[d.surf_id].exists ? d.surf_id : 0;
    if (surf != f.surf)
    {
        if (surf)
            mc_samp_log("FAKE remote_surf id %u vehicle %u offset %.2f %.2f %.2f", (unsigned)id, (unsigned)surf, d.sx,
                        d.sy, d.sz);
        else
            mc_samp_log("FAKE remote_surf id %u off (vehicle %u)", (unsigned)id, (unsigned)f.surf);
        f.surf = surf;
        f.surf_logs = 0;
    }
    if (surf)
    {
        float wx, wy, wz;
        surf_world(Vehicles[surf], d.sx, d.sy, d.sz, wx, wy, wz);
        const float mx = wx - f.surf_x, my = wy - f.surf_y;
        if (f.surf_logs == 0 || (f.surf_logs < 6 && mx * mx + my * my > 25.0f))
        {
            mc_samp_log("FAKE remote_surf id %u shown on vehicle %u at %.1f %.1f %.1f", (unsigned)id, (unsigned)surf, wx,
                        wy, wz);
            f.surf_x = wx;
            f.surf_y = wy;
            ++f.surf_logs;
        }
    }
    const float dx = d.x - f.x, dy = d.y - f.y;
    if (dx * dx + dy * dy < 1.0f)
        return;
    f.x = d.x;
    f.y = d.y;
    f.z = d.z;
    if (++f.moves <= 5)
        mc_samp_log("FAKE remote_moved id %u pos %.1f %.1f %.1f", (unsigned)id, d.x, d.y, d.z);
}

void remote_skin(uint16_t id, int32_t skin)
{
    mc_samp_log("FAKE remote_skin id %u skin %d", (unsigned)id, (int)skin);
}

void remote_color(uint16_t id, uint32_t rgba)
{
    mc_samp_log("FAKE remote_color id %u %08X", (unsigned)id, (unsigned)rgba);
}

void remote_marker(uint16_t id, bool show, float x, float y, float z, uint32_t rgba)
{
    fake_numbers("remote_marker", {x, y, z}, {});
    (void)x;
    (void)y;
    (void)z;
    (void)rgba;
    (void)id;
    (void)show;
}

void remote_vehicle_tick(uint16_t id);

void remote_process()
{
    for (int i = 0; i < 1004; ++i)
        if (Remotes[i].present)
            remote_vehicle_tick((uint16_t)i);  // S6b: task masuk / keluar palsu ikut masa
}

// ---- S5a
void give_money(int32_t amount)
{
    Money += amount;
    mc_samp_log("FAKE give_money %d -> %d", (int)amount, (int)Money);
}

void drunk_visuals(int32_t amount)
{
    if (amount == DrunkVisual)
        return;
    // log hanya 0, nilai pertama selepas 0, dan gandaan 50 (nilai turun setiap frame semasa mabuk)
    const bool show = amount == 0 || DrunkVisual <= 0 || amount % 50 == 0;
    DrunkVisual = amount;
    if (show)
        mc_samp_log("FAKE drunk_visuals %d", (int)amount);
}

void drunk_hud(bool hidden)
{
    mc_samp_log("FAKE drunk_hud: GTA HUD + radar %s", hidden ? "hidden" : "back");
}

bool HudOff;
void hud_off(bool off)
{
    HudOff = off;
    mc_samp_log("FAKE hud_off %d", off);
}

bool hud_shown()
{
    return !HudOff;
}

void hud_hide_parts(uint32_t parts)
{
    mc_samp_log("FAKE hud_hide_parts %#x", (unsigned)parts);
}

bool hud_numbers(HudNumbers &n)
{
    n = {100.0f, 100.0f, 50.0f, 1.0f, 2, 24, 7, 63, 1500, 0.25f};
    return true;
}

void gravity(float g)
{
    fake_numbers("gravity", {}, {g});
    mc_samp_log("FAKE gravity %.4f", g);
}

void velocity(float x, float y, float z)
{
    fake_numbers("velocity", {}, {x, y, z});
    mc_samp_log("FAKE velocity %.3f %.3f %.3f", x, y, z);
}

void drunk_steering(bool strong)
{
    mc_samp_log("FAKE drunk_steering strong %d", (int)strong);
}

void weapon_skill(int32_t type, uint16_t level)
{
    mc_samp_log("FAKE weapon_skill type %d level %u", (int)type, (unsigned)level);
}

void fighting_style(int32_t who, uint8_t style)
{
    if (who == LocalPed)
        mc_samp_log("FAKE fighting_style self %u", (unsigned)style);
    else
        mc_samp_log("FAKE fighting_style id %d %u", (int)who, (unsigned)style);
}

FakeAnim &anim_of(int32_t who)
{
    return Anims[who];
}

FakeSpecial &special_of(int32_t who)
{
    return Specials[who == mcsamp::game::LocalPed ? 1004 : (who >= 0 && who < 1004 ? who : 1004)];
}

const char *who_text(int32_t who, char *buf, size_t n)
{
    if (who == mcsamp::game::LocalPed)
        snprintf(buf, n, "self");
    else if (who >= mcsamp::game::ActorPeds)
        snprintf(buf, n, "actor %d", (int)(who - mcsamp::game::ActorPeds));
    else
        snprintf(buf, n, "id %d", (int)who);
    return buf;
}

AnimResult animation(int32_t who, const Animation &a)
{
    fake_numbers("animation", {}, {a.delta});
    if (!strncmp(a.lib, "NOSUCH", 6))
        return AnimResult::Invalid;
    if (strcmp(a.lib, "PED") != 0)
    {
        FakeLib *lib = nullptr;
        for (FakeLib &l : Libs)
            if (l.name == a.lib)
                lib = &l;
        if (!lib)
        {
            Libs.push_back({a.lib, seconds()});
            mc_samp_log("FAKE animation library %s requested", a.lib);
            return AnimResult::Loading;
        }
        if (seconds() - lib->requested < 0.3)
            return AnimResult::Loading;
    }
    char text[24];
    mc_samp_log("FAKE animation %s %s:%s loop %d time %d", who_text(who, text, sizeof(text)), a.lib, a.name, (int)a.loop,
                (int)a.time);
    FakeAnim &f = anim_of(who);
    f.active = true;
    snprintf(f.lib, sizeof(f.lib), "%s", a.lib);
    snprintf(f.name, sizeof(f.name), "%s", a.name);
    f.delta = a.delta;
    f.loop = a.loop;
    f.lock_x = a.lock_x;
    f.lock_y = a.lock_y;
    f.freeze = a.freeze;
    f.time = a.time;
    f.start = seconds();
    return AnimResult::Played;
}

void clear_animation(int32_t who)
{
    anim_of(who).active = false;
    if (who == LocalPed && InVehicle != 0xFFFF)
    {
        mc_samp_log("FAKE clear_animation self in vehicle %u: out of the vehicle", (unsigned)InVehicle);
        leave_vehicle();
    }
    else
    {
        char text[24];
        mc_samp_log("FAKE clear_animation %s", who_text(who, text, sizeof(text)));
    }
}

// ---- S5b special action (palsu: keadaan dalam memori, setiap mula / henti dilog)
bool special_has(int32_t who, uint8_t action)
{
    const FakeSpecial &s = special_of(who);
    switch (action)
    {
    case special::Duck:
        return s.duck;
    case special::Jetpack:
        return s.jetpack;
    case special::HandsUp:
        return s.hands_up;
    case special::Cellphone:
        return s.phone;
    case special::Pissing:
        return s.piss;
    case special::Beer:
    case special::Cigar:
    case special::Wine:
    case special::Sprunk:
        return s.stuff == action;
    case special::Cuffed:
        return s.cuffed;
    case special::Carry:
        return s.carry;
    case special::EnterVehicle:
        // S6b: macam jambatan GTA (task masuk aktif): pemain sendiri lapor ENTER_VEHICLE dalam sync 207 masa naik
        return who == mcsamp::game::LocalPed && EnterTarget != 0xFFFF;
    default:
        return false;
    }
}

bool special_waits(uint16_t)
{
    return false;
}

bool special_start(int32_t who, uint8_t action)
{
    FakeSpecial &s = special_of(who);
    char w[16];
    mc_samp_log("FAKE special_start %s action %u", who_text(who, w, sizeof(w)), (unsigned)action);
    switch (action)
    {
    case special::Duck:
        if (who == LocalPed)
            return false;
        s.duck = true;
        return true;
    case special::Jetpack:
        s.jetpack = true;
        return true;
    case special::HandsUp:
        s.hands_up = true;
        return true;
    case special::Cellphone:
        s.phone = true;
        return true;
    case special::Pissing:
        s.piss = true;
        return true;
    case special::Beer:
    case special::Cigar:
    case special::Wine:
    case special::Sprunk:
        s.stuff = action;
        return true;
    case special::Cuffed:
        s.cuffed = true;
        return true;
    case special::Carry:
        s.carry = true;
        return true;
    default:
        return false;
    }
}

void special_stop(int32_t who, uint8_t action)
{
    FakeSpecial &s = special_of(who);
    char w[16];
    mc_samp_log("FAKE special_stop %s action %u", who_text(who, w, sizeof(w)), (unsigned)action);
    switch (action)
    {
    case special::Duck:
        s.duck = false;
        break;
    case special::Jetpack:
        s.jetpack = false;
        break;
    case special::HandsUp:
        s.hands_up = false;
        anim_of(who).active = false;
        break;
    case special::Cellphone:
        s.phone = false;
        break;
    case special::Pissing:
        s.piss = false;
        break;
    case special::Beer:
    case special::Cigar:
    case special::Wine:
    case special::Sprunk:
        s.stuff = 0;
        break;
    case special::Cuffed:
        s.cuffed = false;
        break;
    case special::Carry:
        s.carry = false;
        break;
    default:
        break;
    }
}

void special_process()
{
}

bool ped_female(int32_t)
{
    return false;
}

// S6b: pemain lain ikut kenderaan palsu; pemain sendiri kekal false (ujian S5b tanpa kenderaan)
bool ped_in_vehicle(int32_t who)
{
    return who >= 0 && who < 1004 && Remotes[who].vehicle != 0xFFFF;
}

bool animation_playing(int32_t who)
{
    // animasi tak berulang (bukan loop) habis selepas 1 s; masa positif = habis ikut masa (ms)
    const FakeAnim &f = anim_of(who);
    if (!f.active)
        return false;
    if (f.time > 0)
        return seconds() - f.start < f.time / 1000.0;
    return f.loop || seconds() - f.start < 1.0;
}

bool animation_held(int32_t who, const char *name)
{
    const FakeAnim &f = anim_of(who);
    return name && f.freeze && !strcasecmp(f.name, name);
}

void animation_stop(int32_t who)
{
    anim_of(who).active = false;
    char w[16];
    mc_samp_log("FAKE animation_stop %s", who_text(who, w, sizeof(w)));
}

void local_stick(int16_t &lr, int16_t &ud, bool &sprint)
{
    lr = 0;
    ud = seconds() < StickUntil ? -128 : 0;
    sprint = false;
}

const char *control_key(const char *)  // telefon
{
    return nullptr;
}

void key_edges(KeyEdges &p)
{
    p = PadPress;
    PadPress = KeyEdges();
    MenuPress = MenuKeys();  // tiada menu frame ni
}

void menu_keys(MenuKeys &k)
{
    k = MenuPress;
    MenuPress = MenuKeys();
}

void menu_sound(MenuSound s)
{
    static const char *const names[] = {"move", "pick", "exit"};
    mc_samp_log("FAKE menu_sound %s", names[(int)s]);
}

bool local_attack_pressed()
{
    const bool pressed = AttackPress;
    AttackPress = false;
    return pressed;
}

uint32_t anim_key(const char *name)
{
    // FNV-1a huruf besar (GTA guna CKeyGen; palsu cuma perlu tetap dalam satu proses)
    uint32_t h = 2166136261u;
    for (const char *p = name; p && *p; ++p)
    {
        h ^= (uint8_t)toupper((unsigned char)*p);
        h *= 16777619u;
    }
    return h;
}

bool local_animation(NetAnim &a)
{
    a = NetAnim();
    const FakeAnim &f = anim_of(LocalPed);
    if (animation_playing(LocalPed))
    {
        a.named = true;
        snprintf(a.lib, sizeof(a.lib), "%s", f.lib);
        snprintf(a.name, sizeof(a.name), "%s", f.name);
        a.delta = f.delta;
        a.loop = f.loop;
        a.lock_x = f.lock_x;
        a.lock_y = f.lock_y;
        a.freeze = f.freeze;
        a.time = f.time > 0 ? 1 : f.time < 0 ? -1 : 0;
        return true;
    }
    a.native_key = anim_key(Walk ? "WALK_civi" : "IDLE_stance");
    return true;
}

// ---- S5c senjata pemain sendiri + aim (palsu: inventori dalam memori, bidik ikut pencetus)
void give_weapon(int32_t type, int32_t ammo)
{
    const int slot = slot_of(type);
    if (slot < 0)
        return;
    FakeSlot &s = Slots[slot];
    if (s.type != type)
        s.ammo = ammo < 0 ? 99999u : (uint32_t)ammo;
    else  // GTA CPed::GiveWeapon: sama = tambah (negatif = tolak)
        s.ammo = (int64_t)s.ammo + ammo > 0 ? (uint32_t)((int64_t)s.ammo + ammo) : 0u;
    s.type = (uint8_t)type;
    Armed = (uint8_t)type;
    mc_samp_log("FAKE give_weapon %d ammo %d (slot %d now %u)", (int)type, (int)ammo, slot, (unsigned)s.ammo);
}

void armed_weapon(int32_t type)
{
    const int slot = slot_of(type);
    if (type != 0 && (slot < 0 || Slots[slot].type != type))
    {
        mc_samp_log("FAKE armed_weapon %d: not owned, ignored", (int)type);
        return;
    }
    Armed = (uint8_t)type;
    mc_samp_log("FAKE armed_weapon %d", (int)type);
}

void weapon_ammo(int32_t type, int32_t ammo)
{
    const int slot = slot_of(type);
    if (slot < 0 || Slots[slot].type != type)
        return;
    Slots[slot].ammo = (uint32_t)(ammo > 0 ? ammo : 0);
    mc_samp_log("FAKE weapon_ammo %d ammo %d", (int)type, (int)ammo);
}

bool turret_model(int32_t m)  // R5 CVehicle::HasTurret
{
    return m == 432 || m == 564 || m == 407 || m == 601;
}

double turret_yaw_now()
{
    double k = 1.0;
    if (TurretSweepTime > 0.0)
    {
        k = (seconds() - TurretSweepStart) / TurretSweepTime;
        k = k < 0.0 ? 0.0 : k > 1.0 ? 1.0 : k;
    }
    return TurretYawFrom + TurretYawDelta * k;
}

bool turret_camera()  // pemandu kenderaan turret: kamera turret palsu (mula = arah kenderaan)
{
    if (InVehicle == 0xFFFF || Seat != 0 || !turret_model(Vehicles[InVehicle].model))
        return false;
    if (TurretCamVehicle != InVehicle)
    {
        TurretCamVehicle = InVehicle;
        TurretYawFrom = Vehicles[InVehicle].angle;
        TurretYawDelta = 0.0;
        TurretSweepTime = 0.0;
    }
    return true;
}

bool local_aim(Aim &a)
{
    a = Aim();
    if (turret_camera())
    {
        // S9h: kamera belakang kenderaan, depan ikut sudut kamera turret palsu
        const FakeVehicle &v = Vehicles[InVehicle];
        const double yaw = turret_yaw_now() * 3.14159265358979 / 180.0;
        a.cam_mode = 18;
        a.fx = (float)-std::sin(yaw);
        a.fy = (float)std::cos(yaw);
        a.fz = -0.1f;
        a.px = v.x - a.fx * 6.0f;
        a.py = v.y - a.fy * 6.0f;
        a.pz = v.z + 2.0f;
        a.aspect = 1.7777f;
        return true;
    }
    if (Spectate || Cam.script || Cam.move.on)
    {
        // kamera skrip (S2, S16) macam telefon: CCam::Source / Front ikut skrip. Mod GTA: 4 ikut ped, 3 belakang kereta,
        // 15 tetap, 14 sisi
        float pos[3], forward[3];
        fake_camera_view(pos, forward);
        a.cam_mode = !Cam.script ? 4 : !Cam.target || Cam.mode == 2 ? 15 : Cam.mode == 3 ? 14 : Cam.target == 1 ? 4 : 3;
        a.px = pos[0];
        a.py = pos[1];
        a.pz = pos[2];
        a.fx = forward[0];
        a.fy = forward[1];
        a.fz = forward[2];
        a.aspect = 1.7777f;
        return true;
    }
    // kamera di belakang ped, pandang ke utara (+y); bidik = mod 53 (AIMWEAPON), lain = 4 (FOLLOWPED)
    a.cam_mode = aiming_now() ? 53 : 4;
    a.fx = 0.0f;
    a.fy = 1.0f;
    a.fz = -0.05f;
    a.px = P.x;
    a.py = P.y - 3.0f;
    a.pz = P.z + 0.8f;
    a.zoom = aiming_now() ? 0.2f : 0.0f;
    a.aspect = 1.7777f;
    const int slot = slot_of(Armed);
    a.weapon_state = slot >= 0 && Slots[slot].ammo > 1 ? 2 : slot >= 0 ? (uint8_t)Slots[slot].ammo : 0;
    if (aiming_now() && FireToo && seconds() >= ReloadFrom && seconds() < ReloadFrom + 0.6)
        a.weapon_state = 3;
    return true;
}

bool local_aiming()
{
    return aiming_now();
}

bool local_weapons(WeaponSlots &w)
{
    w = WeaponSlots();
    for (int i = 0; i < 13; ++i)
    {
        w.type[i] = Slots[i].type;
        w.ammo[i] = Slots[i].ammo;
    }
    return true;
}

int32_t local_target()
{
    // kunci sasaran palsu: semasa bidik, pemain lain pertama dalam strim
    if (!aiming_now())
        return -1;
    for (int i = 0; i < 1004; ++i)
        if (Remotes[i].present)
            return i;
    return -1;
}

void remote_weapon(uint16_t id, uint8_t type, uint16_t skill)
{
    if (id >= 1004)
        return;
    RemoteGuns[id].weapon = type;
    mc_samp_log("FAKE remote_weapon id %u weapon %u skill %u", (unsigned)id, (unsigned)type, (unsigned)skill);
}

void remote_weapon_state(uint16_t id, uint8_t state)
{
    if (id >= 1004 || state > 3)
        return;
    if (state == 3)
        mc_samp_log("FAKE remote_weapon_state id %u: reloading", (unsigned)id);
}

void remote_aim(uint16_t id, bool aiming, bool has_point, float x, float y, float z, bool firing)
{
    fake_numbers("remote_aim", {x, y, z}, {});
    if (id >= 1004)
        return;
    FakeRemoteGun &g = RemoteGuns[id];
    if (g.aiming == aiming && g.firing == firing && g.has_point == has_point)
        return;
    g.aiming = aiming;
    g.firing = firing;
    g.has_point = has_point;
    if (has_point)
        mc_samp_log("FAKE remote_aim id %u aiming %d firing %d point %.1f %.1f %.1f", (unsigned)id, aiming ? 1 : 0,
                    firing ? 1 : 0, x, y, z);
    else
        mc_samp_log("FAKE remote_aim id %u aiming %d firing %d no point", (unsigned)id, aiming ? 1 : 0,
                    firing ? 1 : 0);
}

// ---- S6a kenderaan palsu
bool vehicle_create(const VehicleSpawn &s)
{
    fake_numbers("vehicle_create", {s.x, s.y, s.z}, {s.angle, s.health});
    if (s.id == 0 || s.id >= 2000)
        return false;
    FakeVehicle &v = Vehicles[s.id];
    v = FakeVehicle();
    v.exists = true;
    v.model = s.model;
    v.x = s.x;
    v.y = s.y;
    v.z = s.z;
    v.angle = s.angle;
    v.health = s.health;
    v.siren = s.siren;
    if (s.model == 537 || s.model == 538 || s.model == 449)
    {
        // S8e: keretapi misi palsu (jambatan GTA: CREATE_MISSION_TRAIN jenis 5 / 3 / 9)
        v.train = v.engine = true;
        v.carriages = s.model == 449 ? 0 : 3;
        mc_samp_log("FAKE vehicle_create id %u model %d: mission train type %d, %u carriages behind, direction %d",
                    (unsigned)s.id, (int)s.model, s.model == 538 ? 5 : s.model == 537 ? 3 : 9, (unsigned)v.carriages,
                    s.angle > 180.0f ? 1 : 0);
        return true;
    }
    mc_samp_log("FAKE vehicle_create id %u model %d%s", (unsigned)s.id, (int)s.model, s.siren ? " siren" : "");
    return true;
}

void vehicle_destroy(uint16_t id)
{
    if (id >= 2000 || !Vehicles[id].exists)
        return;
    if (Vehicles[id].engine)
    {
        // S8e: DELETE_MISSION_TRAIN palsu = gerabak lokomotif ni juga dibuang
        unsigned removed = 0;
        for (int i = 1; i < 2000; ++i)
            if (Vehicles[i].exists && Vehicles[i].train_engine == id)
            {
                if (InVehicle == i)
                    leave_vehicle();
                Vehicles[i] = FakeVehicle();
                ++removed;
            }
        mc_samp_log("FAKE train %u removed with %u carriages", (unsigned)id, removed);
    }
    if (InVehicle == id)
        leave_vehicle();
    camera_target_gone(2, id);
    // S7b: pautan treler dibuang dari kedua-dua belah
    if (Vehicles[id].trailer != 0xFFFF)
        Vehicles[Vehicles[id].trailer].towed_by = 0xFFFF;
    if (Vehicles[id].towed_by != 0xFFFF)
        Vehicles[Vehicles[id].towed_by].trailer = 0xFFFF;
    if (PushId == id)
        PushId = 0xFFFF;
    Vehicles[id] = FakeVehicle();
    mc_samp_log("FAKE vehicle_destroy id %u", (unsigned)id);
}

void vehicle_position(uint16_t id, float x, float y, float z)
{
    fake_numbers("vehicle_position", {x, y, z}, {});
    if (id >= 2000 || !Vehicles[id].exists)
        return;
    if (Vehicles[id].train && !Vehicles[id].engine)
        return;  // S8e: gerabak ikut lokomotif (jambatan GTA abaikan)
    FakeVehicle &v = Vehicles[id];
    v.x = x;
    v.y = y;
    v.z = z;
    mc_samp_log("FAKE vehicle_position id %u %.2f %.2f %.2f", (unsigned)id, x, y, z);
}

void vehicle_zangle(uint16_t id, float angle)
{
    fake_numbers("vehicle_zangle", {}, {angle});
    if (id >= 2000 || !Vehicles[id].exists || Vehicles[id].train)
        return;  // S8e: arah keretapi dari landasan
    Vehicles[id].angle = angle;
    mc_samp_log("FAKE vehicle_zangle id %u %.1f", (unsigned)id, angle);
}

void vehicle_health(uint16_t id, float health)
{
    fake_numbers("vehicle_health", {}, {health});
    if (id >= 2000 || !Vehicles[id].exists)
        return;
    Vehicles[id].health = health;
    mc_samp_log("FAKE vehicle_health id %u %.1f", (unsigned)id, health);
}

void local_vehicle_velocity(uint8_t type, float x, float y, float z)
{
    fake_numbers("local_vehicle_velocity", {}, {x, y, z});
    if (InVehicle == 0xFFFF)
        return;
    if (type == 0)
    {
        FakeVehicle &v = Vehicles[InVehicle];
        v.vx = x;
        v.vy = y;
        v.vz = z;
        v.coast_until = seconds() + 0.3;
    }
    mc_samp_log("FAKE local_vehicle_velocity type %u %.3f %.3f %.3f", (unsigned)type, x, y, z);
}

bool put_in_vehicle(uint16_t id, uint8_t seat)
{
    if (id >= 2000 || !Vehicles[id].exists || seat > max_passengers(Vehicles[id].model))
        return false;
    InVehicle = id;
    Seat = seat;
    EnterTarget = 0xFFFF;
    ExitAt = 0.0;
    mc_samp_log("FAKE put_in_vehicle id %u seat %u", (unsigned)id, (unsigned)seat);
    return true;
}

void remove_from_vehicle()
{
    if (InVehicle == 0xFFFF)
        return;
    ExitAt = seconds() + 1.0;
    mc_samp_log("FAKE remove_from_vehicle %u (exit task 1 s)", (unsigned)InVehicle);
}

bool local_vehicle(LocalVehicle &s)
{
    vehicle_tick();
    s = LocalVehicle();
    if (EnterTarget != 0xFFFF)
    {
        s.entering = true;
        s.enter_id = EnterTarget;
        s.enter_passenger = EnterPassenger;
    }
    if (InVehicle != 0xFFFF)
    {
        s.in_vehicle = true;
        s.id = InVehicle;
        s.driver = Seat == 0;
        s.seat = Seat;
        s.exiting = ExitAt > 0.0;
    }
    return true;
}

bool local_incar(InCar &d)
{
    if (InVehicle == 0xFFFF || Seat != 0)
        return false;
    const FakeVehicle &v = Vehicles[InVehicle];
    d = InCar();
    const float h = v.angle * 3.14159265f / 180.0f;
    d.qw = std::cos(h / 2.0f);  // client SA-MP: pusing h pada paksi z = (cos h/2, 0, 0, -sin h/2)
    d.qz = -std::sin(h / 2.0f);
    d.x = v.x;
    d.y = v.y;
    d.z = v.z;
    d.vx = v.vx;
    d.vy = v.vy;
    d.vz = v.vz;
    d.car_health = v.health;
    d.health = (uint8_t)(P.health > 255.0f ? 255.0f : P.health);
    d.weapon = Armed;
    if (seconds() < DriveUntil)
        d.keys |= 8;  // KEY_SPRINT = pecut
    if (seconds() < DriveByUntil)
        d.keys |= 4 | (DriveByLeft ? 256 : 64);  // S9d: KEY_FIRE + KEY_LOOK_LEFT / KEY_LOOK_RIGHT (drive-by pemandu)
    for (const CarKeys &k : CarKeyList)
        if (seconds() < k.until)
            d.keys |= k.keys;  // S9g: senjata kenderaan udara (jambatan sebenar: dari masa tembakan GTA)
    if (v.engine)
        d.lean = std::sqrt(v.vx * v.vx + v.vy * v.vy);  // S8e: laju landasan palsu (m setiap frame 50 fps)
    if (v.model == 520)
    {
        // S9i: muncung Hydra palsu separuh (45 darjah) = u32 (sekarang | sebelum << 16) dalam bit medan lean
        const uint32_t raw = 2500u | (2500u << 16);
        memcpy(&d.lean, &raw, sizeof(d.lean));
    }
    return true;
}

// ---- S6b pemain lain dalam kenderaan palsu
void remote_vehicle_tick(uint16_t id)
{
    FakeRemote &f = Remotes[id];
    const double now = seconds();
    if (f.enter_vehicle != 0xFFFF && now >= f.enter_done)
    {
        if (Vehicles[f.enter_vehicle].exists)
        {
            f.vehicle = f.enter_vehicle;
            f.seat = f.enter_passenger ? 1 : 0;
            mc_samp_log("FAKE remote id %u seated in vehicle %u seat %u (enter task done)", (unsigned)id,
                        (unsigned)f.vehicle, (unsigned)f.seat);
        }
        f.enter_vehicle = 0xFFFF;
    }
    if (f.vehicle != 0xFFFF && f.exit_done > 0.0 && now >= f.exit_done)
    {
        mc_samp_log("FAKE remote id %u out of vehicle %u (exit task done)", (unsigned)id, (unsigned)f.vehicle);
        f.vehicle = 0xFFFF;
        f.seat = 0;
        f.exit_done = 0.0;
    }
}

bool remote_seat(uint16_t id, RemoteSeat &s)
{
    if (id >= 1004 || !Remotes[id].present)
        return false;
    remote_vehicle_tick(id);
    const FakeRemote &f = Remotes[id];
    s = RemoteSeat();
    s.in_vehicle = f.vehicle != 0xFFFF;
    s.vehicle = f.vehicle;
    s.seat = f.seat;
    s.entering = f.enter_vehicle != 0xFFFF;
    s.enter_vehicle = f.enter_vehicle;
    s.exiting = f.exit_done > 0.0;
    return true;
}

bool remote_put_in_vehicle(uint16_t id, uint16_t vehicle, uint8_t seat)
{
    if (id >= 1004 || !Remotes[id].present || vehicle >= 2000 || !Vehicles[vehicle].exists ||
        seat > max_passengers(Vehicles[vehicle].model))
        return false;
    FakeRemote &f = Remotes[id];
    f.vehicle = vehicle;
    f.seat = seat;
    f.enter_vehicle = 0xFFFF;
    f.exit_done = 0.0;
    mc_samp_log("FAKE remote_put_in_vehicle id %u vehicle %u seat %u", (unsigned)id, (unsigned)vehicle, (unsigned)seat);
    return true;
}

void remote_remove_from_vehicle(uint16_t id, const OnFoot *)
{
    if (id >= 1004 || Remotes[id].vehicle == 0xFFFF)
        return;
    FakeRemote &f = Remotes[id];
    mc_samp_log("FAKE remote_remove_from_vehicle id %u vehicle %u", (unsigned)id, (unsigned)f.vehicle);
    f.vehicle = 0xFFFF;
    f.seat = 0;
    f.exit_done = 0.0;
}

bool remote_enter_vehicle(uint16_t id, uint16_t vehicle, bool passenger)
{
    if (id >= 1004 || !Remotes[id].present || Remotes[id].vehicle != 0xFFFF || vehicle >= 2000 ||
        !Vehicles[vehicle].exists)
        return false;
    FakeRemote &f = Remotes[id];
    f.enter_vehicle = vehicle;
    f.enter_passenger = passenger;
    f.enter_done = seconds() + 1.5;
    mc_samp_log("FAKE remote_enter_vehicle id %u vehicle %u as %s (task 1.5 s)", (unsigned)id, (unsigned)vehicle,
                passenger ? "passenger" : "driver");
    return true;
}

bool remote_jump_out(uint16_t, bool)
{
    return false;  // game palsu: kenderaan sentiasa berhenti bila dia keluar
}

void remote_exit_vehicle(uint16_t id)
{
    if (id >= 1004 || Remotes[id].vehicle == 0xFFFF)
        return;
    FakeRemote &f = Remotes[id];
    f.exit_done = seconds() + 1.0;
    mc_samp_log("FAKE remote_exit_vehicle id %u vehicle %u (task 1 s)", (unsigned)id, (unsigned)f.vehicle);
}

void remote_incar(uint16_t id, uint16_t vehicle, const InCar &d)
{
    fake_numbers("remote_incar", {d.x, d.y, d.z}, {d.qw, d.qx, d.qy, d.qz, d.vx, d.vy, d.vz, d.car_health});
    if (id >= 1004 || vehicle >= 2000)
        return;
    FakeRemote &f = Remotes[id];
    if (Vehicles[vehicle].exists && f.vehicle == vehicle && f.seat == 0)
    {
        // kenderaan palsu ikut sync pemandu (macam jambatan GTA)
        FakeVehicle &v = Vehicles[vehicle];
        v.x = d.x;
        v.y = d.y;
        v.z = d.z;
        v.vx = d.vx;
        v.vy = d.vy;
        v.vz = d.vz;
        v.coast_until = seconds() + 0.3;
    }
    const bool keys_changed = f.incar_keys != (int)d.keys;
    f.incar_keys = d.keys;
    if (++f.incar_logs <= 3 || f.incar_logs % 20 == 0 || keys_changed)
        mc_samp_log("FAKE remote_incar id %u vehicle %u pos %.1f %.1f %.1f speed %.1f km/h keys %u", (unsigned)id,
                    (unsigned)vehicle, d.x, d.y, d.z, std::sqrt(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz) * 180.0f,
                    (unsigned)d.keys);
    if (f.car_health != d.car_health)
    {
        mc_samp_log("FAKE remote vehicle %u health %.0f (sync 200)", (unsigned)vehicle, d.car_health);
        f.car_health = d.car_health;
    }
    // S8e: keretapi pemain lain (jambatan GTA: laju landasan sync dikekal, jauh > 10 m = letak semula atas landasan)
    if (Vehicles[vehicle].exists && Vehicles[vehicle].engine && std::fabs(d.lean) > 0.001f)
    {
        static unsigned train_logs;
        if (++train_logs <= 3 || train_logs % 20 == 0)
            mc_samp_log("FAKE remote_train id %u vehicle %u train speed %.3f", (unsigned)id, (unsigned)vehicle, d.lean);
    }
}

void remote_passenger(uint16_t id, const Passenger &d)
{
    fake_numbers("remote_passenger", {d.x, d.y, d.z}, {});
    if (id >= 1004)
        return;
    if (++Remotes[id].passenger_logs <= 2)
        mc_samp_log("FAKE remote_passenger id %u health %u armour %u", (unsigned)id, (unsigned)d.health,
                    (unsigned)d.armour);
}

bool local_passenger(Passenger &d)
{
    if (InVehicle == 0xFFFF || Seat == 0)
        return false;
    d = Passenger();
    d.x = P.x;
    d.y = P.y;
    d.z = P.z;
    d.health = (uint8_t)(P.health > 255.0f ? 255.0f : P.health);
    d.weapon = Armed;
    if (aiming_now() && FireToo)
        d.keys |= 4;  // S8d: tembak drive-by palsu (pencetus "fire")
    return true;
}

// ---- S8d drive-by palsu: task mula bila penumpang, tamat bila keluar / diminta; pemain lain: log bila berubah
static bool FakeDriveBy = false;
static uint8_t FakeRemoteDriveBy[1000];

bool local_driveby()
{
    if (InVehicle == 0xFFFF || Seat == 0)
        FakeDriveBy = false;
    return FakeDriveBy;
}

bool local_driveby_armed()
{
    const int slot = slot_of(Armed);
    return ((Armed >= 22 && Armed <= 34) || Armed == 38) && slot >= 0 && Slots[slot].type == Armed && Slots[slot].ammo > 0;
}

bool local_driveby_start()
{
    if (InVehicle == 0xFFFF || Seat == 0)
        return false;
    if (!FakeDriveBy)
        mc_samp_log("FAKE drive-by start (vehicle %u seat %u, weapon %u)", (unsigned)InVehicle, (unsigned)Seat,
                    (unsigned)Armed);
    FakeDriveBy = true;
    return true;
}

void local_driveby_stop()
{
    if (FakeDriveBy)
        mc_samp_log("FAKE drive-by stop");
    FakeDriveBy = false;
}

void local_driveby_ended()
{
    mc_samp_log("FAKE drive-by ended: aiming off");
}

void remote_driveby(uint16_t id, bool want, bool has_point, float x, float y, float z, bool firing)
{
    fake_numbers("remote_driveby", {x, y, z}, {});
    (void)x;
    (void)y;
    (void)z;
    if (id >= 1000)
        return;
    const uint8_t s = (uint8_t)((want ? 1 : 0) | (firing ? 2 : 0));
    if (s == FakeRemoteDriveBy[id])
        return;
    FakeRemoteDriveBy[id] = s;
    mc_samp_log("FAKE remote_driveby id %u %s%s%s", (unsigned)id, want ? "on" : "off", firing ? " + fire" : "",
                has_point ? " (aim point)" : "");
}

// ---- S9d tumbukan + drive-by pemandu pemain lain. Jambatan sebenar: task tumbuk GTA / animasi + peluru GTA, kena kita =
// rosak GTA lewat pintu #38. Palsu: kena kita bila dekat (tumbuk 5 m, drive-by 30 m), rosak lalu fake_damage (pintu #38).
static uint8_t FakeDriverDriveBy[1004];

float distance_to_me(uint16_t id)
{
    const FakeRemote &r = Remotes[id];
    float x = r.x, y = r.y;
    if (r.vehicle != 0xFFFF && r.vehicle < 2000 && Vehicles[r.vehicle].exists)
    {
        x = Vehicles[r.vehicle].x;
        y = Vehicles[r.vehicle].y;
    }
    return std::sqrt((x - P.x) * (x - P.x) + (y - P.y) * (y - P.y));
}

void remote_melee(uint16_t id, uint8_t weapon, bool style, bool aim)
{
    if (id >= 1004 || !Remotes[id].present)
        return;
    const float d = distance_to_me(id);
    const bool hit = !style && d < 5.0f && !P.dead && InVehicle == 0xFFFF;
    mc_samp_log("FAKE remote_melee id %u weapon %u: %sattack%s%s (%.1f m)", (unsigned)id, (unsigned)weapon,
                style ? "style " : "", hit ? ", hits me" : "", aim ? " while aiming" : "", d);
    if (hit)
        fake_damage(true, id, weapon);
}

void remote_melee_hold(uint16_t id, bool cutting, bool block)
{
    if (id < 1004 && Remotes[id].present)
        mc_samp_log("FAKE remote_melee_hold id %u:%s%s%s", (unsigned)id, cutting ? " cutting" : "",
                    block ? " block" : "", !cutting && !block ? " released" : "");
}

void remote_driver_driveby(uint16_t id, bool left, bool right, bool firing)
{
    if (id >= 1004)
        return;
    const uint8_t s = (uint8_t)((left ? 1 : 0) | (right ? 2 : 0) | (firing ? 4 : 0));
    const uint8_t old = FakeDriverDriveBy[id];
    if (s == old)
        return;
    FakeDriverDriveBy[id] = s;
    mc_samp_log("FAKE remote_driver_driveby id %u %s%s", (unsigned)id, left ? "left" : right ? "right" : "off",
                firing ? " + fire" : "");
    // das pertama ke sisi: peluru GTA palsu kena kita kalau dalam 30 m
    if ((left || right) && firing && !((old & 3) && (old & 4)) && Remotes[id].present && !P.dead)
    {
        const float d = distance_to_me(id);
        const uint8_t weapon = RemoteGuns[id].weapon >= 0 ? (uint8_t)RemoteGuns[id].weapon : 28;
        mc_samp_log("FAKE driver drive-by bullet from id %u (weapon %u, %.1f m)%s", (unsigned)id, (unsigned)weapon, d,
                    d < 30.0f ? ": hits me" : "");
        if (d < 30.0f)
            fake_damage(true, id, weapon);
    }
}

// ---- S9g senjata kenderaan udara pemain lain. Jambatan sebenar: FirePlaneGuns / FireUnguidedMissile / flare /
// FireHeatSeakingMissile GTA pada kenderaan dia. Palsu: log niat; senapang kali pertama kena kita (60 m) = rosak 38
// (FirePlaneGuns Hunter guna minigun) lalu fake_damage (pintu #38).
static uint8_t FakeAir[1004];  // bit 0 senapang ditembak, bit 1 sudah kena kita sekali

void remote_vehicle_fire(uint16_t id, uint16_t vehicle, const VehicleFire &f)
{
    if (id >= 1004)
        return;
    if (vehicle == 0xFFFF)
    {
        if (FakeAir[id] & 1)
            mc_samp_log("FAKE remote_vehicle_fire id %u: stopped", (unsigned)id);
        FakeAir[id] &= (uint8_t)~1;
        return;
    }
    if (f.guns != ((FakeAir[id] & 1) != 0))
    {
        mc_samp_log("FAKE remote_vehicle_fire id %u vehicle %u: guns %s", (unsigned)id, (unsigned)vehicle,
                    f.guns ? "on" : "off");
        FakeAir[id] = (uint8_t)((FakeAir[id] & ~1) | (f.guns ? 1 : 0));
        if (f.guns && !(FakeAir[id] & 2) && Remotes[id].present && !P.dead)
        {
            const float d = distance_to_me(id);
            mc_samp_log("FAKE vehicle guns of id %u (%.1f m)%s", (unsigned)id, d, d < 60.0f ? ": hit me" : "");
            if (d < 60.0f)
            {
                FakeAir[id] |= 2;
                fake_damage(true, id, 38);
            }
        }
    }
    if (f.rocket)
        mc_samp_log("FAKE remote_vehicle_fire id %u vehicle %u: rocket", (unsigned)id, (unsigned)vehicle);
    if (f.flare)
        mc_samp_log("FAKE remote_vehicle_fire id %u vehicle %u: flare", (unsigned)id, (unsigned)vehicle);
    if (f.missile)
        mc_samp_log("FAKE remote_vehicle_fire id %u vehicle %u: missile %s", (unsigned)id, (unsigned)vehicle,
                    f.locked ? "heat-seeking (locked)" : "unguided");
}

// ---- S9h turret pemain lain. Jambatan sebenar: arah turret ikut depan kamera dia (mod 18) dengan kadar GTA, meriam
// Rhino = letupan GTA (pencipta ped dia), air bomba / SWAT = CWaterCannons setiap frame. Palsu: log niat + bilangan
// perubahan aim (kadar aim 203 turret: setiap kitaran sync 200 pengirim).
struct FakeTurret
{
    uint16_t vehicle = 0xFFFF;
    bool water = false;
    float fx = 0.0f, fy = 0.0f, fz = 0.0f;
    int cam_mode = -1;
    unsigned aim_changes = 0;
};
static FakeTurret FakeTurrets[1004];

static int heading_of(float fx, float fy)  // konvensyen SA-MP: depan = (-sin h, cos h)
{
    int h = (int)std::lround(std::atan2(-fx, fy) * 180.0 / 3.14159265358979);
    return ((h % 360) + 360) % 360;
}

void remote_vehicle_turret(uint16_t id, uint16_t vehicle, const VehicleTurret &t)
{
    fake_numbers("remote_vehicle_turret", {}, {t.fx, t.fy, t.fz});
    if (id >= 1004)
        return;
    FakeTurret &f = FakeTurrets[id];
    if (vehicle == 0xFFFF)
    {
        if (f.vehicle != 0xFFFF)
            mc_samp_log("FAKE remote_vehicle_turret id %u: stopped", (unsigned)id);
        f = FakeTurret();
        return;
    }
    const int model = vehicle < 2000 ? (int)Vehicles[vehicle].model : 0;
    if (f.vehicle != vehicle)
    {
        f = FakeTurret();
        f.vehicle = vehicle;
        mc_samp_log("FAKE remote_vehicle_turret id %u vehicle %u model %d: started", (unsigned)id, (unsigned)vehicle,
                    model);
    }
    if (t.aim && (t.fx != f.fx || t.fy != f.fy || t.fz != f.fz))
    {
        f.fx = t.fx;
        f.fy = t.fy;
        f.fz = t.fz;
        ++f.aim_changes;
        if ((int)t.cam_mode != f.cam_mode)
        {
            f.cam_mode = t.cam_mode;
            mc_samp_log("FAKE remote_vehicle_turret id %u vehicle %u model %d: aim camera mode %u, heading %d",
                        (unsigned)id, (unsigned)vehicle, model, (unsigned)t.cam_mode, heading_of(t.fx, t.fy));
        }
        if (f.aim_changes == 20 || f.aim_changes == 100)
            mc_samp_log("FAKE remote_vehicle_turret id %u vehicle %u model %d: %u aim changes (heading %d)",
                        (unsigned)id, (unsigned)vehicle, model, f.aim_changes, heading_of(t.fx, t.fy));
    }
    if (t.shoot)
        mc_samp_log("FAKE remote_vehicle_turret id %u vehicle %u model %d: cannon shot (camera mode %u, heading %d)",
                    (unsigned)id, (unsigned)vehicle, model, (unsigned)t.cam_mode, heading_of(f.fx, f.fy));
    if (t.water != f.water)
    {
        f.water = t.water;
        mc_samp_log("FAKE remote_vehicle_turret id %u vehicle %u model %d: water %s (heading %d)", (unsigned)id,
                    (unsigned)vehicle, model, t.water ? "on" : "off", heading_of(f.fx, f.fy));
    }
}

// S9f: projektil + senjata kawasan pemain lain. Jambatan sebenar: task baling GTA + projektil dari tangan dia, satchel
// dia sahaja meletup (pintu #41), api / sembur GTA setiap frame. Palsu: log (letupan / api kena kita = pintu #38).
static bool FakeSpray[1004];

void remote_throw(uint16_t id, uint8_t weapon, bool held)
{
    if (id >= 1004)
        return;
    mc_samp_log("FAKE remote_throw id %u weapon %u: %s%s", (unsigned)id, (unsigned)weapon,
                held ? "arm up (throw task)" : "released, GTA projectile thrown",
                Remotes[id].present ? "" : " (not streamed)");
}

void remote_detonate(uint16_t id)
{
    if (id >= 1004)
        return;
    mc_samp_log("FAKE remote_detonate id %u: only his satchel charges explode%s", (unsigned)id,
                Remotes[id].present ? "" : " (not streamed)");
}

void remote_spray(uint16_t id, uint8_t weapon, bool on, bool has_point, float x, float y, float z)
{
    fake_numbers("remote_spray", {x, y, z}, {});
    (void)x;
    (void)y;
    (void)z;
    if (id >= 1004 || on == FakeSpray[id])
        return;  // dipanggil setiap sync semasa menyembur: log mula / henti sahaja
    FakeSpray[id] = on;
    mc_samp_log("FAKE remote_spray id %u weapon %u %s%s", (unsigned)id, (unsigned)weapon, on ? "on" : "off",
                on ? (has_point ? " to his aim point" : " straight ahead") : "");
}

// S9i: payung terjun + nitro pemain lain (jambatan sebenar: objek 3131 + animasi objek pada ped dia, nitro GTA kereta
// bila komponen nitro ada). Palsu: log.
void remote_parachute(uint16_t id, const char *anim)
{
    mc_samp_log("FAKE remote_parachute id %u: %s%s", (unsigned)id, anim ? anim : "?",
                id < 1004 && Remotes[id].present ? "" : " (not streamed)");
}

void remote_nitro(uint16_t id, uint16_t vehicle, bool pressed)
{
    if (!pressed)
        return;  // dipegang: log sekali setiap tekanan
    const bool nos = vehicle < 2000 && std::find(Vehicles[vehicle].components.begin(), Vehicles[vehicle].components.end(),
                                                 (uint16_t)1010) != Vehicles[vehicle].components.end();
    mc_samp_log("FAKE remote_nitro id %u vehicle %u: %s", (unsigned)id, (unsigned)vehicle,
                nos ? "nitro on (component 1010)" : "no nitro component");
}

// S9j: hidraulik pemain lain (jambatan sebenar: HydraulicControl GTA setiap frame lewat cabang STATUS_PHYSICS). Palsu:
// komponen 1087 = berhidraulik; log bila hon baru ditekan atau kayu berubah.
bool vehicle_hydraulics(uint16_t vehicle)
{
    return vehicle < 2000 && Vehicles[vehicle].exists &&
           std::find(Vehicles[vehicle].components.begin(), Vehicles[vehicle].components.end(), (uint16_t)1087) !=
               Vehicles[vehicle].components.end();
}

void remote_hydraulics(uint16_t id, uint16_t vehicle, bool toggle, int8_t lr, int8_t ud)
{
    static int8_t last_lr[1004], last_ud[1004];
    if (id >= 1004)
        return;
    if (toggle)
        mc_samp_log("FAKE remote_hydraulics id %u vehicle %u: up / down toggle", (unsigned)id, (unsigned)vehicle);
    if (lr != last_lr[id] || ud != last_ud[id])
        mc_samp_log("FAKE remote_hydraulics id %u vehicle %u: stick lr %d ud %d", (unsigned)id, (unsigned)vehicle,
                    (int)lr, (int)ud);
    last_lr[id] = lr;
    last_ud[id] = ud;
}

// S9k: tetapan server + carjack (jambatan sebenar: CHud area name, CEntryExit flags, global $709 skrip SA-MP,
// WARP_CHAR_FROM_CAR_TO_COORD). Palsu: log bila berubah; carjack = keluar kenderaan palsu serta-merta.
void zone_names(bool show)
{
    static int last = -1;
    if (last != (int)show)
        mc_samp_log("FAKE zone_names %s", show ? "on" : "off");
    last = show;
}

int disable_enter_exits()
{
    mc_samp_log("FAKE disable_enter_exits: all GTA entry / exit markers off");
    return 3;
}

bool stunt_bonus(bool enable)
{
    mc_samp_log("FAKE stunt_bonus %s", enable ? "on" : "off");
    return true;
}

bool local_jacked()
{
    if (InVehicle == 0xFFFF)
        return false;
    const uint16_t v = InVehicle;
    P.z = Vehicles[v].z + 1.0f;
    P.x = Vehicles[v].x;
    P.y = Vehicles[v].y;
    InVehicle = 0xFFFF;
    Seat = 0;
    ExitAt = 0.0;
    mc_samp_log("FAKE local_jacked: out of vehicle %u, 1 m above", (unsigned)v);
    return true;
}

// ---- S11a dunia + teks skrin palsu: jam palsu ikut nilai terakhir (tiada masa berjalan), log untuk CI
namespace
{
uint8_t FakeHour = 12, FakeMinute = 0;
bool FakeWidescreen = false;
}  // namespace

void world_time(uint8_t hour, uint8_t minute)
{
    FakeHour = hour;
    FakeMinute = minute;
    mc_samp_log("FAKE world_time %02u:%02u", (unsigned)hour, (unsigned)minute);
}

void world_time_now(uint8_t *hour, uint8_t *minute)
{
    *hour = FakeHour;
    *minute = FakeMinute;
}

void world_weather(uint8_t id, bool now)
{
    mc_samp_log("FAKE world_weather %u %s", (unsigned)id, now ? "now" : "gradually");
}

void widescreen(bool on)
{
    if (on != FakeWidescreen)
        mc_samp_log("FAKE widescreen %s", on ? "on" : "off");
    FakeWidescreen = on;
}

void game_text(const char *text, int32_t time_ms, int style)
{
    mc_samp_log("FAKE game_text style %d, %d ms: %s", style, (int)time_ms, text);
}

// ---- S11b TextDraw. Jambatan sebenar lukis setiap frame (CFont / CSprite2d, pintu 2D #2). Palsu: log susun atur skrin
// 1280 x 720 dari fungsi tulen teras textdraw_layout (sama dengan telefon) setiap kali dipapar / teks berubah.
void textdraw_changed(uint16_t index)
{
    static unsigned logs = 0;
    if (++logs > 200)
        return;
    const TextDraw *t = textdraw(index);
    if (!t)
    {
        mc_samp_log("FAKE textdraw %u hidden", (unsigned)index);
        return;
    }
    const TextDrawLayout l = textdraw_layout(*t, 1280.0f, 720.0f);
    if (t->style == 4 || t->style == 5)
        mc_samp_log("FAKE textdraw %u layout 1280x720: %s rect (%.1f, %.1f)-(%.1f, %.1f), text \"%s\"", (unsigned)index,
                    t->style == 4 ? "sprite" : "model preview", l.left, l.top, l.right, l.bottom, t->text.c_str());
    else
        mc_samp_log("FAKE textdraw %u layout 1280x720: font %u scale %.2f x %.2f at (%.1f, %.1f), wrap x %.1f, centre "
                    "size %.1f, orientation %d, text \"%s\"",
                    (unsigned)index, (unsigned)t->style, l.scale_x, l.scale_y, l.x, l.y, l.wrap_x, l.centre_size,
                    l.orientation, t->text.c_str());
    if (t->style == 5)
    {
        // S11d: pelan gambar model teras (pemetaan R5). Game palsu tiada maklumat model GTA: julat id SA (ped 0-311
        // tanpa 74 yang tiada dalam peds.ide); ujian S11d anggap model 18000+ tiada maklumat, tanda soal 18631 pun
        // (laluan "tiada gambar"). Telefon: SAMP.ide dimuat sejak S0, jadi 18631 ada (objek S12a guna maklumat sama).
        const int model = (int)(int16_t)t->model;
        const bool exists = model >= 0 && model < 18000 && model != 74;
        const PreviewPlan plan = textdraw_preview_plan(model, exists && model <= 311, exists, false);
        mc_samp_log("FAKE textdraw %u model preview plan: %s model %d%s%s, rotation (%.1f, %.1f, %.1f), zoom %.2f, "
                    "colours %d / %d",
                    (unsigned)index, preview_kind_name(plan.kind), plan.model, plan.why[0] ? ": " : "", plan.why,
                    t->rx, t->ry, t->rz, t->zoom, (int)t->color1, (int)t->color2);
    }
    if (t->selectable)
    {
        // S11c: kotak boleh pilih R5 (teras textdraw_hit_rect) pada skrin palsu yang sama
        const TextDrawHitRect r = textdraw_hit_rect(*t, 1280.0f, 720.0f);
        if (r.valid)
            mc_samp_log("FAKE textdraw %u selectable rect 1280x720: (%d, %d)-(%d, %d)", (unsigned)index, r.left, r.top,
                        r.right, r.bottom);
        else
            mc_samp_log("FAKE textdraw %u selectable rect 1280x720: none (empty text)", (unsigned)index);
    }
}

// S11c: skrin palsu 1280 x 720 (sama dengan log susun atur S11b)
void screen_size(float &w, float &h)
{
    w = 1280.0f;
    h = 720.0f;
}

// S11d: telefon lukis gambar model ke tekstur di sini (pintu #1); game palsu tiada RenderWare (pelan dilog dalam
// textdraw_changed)
void textdraw_render_previews()
{
}

// ---- S12a objek. Model: id 0..19999 ada maklumat kecuali ped 0..311 + kenderaan 400..611 (bukan objek) dan 19999
// (dibuat tiada untuk ujian model tak wujud); 18631 tanda soal ada. Kolam objek GTA palsu 3000 (macam R5).
namespace
{
bool FakeObjects[2000];
int FakeObjectCount;
// S12e: tekstur teks bahan dikongsi ikut kunci (macam cache material_gta.cpp): kunci -> slot (id x 16 + indeks) yang
// guna. Tiada slot lagi = tekstur dibuang (telefon: RwTextureDestroy).
std::map<uint64_t, std::set<uint32_t>> FakeTextUsers;
unsigned FakeTextImages;

void fake_text_release(uint32_t slot)
{
    for (auto it = FakeTextUsers.begin(); it != FakeTextUsers.end();)
    {
        it->second.erase(slot);
        if (it->second.empty())
            it = FakeTextUsers.erase(it);
        else
            ++it;
    }
}
// S12b: kedudukan + paksi objek palsu (surfing objek) dan sasaran lekat terakhir (log sekali setiap lekat)
struct FakeObjectPose
{
    float pos[3], right[3], forward[3], up[3];
    int attach_kind;
    uint16_t attach_to;
};
FakeObjectPose FakePoses[2000];

void fake_object_log(const char *what, uint16_t id, const ObjectPose &p)
{
    // sudut z dari paksi forward (GTA: forward = (-sin z, cos z) bila x = y = 0)
    // nilai sangat kecil (cos 90 dalam float) dicetak 0, bukan -0.00
    float heading = std::atan2(-p.forward[0], p.forward[1]) * 57.2957795f;
    if (heading < -0.05f)
        heading += 360.0f;
    if (std::fabs(heading) < 0.05f || heading > 359.95f)
        heading = 0.0f;
    const float up_z = std::fabs(p.up[2]) < 0.005f ? 0.0f : p.up[2];
    mc_samp_log("FAKE %s id %u pos %.2f %.2f %.2f, up z %.2f, heading %.1f", what, (unsigned)id, p.pos[0], p.pos[1],
                p.pos[2], up_z, heading);
}
}  // namespace

int object_model_kind(int32_t model)
{
    if (model < 0 || model >= 20000 || model == 19999)
        return 0;
    if (model <= 311 || (model >= 400 && model <= 611))
        return 2;
    return 1;
}

bool object_create(uint16_t id, int32_t model, const ObjectPose &pose)
{
    fake_numbers("object_create", {pose.pos[0], pose.pos[1], pose.pos[2]},
                 {pose.right[0], pose.right[1], pose.right[2], pose.forward[0], pose.forward[1], pose.forward[2], pose.up[0], pose.up[1], pose.up[2]});
    if (id >= 2000 || object_model_kind(model) != 1 || FakeObjectCount >= 3000)
        return false;
    if (!FakeObjects[id])
        FakeObjectCount++;
    FakeObjects[id] = true;
    FakePoses[id] = FakeObjectPose();
    memcpy(FakePoses[id].pos, pose.pos, sizeof(pose.pos));
    memcpy(FakePoses[id].right, pose.right, sizeof(pose.right));
    memcpy(FakePoses[id].forward, pose.forward, sizeof(pose.forward));
    memcpy(FakePoses[id].up, pose.up, sizeof(pose.up));
    char what[48];
    snprintf(what, sizeof(what), "object_create model %d", (int)model);
    fake_object_log(what, id, pose);
    return true;
}

void object_destroy(uint16_t id)
{
    if (id >= 2000 || !FakeObjects[id])
        return;
    FakeObjects[id] = false;
    FakeObjectCount--;
    for (uint32_t i = 0; i < 16; ++i)
        fake_text_release((uint32_t)id * 16 + i);
    mc_samp_log("FAKE object_destroy id %u (%d objects in the GTA pool)", (unsigned)id, FakeObjectCount);
}

// semasa MoveObject dipanggil setiap frame: tak dilog (telefon tetapkan matriks + laju); letak / henti / sampai dilog
void object_place(uint16_t id, const ObjectPose &pose, bool moving)
{
    fake_numbers("object_place", {pose.pos[0], pose.pos[1], pose.pos[2]},
                 {pose.right[0], pose.right[1], pose.right[2], pose.forward[0], pose.forward[1], pose.forward[2], pose.up[0], pose.up[1], pose.up[2]});
    if (id >= 2000 || !FakeObjects[id])
        return;
    memcpy(FakePoses[id].pos, pose.pos, sizeof(pose.pos));
    memcpy(FakePoses[id].right, pose.right, sizeof(pose.right));
    memcpy(FakePoses[id].forward, pose.forward, sizeof(pose.forward));
    memcpy(FakePoses[id].up, pose.up, sizeof(pose.up));
    if (!moving)
        fake_object_log("object_place", id, pose);
}

// S12d: telefon cari tekstur dalam pangkalan tekstur + tukar bahan masa objek dilukis (pintu #45). Palsu: log.
void object_material(uint16_t id, int index, int32_t model, const char *txd, const char *texture, uint32_t color)
{
    if (id >= 2000 || !FakeObjects[id])
        return;
    const bool keep = model < 0 || !texture || !texture[0] || !strcasecmp(texture, "none");
    fake_text_release((uint32_t)id * 16 + (uint32_t)index);  // telefon: slot bahan ditulis ganti (tekstur teks dilepas)
    if (model == 0)
        mc_samp_log("FAKE object_material id %u index %d: blank texture (invisible), colour 0x%08X", (unsigned)id, index,
                    (unsigned)color);
    else if (keep)
        mc_samp_log("FAKE object_material id %u index %d: texture kept, colour 0x%08X", (unsigned)id, index,
                    (unsigned)color);
    else
        mc_samp_log("FAKE object_material id %u index %d: texture \"%s\" (txd \"%s\", model %d), colour 0x%08X",
                    (unsigned)id, index, texture, txd ? txd : "", (int)model, (unsigned)color);
}

// S12f: telefon tukar jarak model sementara masa objek ni dilukis (pintu #47 / #48). Palsu: log sahaja.
void object_draw_distance(uint16_t id, float distance)
{
    fake_numbers("object_draw_distance", {}, {distance});
    if (id < 2000 && FakeObjects[id])
        mc_samp_log("FAKE object_draw_distance id %u: %.1f", (unsigned)id, (double)distance);
}

// S12f: telefon salin CObjectInfo objek ni dengan kamera tembus. Palsu: log sahaja.
void object_no_camera_collision(uint16_t id)
{
    if (id < 2000 && FakeObjects[id])
        mc_samp_log("FAKE object_no_camera_collision id %u: camera passes through", (unsigned)id);
}

// S12f: telefon sorok bangunan / dummy / objek peta dalam jejari. Palsu: tiada dunia, 0 entiti.
int building_remove(int32_t model, const float pos[3], float radius)
{
    fake_numbers("building_remove", {pos[0], pos[1], pos[2]}, {radius});
    mc_samp_log("FAKE building_remove model %d at (%.2f, %.2f, %.2f) radius %.2f: no world here, 0 hidden", (int)model,
                (double)pos[0], (double)pos[1], (double)pos[2], (double)radius);
    return 0;
}

void buildings_restore()
{
    mc_samp_log("FAKE buildings_restore: world entities and occluders shown again");
}

// S12e: telefon pasang tekstur teks yang dah ada (cache material_gta.cpp). Palsu: kunci yang masih ada pengguna.
bool object_material_text_reuse(uint16_t id, int index, uint64_t key)
{
    if (id >= 2000 || !FakeObjects[id] || index < 0 || index >= 16)
        return false;
    auto it = FakeTextUsers.find(key);
    if (it == FakeTextUsers.end())
        return false;
    const uint32_t slot = (uint32_t)id * 16 + (uint32_t)index;
    if (!it->second.count(slot))
    {
        fake_text_release(slot);
        FakeTextUsers[key].insert(slot);
    }
    mc_samp_log("FAKE object_material_text id %u index %d: shared texture (%u objects use it)", (unsigned)id, index,
                (unsigned)FakeTextUsers[key].size());
    return true;
}

// S12e: telefon cipta tekstur 8888 dari gambar teras. Palsu: kira piksel + simpan TGA bila MC_MATERIAL_IMAGES = folder
// (CI muat naik sebagai artifak untuk disemak dengan mata).
bool object_material_image(uint16_t id, int index, uint64_t key, int width, int height, const uint8_t *rgba)
{
    if (id >= 2000 || !FakeObjects[id] || index < 0 || index >= 16 || width <= 0 || height <= 0 || !rgba)
        return false;
    const uint32_t slot = (uint32_t)id * 16 + (uint32_t)index;
    fake_text_release(slot);
    FakeTextUsers[key].insert(slot);
    unsigned opaque = 0, visible = 0;
    for (int i = 0; i < width * height; ++i)
    {
        const uint8_t a = rgba[i * 4 + 3];
        visible += a > 0;
        opaque += a == 255;
    }
    FakeTextImages++;
    mc_samp_log("FAKE object_material_image id %u index %d: %dx%d texture, %u visible pixels (%u opaque)", (unsigned)id,
                index, width, height, visible, opaque);
    const char *folder = getenv("MC_MATERIAL_IMAGES");
    if (folder && folder[0])
    {
        char path[512];
        snprintf(path, sizeof(path), "%s/%03u_object%u_material%d.tga", folder, FakeTextImages, (unsigned)id, index);
        FILE *f = fopen(path, "wb");
        if (f)
        {
            // TGA tanpa mampatan 32 bit, asal atas kiri (bait 17 = 0x28): BGRA
            const uint8_t header[18] = {0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, (uint8_t)width, (uint8_t)(width >> 8),
                                        (uint8_t)height, (uint8_t)(height >> 8), 32, 0x28};
            fwrite(header, 1, sizeof(header), f);
            std::vector<uint8_t> row((size_t)width * 4);
            for (int y = 0; y < height; ++y)
            {
                const uint8_t *src = rgba + (size_t)y * width * 4;
                for (int x = 0; x < width; ++x)
                {
                    row[x * 4 + 0] = src[x * 4 + 2];
                    row[x * 4 + 1] = src[x * 4 + 1];
                    row[x * 4 + 2] = src[x * 4 + 0];
                    row[x * 4 + 3] = src[x * 4 + 3];
                }
                fwrite(row.data(), 1, row.size(), f);
            }
            fclose(f);
        }
    }
    return true;
}

// S12b: telefon lekat objek GTA ke kenderaan / objek / ped (GTA letak setiap frame). Palsu: sasaran mesti ada, log
// sekali setiap kali lekat bertukar.
void object_own_rotation(uint16_t id, const ObjectPose &pose)
{
    fake_numbers("object_own_rotation", {pose.pos[0], pose.pos[1], pose.pos[2]},
                 {pose.right[0], pose.right[1], pose.right[2], pose.forward[0], pose.forward[1], pose.forward[2], pose.up[0], pose.up[1], pose.up[2]});
    if (id < 2000 && FakeObjects[id])
        mc_samp_log("FAKE object_own_rotation id %u: forward (%.2f, %.2f, %.2f) kept", (unsigned)id, pose.forward[0],
                    pose.forward[1], pose.forward[2]);
}

bool object_attach(uint16_t id, int kind, uint16_t target, bool local_player, const float offset[3], const float rot[3])
{
    fake_numbers("object_attach", {}, {offset[0], offset[1], offset[2], rot[0], rot[1], rot[2]});
    if (id >= 2000 || !FakeObjects[id])
        return false;
    bool exists = false;
    if (kind == AttachVehicle)
        exists = target > 0 && target < 2000 && Vehicles[target].exists;
    else if (kind == AttachObject)
        exists = target < 2000 && target != id && FakeObjects[target];
    else if (kind == AttachPlayer)
        exists = true;  // pemain sendiri / pemain lain: ped palsu sentiasa ada
    if (!exists)
        return false;
    FakeObjectPose &f = FakePoses[id];
    if (f.attach_kind != kind || f.attach_to != target)
    {
        f.attach_kind = kind;
        f.attach_to = target;
        static const char *const names[] = {"nothing", "vehicle", "object", "player"};
        mc_samp_log("FAKE object_attach id %u to %s %u%s, offset %.2f %.2f %.2f, rot %.1f %.1f %.1f", (unsigned)id,
                    names[kind & 3], (unsigned)target, local_player ? " (local ped)" : "", offset[0], offset[1],
                    offset[2], rot[0], rot[1], rot[2]);
    }
    return true;
}

// ---- S13 pilih + edit objek. Kamera palsu (S16 fake_camera_view) pada skrin 1280 x 720, medan pandang mendatar 90
// darjah (fokus 640 piksel).
void camera_pose(CameraPose &c)
{
    c = CameraPose();
    fake_camera_view(c.pos, c.forward);
    const float *f = c.forward, flat = std::sqrt(f[0] * f[0] + f[1] * f[1]);
    c.right[0] = flat > 0.0f ? f[1] / flat : 1.0f;
    c.right[1] = flat > 0.0f ? -f[0] / flat : 0.0f;
    c.up[0] = c.right[1] * f[2];
    c.up[1] = -c.right[0] * f[2];
    c.up[2] = c.right[0] * f[1] - c.right[1] * f[0];
}

bool world_to_screen(const float world[3], float &x, float &y)
{
    CameraPose c;
    camera_pose(c);
    float side = 0.0f, up = 0.0f, depth = 0.0f;
    for (int i = 0; i < 3; ++i)
    {
        const float d = world[i] - c.pos[i];
        side += d * c.right[i];
        up += d * c.up[i];
        depth += d * c.forward[i];
    }
    if (depth < 1.0f)
        return false;
    x = 640.0f + side / depth * 640.0f;
    y = 360.0f - up / depth * 640.0f;
    return true;
}

bool object_pose(uint16_t id, ObjectPose &pose)
{
    if (id >= 2000 || !FakeObjects[id])
        return false;
    const FakeObjectPose &f = FakePoses[id];
    pose = ObjectPose();
    memcpy(pose.pos, f.pos, sizeof(pose.pos));
    memcpy(pose.right, f.right, sizeof(pose.right));
    memcpy(pose.forward, f.forward, sizeof(pose.forward));
    memcpy(pose.up, f.up, sizeof(pose.up));
    return true;
}

// setiap objek palsu = kubus 1 m
bool object_corners(uint16_t id, float corner[8][3])
{
    ObjectPose p;
    if (!object_pose(id, p))
        return false;
    for (int n = 0; n < 8; ++n)
        for (int i = 0; i < 3; ++i)
            corner[n][i] = p.pos[i] + (n & 1 ? 0.5f : -0.5f) * p.right[i] + (n & 2 ? 0.5f : -0.5f) * p.forward[i] +
                           (n & 4 ? 0.5f : -0.5f) * p.up[i];
    return true;
}

float model_radius(int32_t model)
{
    return object_model_kind(model) == 1 ? 0.866f : 0.0f;
}

// tulang palsu: kepala 0.7 m, tulang lain 0.3 m atas tengah ped; paksi right ke atas (sepanjang tulang, macam GTA)
bool local_bone(int gta_bone, BonePose &b)
{
    b = BonePose();
    b.pos[0] = P.x;
    b.pos[1] = P.y;
    b.pos[2] = P.z + (gta_bone == 5 ? 0.7f : 0.3f);
    b.axis[0][2] = 1.0f;
    b.axis[1][1] = 1.0f;
    b.axis[2][0] = -1.0f;
    return !P.dead;
}

// kolisi palsu: sfera 0.5 m; dinding 19353 dianggap tiada kolisi (laluan "kotak di skrin" teras)
uint16_t object_on_line(const float from[3], const float to[3])
{
    float d[3], n = 0.0f;
    for (int i = 0; i < 3; ++i)
    {
        d[i] = to[i] - from[i];
        n += d[i] * d[i];
    }
    n = std::sqrt(n);
    uint16_t best = 0xFFFF;
    float nearest = 1.0e9f;
    for (uint16_t id = 0; id < 2000; ++id)
    {
        mcsamp::ObjectState s;
        if (!FakeObjects[id] || !mcsamp::object_state(id, s) || s.model == 19353)
            continue;
        float along = 0.0f, away = 0.0f;
        for (int i = 0; i < 3; ++i)
            along += (FakePoses[id].pos[i] - from[i]) * d[i] / n;
        for (int i = 0; i < 3; ++i)
        {
            const float off = FakePoses[id].pos[i] - from[i] - d[i] / n * along;
            away += off * off;
        }
        if (along > 0.0f && along < n && away < 0.25f && along < nearest)
        {
            nearest = along;
            best = id;
        }
    }
    return best;
}

bool line_clear(const float *, const float *)
{
    return true;
}

void object_edit_controls(bool on)
{
    static bool last;
    if (on == last)
        return;
    last = on;
    mc_samp_log("FAKE object_edit_controls %d: GTA action buttons %s", on ? 1 : 0, on ? "hidden" : "back");
}

// S12b surfing objek palsu: objek di bawah ped (tengah objek dalam 2.5 m mendatar, 0.3-2.6 m di bawah)
uint16_t surf_object_under()
{
    for (int i = 0; i < 2000; ++i)
    {
        if (!FakeObjects[i])
            continue;
        const float dx = P.x - FakePoses[i].pos[0], dy = P.y - FakePoses[i].pos[1], dz = P.z - FakePoses[i].pos[2];
        if (dx * dx + dy * dy < 2.5f * 2.5f && dz > 0.3f && dz < 2.6f)
            return (uint16_t)i;
    }
    return 0xFFFF;
}

// ---- S12c objek tulang pemain: telefon cipta objek GTA + letak di tulang ped setiap frame (pintu #44). Palsu: log
// slot dari teras setiap kali berubah.
void player_object_changed(uint16_t player, int slot)
{
    std::vector<PlayerObjectRef> refs(player_objects_count());
    refs.resize(player_objects_list(refs.data(), refs.size()));
    for (const PlayerObjectRef &r : refs)
    {
        if (r.player != player || r.slot != slot)
            continue;
        const PlayerObject &o = *r.object;
        mc_samp_log("FAKE player_object player %u slot %d: model %d, GTA bone %d, offset %.2f %.2f %.2f, rot %.1f %.1f "
                    "%.1f, scale %.2f %.2f %.2f",
                    (unsigned)player, slot, (int)o.model, o.gta_bone, o.offset[0], o.offset[1], o.offset[2], o.rot[0],
                    o.rot[1], o.rot[2], o.scale[0], o.scale[1], o.scale[2]);
        return;
    }
    mc_samp_log("FAKE player_object player %u slot %d removed", (unsigned)player, slot);
}

// S11c: kesan mod pilih (telefon: HUD + kawalan GTA disorok), log bila bertukar
void textdraw_select_frame(bool selecting)
{
    static bool shown = false;
    if (selecting == shown)
        return;
    shown = selecting;
    mc_samp_log(selecting ? "FAKE textdraw select mode on: HUD + GTA controls hidden"
                          : "FAKE textdraw select mode off: HUD + GTA controls back");
}

// ---- S6c butang penumpang palsu: kiri butang kereta GTA, macam telefon 2532 x 1170
float vehicle_enter_distance(uint16_t id)
{
    if (id >= 2000 || !Vehicles[id].exists || Vehicles[id].health <= 0.0f)
        return -1.0f;
    const FakeVehicle &v = Vehicles[id];
    return std::sqrt((v.x - P.x) * (v.x - P.x) + (v.y - P.y) * (v.y - P.y) + (v.z - P.z) * (v.z - P.z));
}

bool vehicle_passenger_seats(uint16_t id, uint8_t &seats, uint8_t &free_seats)
{
    if (vehicle_enter_distance(id) < 0.0f)
        return false;
    seats = max_passengers(Vehicles[id].model);
    free_seats = 0;
    for (uint8_t seat = 1; seat <= seats; ++seat)
    {
        bool taken = InVehicle == id && Seat == seat;
        for (const FakeRemote &r : Remotes)
            if (r.present && r.vehicle == id && r.seat == seat)
                taken = true;
        free_seats += !taken;
    }
    return true;
}

bool passenger_button_place(float place[3])
{
    place[0] = 0.8250f;
    place[1] = 0.5491f;
    place[2] = 0.0319f;
    return true;
}

bool local_enter_as_passenger(uint16_t id)
{
    if (vehicle_enter_distance(id) < 0.0f || InVehicle != 0xFFFF || EnterTarget != 0xFFFF)
        return false;
    EnterTarget = id;
    EnterPassenger = true;
    EnterAt = seconds() + 1.5;
    mc_samp_log("FAKE local_enter_as_passenger id %u (task 1.5 s)", (unsigned)id);
    return true;
}

// ---- S7a keadaan kenderaan palsu: setiap arahan dilog (enjin / lampu / kebal bila berubah sahaja)
bool vehicle_exists(uint16_t id)
{
    return id < 2000 && Vehicles[id].exists;
}

bool vehicle_damage(uint16_t id, VehicleDamage &d)
{
    d = VehicleDamage();
    if (!vehicle_exists(id))
        return false;
    d = Vehicles[id].damage;
    return true;
}

void vehicle_set_damage(uint16_t id, const VehicleDamage &d, bool)
{
    if (!vehicle_exists(id))
        return;
    Vehicles[id].damage = d;
    mc_samp_log("FAKE vehicle_set_damage id %u panels %08X doors %08X lights %02X tyres %02X", (unsigned)id,
                (unsigned)d.panels, (unsigned)d.doors, (unsigned)d.lights, (unsigned)d.tyres);
}

void vehicle_lock(uint16_t id, bool locked)
{
    if (vehicle_exists(id))
        mc_samp_log("FAKE vehicle_lock id %u locked %d", (unsigned)id, locked ? 1 : 0);
}

void vehicle_door(uint16_t id, uint8_t door, bool open)
{
    if (vehicle_exists(id))
        mc_samp_log("FAKE vehicle_door id %u door %u open %d", (unsigned)id, (unsigned)door, open ? 1 : 0);
}

void vehicle_window(uint16_t id, uint8_t window, bool open)
{
    if (vehicle_exists(id))
        mc_samp_log("FAKE vehicle_window id %u window %u open %d", (unsigned)id, (unsigned)window, open ? 1 : 0);
}

void vehicle_alarm(uint16_t id, bool on)
{
    if (vehicle_exists(id))
        mc_samp_log("FAKE vehicle_alarm id %u on %d", (unsigned)id, on ? 1 : 0);
}

void vehicle_siren(uint16_t id, bool on)
{
    if (vehicle_exists(id))
        mc_samp_log("FAKE vehicle_siren id %u on %d", (unsigned)id, on ? 1 : 0);
}

void vehicle_objective(uint16_t id, bool on)
{
    if (vehicle_exists(id))
        mc_samp_log("FAKE vehicle_objective id %u on %d", (unsigned)id, on ? 1 : 0);
}

// macam jambatan GTA: manual = params sahaja; automatik = enjin belum ditetap hidup bila ada pemandu
void vehicle_engine_lights(uint16_t id, int8_t engine, int8_t lights, bool manual)
{
    if (!vehicle_exists(id) || Vehicles[id].health <= 0.0f)
        return;
    FakeVehicle &v = Vehicles[id];
    bool driver = InVehicle == id && Seat == 0;
    for (const FakeRemote &r : Remotes)
        if (r.present && r.vehicle == id && r.seat == 0)
            driver = true;
    int on, mode;
    if (manual)
    {
        on = engine == 1;
        mode = lights == 1 ? 1 : 0;
    }
    else
    {
        on = engine == 0 || engine == 1 ? engine : driver;
        mode = lights == 1 ? 1 : lights == 0 ? 0 : -1;
    }
    if (on == v.engine_on && mode == v.lights_mode)
        return;
    v.engine_on = on;
    v.lights_mode = mode;
    mc_samp_log("FAKE vehicle_engine_lights id %u engine %d lights %s%s", (unsigned)id, on,
                mode == 1 ? "on" : mode == 0 ? "off" : "game", manual ? " (manual)" : "");
}

void vehicle_proofs(uint16_t id, bool invulnerable)
{
    if (!vehicle_exists(id) || Vehicles[id].proofs == (invulnerable ? 1 : 0))
        return;
    Vehicles[id].proofs = invulnerable ? 1 : 0;
    mc_samp_log("FAKE vehicle_proofs id %u invulnerable %d", (unsigned)id, invulnerable ? 1 : 0);
}

int vehicle_dead(uint16_t id)
{
    if (!vehicle_exists(id))
        return 0;
    return Vehicles[id].health <= 0.0f ? 1 : Vehicles[id].z < -1.0f ? 2 : 0;  // laut: z 0
}

void vehicle_plate(uint16_t id, const char *text)
{
    if (vehicle_exists(id))
        mc_samp_log("FAKE vehicle_plate id %u \"%s\"", (unsigned)id, text ? text : "");
}

void vehicle_interior(uint16_t id, uint8_t interior)
{
    if (vehicle_exists(id))
        mc_samp_log("FAKE vehicle_interior id %u interior %u", (unsigned)id, (unsigned)interior);
}

void vehicle_ground(uint16_t id)  // dunia palsu tiada tanah yang belum dimuat
{
    (void)id;
}

// titik radar kenderaan kosong (audit S0-S14): jarak + penghuni ikut dunia palsu
bool vehicle_empty_near(uint16_t id)
{
    if (!vehicle_exists(id) || InVehicle == id || Vehicles[id].towed_by != 0xFFFF)
        return false;
    for (const FakeRemote &r : Remotes)
        if (r.present && r.vehicle == id)
            return false;
    const FakeVehicle &v = Vehicles[id];
    return (v.x - P.x) * (v.x - P.x) + (v.y - P.y) * (v.y - P.y) + (v.z - P.z) * (v.z - P.z) < 200.0f * 200.0f;
}

bool vehicle_dot(uint16_t id, bool on)
{
    if (!vehicle_exists(id))
        return false;
    mc_samp_log("FAKE vehicle_dot id %u %s", (unsigned)id, on ? "on" : "off");
    return true;
}

// ---- S7b sync 209 / 210, treler, perlanggaran palsu
bool vehicle_unoccupied(uint16_t id, UnoccupiedState &s)
{
    if (!vehicle_exists(id))
        return false;
    const FakeVehicle &v = Vehicles[id];
    s = UnoccupiedState();
    s.driver = fake_has_driver(id);
    s.towed = v.towed_by != 0xFFFF;
    s.tow_driven = s.towed && fake_has_driver(v.towed_by);
    s.moving = v.vx != 0.0f || v.vy != 0.0f || v.vz != 0.0f;
    s.distance = std::sqrt((v.x - P.x) * (v.x - P.x) + (v.y - P.y) * (v.y - P.y) + (v.z - P.z) * (v.z - P.z));
    const float h = v.angle * 3.14159265f / 180.0f;
    Unoccupied &d = s.d;
    d.rx = std::cos(h);  // kanan = hadapan (-sin h, cos h) dipusing -90 darjah
    d.ry = std::sin(h);
    d.rz = 0.0f;
    d.fx = -std::sin(h);
    d.fy = std::cos(h);
    d.fz = 0.0f;
    d.x = v.x;
    d.y = v.y;
    d.z = v.z;
    d.vx = v.vx;
    d.vy = v.vy;
    d.vz = v.vz;
    d.health = v.health;
    return true;
}

void vehicle_unoccupied_apply(uint16_t id, const Unoccupied &d)
{
    fake_numbers("vehicle_unoccupied_apply", {d.x, d.y, d.z},
                 {d.rx, d.ry, d.rz, d.fx, d.fy, d.fz, d.vx, d.vy, d.vz, d.tx, d.ty, d.tz, d.health});
    if (!vehicle_exists(id))
        return;
    FakeVehicle &v = Vehicles[id];
    v.x = d.x;
    v.y = d.y;
    v.z = d.z;
    v.vx = d.vx;
    v.vy = d.vy;
    v.vz = d.vz;
    v.coast_until = seconds() + 0.3;
    v.angle = std::atan2(-d.fx, d.fy) * 180.0f / 3.14159265f;
    if (++v.unoccupied_logs <= 3 || v.unoccupied_logs % 20 == 0)
        mc_samp_log("FAKE vehicle_unoccupied_apply id %u pos %.1f %.1f %.1f speed %.1f km/h angle %.0f", (unsigned)id,
                    d.x, d.y, d.z, std::sqrt(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz) * 180.0f, v.angle);
}

bool vehicle_settle(uint16_t id, float x, float y, float z, float)
{
    mc_samp_log("FAKE vehicle_settle id %u (%.2f, %.2f, %.2f)", (unsigned)id, x, y, z);
    return true;
}

float remote_distance(uint16_t player, float x, float y, float z)
{
    if (player >= 1004 || !Remotes[player].present)
        return -1.0f;
    const FakeRemote &r = Remotes[player];
    float px = r.x, py = r.y, pz = r.z;
    if (r.vehicle != 0xFFFF && Vehicles[r.vehicle].exists)
    {
        px = Vehicles[r.vehicle].x;
        py = Vehicles[r.vehicle].y;
        pz = Vehicles[r.vehicle].z;
    }
    return std::sqrt((px - x) * (px - x) + (py - y) * (py - y) + (pz - z) * (pz - z));
}

uint16_t vehicle_trailer(uint16_t cab)
{
    if (!vehicle_exists(cab))
        return 0xFFFF;
    const uint16_t t = Vehicles[cab].trailer;
    return t != 0xFFFF && Vehicles[t].exists && Vehicles[t].towed_by == cab ? t : 0xFFFF;
}

bool vehicle_attach_trailer(uint16_t cab, uint16_t trailer)
{
    if (!vehicle_exists(cab) || !vehicle_exists(trailer) || cab == trailer)
        return false;
    FakeVehicle &c = Vehicles[cab], &t = Vehicles[trailer];
    if (t.towed_by != 0xFFFF && t.towed_by != cab)
        Vehicles[t.towed_by].trailer = 0xFFFF;
    if (c.trailer != 0xFFFF && c.trailer != trailer)
        Vehicles[c.trailer].towed_by = 0xFFFF;
    c.trailer = trailer;
    t.towed_by = cab;
    // SetTowLink(..., true): treler dialih ke penyambung (10 m di belakang, sudut sama)
    const float h = c.angle * 3.14159265f / 180.0f;
    t.x = c.x + std::sin(h) * 10.0f;
    t.y = c.y - std::cos(h) * 10.0f;
    t.z = c.z;
    t.angle = c.angle;
    mc_samp_log("FAKE vehicle_attach_trailer cab %u trailer %u", (unsigned)cab, (unsigned)trailer);
    return true;
}

void vehicle_detach_trailer(uint16_t cab)
{
    if (!vehicle_exists(cab) || Vehicles[cab].trailer == 0xFFFF)
        return;
    const uint16_t t = Vehicles[cab].trailer;
    Vehicles[cab].trailer = 0xFFFF;
    if (Vehicles[t].towed_by == cab)
        Vehicles[t].towed_by = 0xFFFF;
    mc_samp_log("FAKE vehicle_detach_trailer cab %u trailer %u", (unsigned)cab, (unsigned)t);
}

bool vehicle_trailer_sync(uint16_t trailer, TrailerSync &d)
{
    if (!vehicle_exists(trailer))
        return false;
    const FakeVehicle &t = Vehicles[trailer];
    d = TrailerSync();
    const float h = t.angle * 3.14159265f / 180.0f;
    d.x = t.x;
    d.y = t.y;
    d.z = t.z;
    d.qw = std::cos(h / 2.0f);  // macam local_incar: pusing h pada paksi z
    d.qz = -std::sin(h / 2.0f);
    d.vx = t.vx;
    d.vy = t.vy;
    d.vz = t.vz;
    return true;
}

void vehicle_trailer_apply(uint16_t trailer, const TrailerSync &d)
{
    fake_numbers("vehicle_trailer_apply", {d.x, d.y, d.z},
                 {d.qw, d.qx, d.qy, d.qz, d.vx, d.vy, d.vz, d.tx, d.ty, d.tz});
    if (!vehicle_exists(trailer))
        return;
    FakeVehicle &t = Vehicles[trailer];
    t.x = d.x;
    t.y = d.y;
    t.z = d.z;
    t.vx = d.vx;
    t.vy = d.vy;
    t.vz = d.vz;
    t.coast_until = seconds() + 0.3;
    t.angle = -2.0f * std::atan2(d.qz, d.qw) * 180.0f / 3.14159265f;
    if (++t.trailer_logs <= 3 || t.trailer_logs % 20 == 0)
        mc_samp_log("FAKE vehicle_trailer_apply id %u pos %.1f %.1f %.1f speed %.1f km/h", (unsigned)trailer, d.x, d.y,
                    d.z, std::sqrt(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz) * 180.0f);
}

void vehicle_collisions(bool remote_off)
{
    static int last = 0;
    if (last == (remote_off ? 1 : 0))
        return;
    last = remote_off ? 1 : 0;
    mc_samp_log("FAKE vehicle_collisions remote off %d", last);
}

// ---- S8a mod kenderaan palsu (warna dilog bila berubah sahaja: teras tulis setiap frame)
bool vehicle_add_component(uint16_t id, uint16_t component)
{
    if (!vehicle_exists(id) || !fake_car_model(Vehicles[id].model))
        return false;
    FakeVehicle &v = Vehicles[id];
    const bool had = std::find(v.components.begin(), v.components.end(), component) != v.components.end();
    if (!had)
        v.components.push_back(component);
    mc_samp_log("FAKE vehicle_add_component id %u component %u%s", (unsigned)id, (unsigned)component,
                had ? " (already there)" : "");
    return true;
}

void vehicle_remove_component(uint16_t id, uint16_t component)
{
    if (!vehicle_exists(id) || !fake_car_model(Vehicles[id].model))
        return;
    std::vector<uint16_t> &c = Vehicles[id].components;
    const auto it = std::find(c.begin(), c.end(), component);
    const bool had = it != c.end();
    if (had)
        c.erase(it);
    mc_samp_log("FAKE vehicle_remove_component id %u component %u%s", (unsigned)id, (unsigned)component,
                had ? "" : " (was not there)");
}

void vehicle_paintjob(uint16_t id, uint8_t paintjob)
{
    if (!vehicle_exists(id) || !fake_car_model(Vehicles[id].model))
        return;
    Vehicles[id].paintjob = paintjob <= 2 ? paintjob : -1;
    mc_samp_log("FAKE vehicle_paintjob id %u paintjob %u", (unsigned)id, (unsigned)paintjob);
}

void vehicle_colours(uint16_t id, uint8_t c1, uint8_t c2)
{
    if (!vehicle_exists(id))
        return;
    FakeVehicle &v = Vehicles[id];
    if (v.c1 == c1 && v.c2 == c2)
        return;
    v.c1 = c1;
    v.c2 = c2;
    mc_samp_log("FAKE vehicle_colours id %u colors %u/%u", (unsigned)id, (unsigned)c1, (unsigned)c2);
}

bool vehicle_get_colours(uint16_t id, uint8_t &c1, uint8_t &c2)
{
    if (!vehicle_exists(id) || Vehicles[id].c1 < 0)
        return false;
    c1 = (uint8_t)Vehicles[id].c1;
    c2 = (uint8_t)Vehicles[id].c2;
    return true;
}

// Bengkel mod palsu: server mengeluarkan dia dari kereta di antara event masuk dan keluar
uint16_t mod_shop_process(bool frozen)
{
    if (ModshopStep < 1 || (InVehicle == ModshopCar && Seat == 0))
        return 0xFFFF;
    ModshopStep = -1;
    mc_samp_log("FAKE mod shop ended, controls %s", frozen ? "stay off (server)" : "on");
    return ModshopCar;
}

// ---- S8c surfing palsu (jambatan GTA: surf_gta.cpp)
bool local_surf_probe(SurfProbe &s)
{
    s = SurfProbe();
    if (P.dead || P.health <= 0.0f || InVehicle != 0xFFFF || EnterTarget != 0xFFFF)
        return false;
    s.standing = true;
    const int i = surf_vehicle_under();
    if (!i)
    {
        s.object = surf_object_under();  // S12b
        return true;
    }
    const FakeVehicle &v = Vehicles[i];
    s.vehicle = (uint16_t)i;
    s.has_driver = fake_has_driver((uint16_t)i);
    s.model = v.model;
    const float dx = P.x - v.x, dy = P.y - v.y, dz = P.z - v.z;
    s.distance = std::sqrt(dx * dx + dy * dy + dz * dz);
    return true;
}

bool local_surf_offset(uint16_t vehicle, float &x, float &y, float &z)
{
    if (vehicle >= 2000 && vehicle < 4000)
    {
        // S12b objek: offset = paksi objek songsang x (ped - objek)
        const uint16_t o = (uint16_t)(vehicle - 2000);
        if (!FakeObjects[o] || InVehicle != 0xFFFF)
            return false;
        const FakeObjectPose &f = FakePoses[o];
        const float d[3] = {P.x - f.pos[0], P.y - f.pos[1], P.z - f.pos[2]};
        x = d[0] * f.right[0] + d[1] * f.right[1] + d[2] * f.right[2];
        y = d[0] * f.forward[0] + d[1] * f.forward[1] + d[2] * f.forward[2];
        z = d[0] * f.up[0] + d[1] * f.up[1] + d[2] * f.up[2];
        return true;
    }
    if (vehicle == 0 || vehicle >= 2000 || !Vehicles[vehicle].exists || InVehicle != 0xFFFF)
        return false;
    const FakeVehicle &v = Vehicles[vehicle];
    const float h = v.angle * 3.14159265f / 180.0f, dx = P.x - v.x, dy = P.y - v.y;
    x = std::cos(h) * dx + std::sin(h) * dy;
    y = -std::sin(h) * dx + std::cos(h) * dy;
    z = P.z - v.z;
    return true;
}

bool local_surf_lock(uint16_t vehicle, float x, float y, float z)
{
    fake_numbers("local_surf_lock", {}, {x, y, z});
    if (vehicle >= 2000 && vehicle < 4000)
    {
        // S12b objek: ped = objek + paksi x offset (telefon: matriks objek x offset)
        const uint16_t o = (uint16_t)(vehicle - 2000);
        if (!FakeObjects[o] || InVehicle != 0xFFFF || EnterTarget != 0xFFFF)
            return false;
        const FakeObjectPose &f = FakePoses[o];
        // langkah setiap frame kecil (papan 1.5 m/s): log bila ped dah dibawa 0.5 m dari mula kunci (3 kali sahaja)
        static unsigned object_locks;
        static float start_x, start_y;
        static uint16_t start_object = 0xFFFF;
        if (start_object != o)
        {
            start_object = o;
            start_x = P.x;
            start_y = P.y;
        }
        P.x = f.pos[0] + f.right[0] * x + f.forward[0] * y + f.up[0] * z;
        P.y = f.pos[1] + f.right[1] * x + f.forward[1] * y + f.up[1] * z;
        P.z = f.pos[2] + f.right[2] * x + f.forward[2] * y + f.up[2] * z;
        const float mx = P.x - start_x, my = P.y - start_y;
        if (mx * mx + my * my > 0.25f && object_locks < 3)
        {
            ++object_locks;
            start_object = 0xFFFF;
            mc_samp_log("FAKE surf_lock object %u: ped moved with it to %.1f %.1f %.1f", (unsigned)o, P.x, P.y, P.z);
        }
        return true;
    }
    if (vehicle == 0 || vehicle >= 2000 || !Vehicles[vehicle].exists || InVehicle != 0xFFFF || EnterTarget != 0xFFFF)
        return false;
    const FakeVehicle &v = Vehicles[vehicle];
    const float ox = P.x, oy = P.y;
    surf_world(v, x, y, z, P.x, P.y, P.z);
    static unsigned locks;
    const float mx = P.x - ox, my = P.y - oy;
    if (mx * mx + my * my > 0.0001f && ++locks <= 3)
        mc_samp_log("FAKE surf_lock vehicle %u: ped moved with it to %.1f %.1f %.1f", (unsigned)vehicle, P.x, P.y, P.z);
    return true;
}

// ---- S8e keretapi palsu: gerabak ke-n lokomotif (15 m setiap gerabak di belakang), kamera, keluar lompat 2.5 m
bool train_carriage(uint16_t ahead, uint16_t carriage)
{
    if (ahead >= 2000 || carriage == 0 || carriage >= 2000 || !Vehicles[ahead].exists || !Vehicles[ahead].train)
        return false;
    const uint16_t engine = Vehicles[ahead].engine ? ahead : Vehicles[ahead].train_engine;
    if (engine >= 2000 || !Vehicles[engine].exists)
        return false;
    const FakeVehicle &e = Vehicles[engine];
    const uint8_t index = (uint8_t)(Vehicles[ahead].engine ? 1 : Vehicles[ahead].train_index + 1);
    if (index > e.carriages)
        return false;
    FakeVehicle c = FakeVehicle();
    c.exists = c.train = true;
    c.model = e.model == 537 ? 569 : 570;
    c.train_engine = engine;
    c.train_index = index;
    const float h = e.angle * 3.14159265f / 180.0f;
    c.x = e.x + std::sin(h) * 15.0f * index;
    c.y = e.y - std::cos(h) * 15.0f * index;
    c.z = e.z;
    c.angle = e.angle;
    Vehicles[carriage] = c;
    mc_samp_log("FAKE train_carriage %u behind %u: carriage %u of train %u (model %d)", (unsigned)carriage,
                (unsigned)ahead, (unsigned)index, (unsigned)engine, (int)c.model);
    return true;
}

void train_camera(uint16_t id)
{
    mc_samp_log("FAKE train_camera vehicle %u (behind the train)", (unsigned)id);
}

bool local_train_exit()
{
    if (InVehicle == 0xFFFF || !Vehicles[InVehicle].train)
        return false;
    const FakeVehicle &v = Vehicles[InVehicle];
    const uint16_t was = InVehicle;
    leave_vehicle();
    P.x = v.x + 2.5f;
    P.y = v.y + 2.5f;
    P.z = v.z;
    mc_samp_log("FAKE train exit: out of vehicle %u, warped to %.1f %.1f (2.5 m)", (unsigned)was, P.x, P.y);
    return true;
}

// ---- S14a pickup palsu: kelakuan CPickups GTA 2.10 yang teras bergantung padanya. 620 slot, nombor = slot | kiraan guna
// << 16. Sentuhan disemak setiap 6 frame: berjalan kaki, mendatar^2 < 1.8, beza tinggi < 2; jenis 14 = kenderaan yang
// dipandu dalam 3 m. Hati 1240 / Desert Eagle 348 diberi oleh GTA (jenis 2 / 15 hilang 30 s, jenis sekali dibuang GTA).
namespace
{
struct FakePickup
{
    int type = 0;  // 0 = slot kosong
    int32_t model = 0;
    float pos[3] = {};
    uint32_t uses = 0;
    double off_until = 0.0;
};
FakePickup FakePickups[620];
int FakeCollected = -1;

int pickup_handle(int slot)
{
    return (int)((uint32_t)slot | (FakePickups[slot].uses << 16));
}

bool fake_pickup_gives(int32_t model)  // false = GTA tak ambil sekarang (nyawa penuh, senjata lain dalam slot)
{
    if (model == 1240)
    {
        if (P.health > 99.8f)
            return false;
        health(100.0f);
    }
    if (model == 348)
    {
        const FakeSlot &s = Slots[slot_of(24)];
        if (s.type != 0 && s.type != 24)
            return false;
        give_weapon(24, 10);  // AmmoForWeapon_OnStreet
    }
    return true;
}

void pickups_tick()
{
    static int frame;
    if (P.dead || ++frame % 6)
        return;
    const bool driving = InVehicle != 0xFFFF;
    for (int i = 0; i < 620; ++i)
    {
        FakePickup &k = FakePickups[i];
        const bool vehicle_only = k.type == 14;
        if (!k.type || vehicle_only != driving || seconds() < k.off_until)
            continue;
        const float dx = P.x - k.pos[0], dy = P.y - k.pos[1];
        if (std::fabs(P.z - k.pos[2]) >= 2.0f || dx * dx + dy * dy >= (vehicle_only ? 9.0f : 1.8f))
            continue;
        const int handle = pickup_handle(i);
        if (vehicle_only)
        {
            FakeCollected = handle;
            k.type = 0;
            mc_samp_log("FAKE pickup model %d taken by vehicle %u, removed by GTA", (int)k.model, (unsigned)InVehicle);
            continue;
        }
        pickup_touched(handle);
        const int type = k.type;
        const bool street = type == 2 || type == 15;
        if ((!street && type != 3 && type != 4 && type != 5 && type != 22) || !fake_pickup_gives(k.model))
            continue;
        if (street)
            k.off_until = seconds() + 30.0;
        else
            k.type = 0;
        mc_samp_log("FAKE pickup model %d type %d taken by GTA, %s", (int)k.model, type, street ? "back in 30 s" : "gone");
    }
}
}  // namespace

int pickup_create(int32_t model, int32_t type, const float pos[3])
{
    fake_numbers("pickup_create", {pos[0], pos[1], pos[2]}, {});
    for (int i = 0; i < 620; ++i)
    {
        FakePickup &k = FakePickups[i];
        if (k.type)
            continue;
        k.type = (int)(uint8_t)type;
        k.model = model;
        memcpy(k.pos, pos, sizeof(k.pos));
        k.uses = k.uses % 0xFFFE + 1;
        k.off_until = 0.0;
        return pickup_handle(i);
    }
    return -1;
}

void pickup_destroy(int handle)
{
    const int slot = handle & 0xFFFF;
    if (slot < 620 && pickup_handle(slot) == handle)
        FakePickups[slot].type = 0;
}

bool pickup_collected(int handle)
{
    const bool yes = FakeCollected == handle;
    if (yes)
        FakeCollected = -1;
    return yes;
}

// ---- S14b + S14c checkpoint, radar, peta palsu
namespace
{
float CylinderAt[4];
int CylinderFrames;  // 0 = tiada silinder
int RadarUsed;

void cylinder_tick()
{
    if (CylinderFrames && --CylinderFrames == 0)
        mc_samp_log("FAKE checkpoint cylinder gone");
}
}  // namespace

void checkpoint_draw(const float pos[3], float size)
{
    fake_numbers("checkpoint_draw", {pos[0], pos[1], pos[2]}, {size});
    const float now[4] = {pos[0], pos[1], pos[2], size};
    if (!CylinderFrames || memcmp(now, CylinderAt, sizeof(now)))
        mc_samp_log("FAKE checkpoint cylinder at %.2f %.2f %.2f, radius %.2f", pos[0], pos[1], pos[2], size);
    memcpy(CylinderAt, now, sizeof(now));
    CylinderFrames = 2;
}

int race_checkpoint_create(int type, const float pos[3], const float next[3], float size)
{
    fake_numbers("race_checkpoint_create", {pos[0], pos[1], pos[2], next[0], next[1], next[2]}, {size});
    static int handle;
    ++handle;
    mc_samp_log("FAKE race checkpoint %d created: type %d at %.2f %.2f %.2f, next %.2f %.2f %.2f, size %.2f", handle, type,
                pos[0], pos[1], pos[2], next[0], next[1], next[2], size);
    return handle;
}

void race_checkpoint_destroy(int handle)
{
    mc_samp_log("FAKE race checkpoint %d removed", handle);
}

int radar_icon_create(const float pos[3], int sprite, uint32_t rgba, int scale, bool short_range, bool contact)
{
    fake_numbers("radar_icon_create", {pos[0], pos[1], pos[2]}, {});
    static int handle;
    if (RadarUsed >= 250)
        return -1;
    ++RadarUsed;
    ++handle;
    if (sprite == 0)
        mc_samp_log("FAKE radar icon %d: square %08X scale %d at %.2f %.2f %.2f%s%s", handle, (unsigned)rgba, scale, pos[0],
                    pos[1], pos[2], short_range ? ", short range" : "", contact ? ", red cylinder" : "");
    else
        mc_samp_log("FAKE radar icon %d: sprite %d at %.2f %.2f %.2f%s%s", handle, sprite, pos[0], pos[1], pos[2],
                    short_range ? ", short range" : "", contact ? ", red cylinder" : "");
    return handle;
}

void radar_icon_destroy(int icon)
{
    --RadarUsed;
    mc_samp_log("FAKE radar icon %d removed", icon);
}

float ground_height(float x, float y)
{
    const float dx = P.x - x, dy = P.y - y;
    return dx * dx + dy * dy < 300.0f * 300.0f ? 13.5f : 20.0f;  // 20 = kolisi di situ belum dimuat (GTA)
}

// ---- S15b label 3D palsu: kepala 0.7 m atas tengah ped, dinding 19353 (3.5 m) menghalang pandangan
bool remote_head(uint16_t id, float pos[3])
{
    if (id >= 1004 || !Remotes[id].present)
        return false;
    const FakeRemote &r = Remotes[id];
    const bool seated = r.vehicle != 0xFFFF && Vehicles[r.vehicle].exists;
    pos[0] = seated ? Vehicles[r.vehicle].x : r.x;
    pos[1] = seated ? Vehicles[r.vehicle].y : r.y;
    pos[2] = (seated ? Vehicles[r.vehicle].z : r.z) + 0.7f;
    return true;
}

bool voice_player(uint16_t id, float pos[3])  // M4
{
    if (!remote_head(id, pos))
        return false;
    pos[2] -= 0.7f;
    return true;
}

bool vehicle_point(uint16_t id, const float offset[3], float pos[3])
{
    if (id >= 2000 || !Vehicles[id].exists)
        return false;
    surf_world(Vehicles[id], offset[0], offset[1], offset[2], pos[0], pos[1], pos[2]);
    return true;
}

bool sight_clear(const float from[3], const float to[3])
{
    fake_numbers("sight_clear", {from[0], from[1], from[2], to[0], to[1], to[2]}, {});
    float d[3], n2 = 0.0f;
    for (int i = 0; i < 3; ++i)
    {
        d[i] = to[i] - from[i];
        n2 += d[i] * d[i];
    }
    for (uint16_t id = 0; id < 2000; ++id)
    {
        mcsamp::ObjectState s;
        if (!FakeObjects[id] || !mcsamp::object_state(id, s) || s.model != 19353)
            continue;
        float along = 0.0f, away = 0.0f;
        for (int i = 0; i < 3; ++i)
            along += n2 > 0.0f ? (FakePoses[id].pos[i] - from[i]) * d[i] / n2 : 0.0f;
        for (int i = 0; i < 3; ++i)
        {
            const float off = FakePoses[id].pos[i] - from[i] - d[i] * along;
            away += off * off;
        }
        if (along > 0.0f && along < 1.0f && away < 1.7f * 1.7f)
            return false;
    }
    return true;
}

// ---- S16c sasaran kamera palsu: jejari sfera kenderaan 2.5 m, ped 1 m, objek 0.87 m (kubus 1 m); kolisi objek = sfera
// 0.5 m; dinding 19353 menghalang garis (jejari 1.7 m), objek lain tidak
bool camera_ray(CameraRay &r)
{
    CameraPose c;
    camera_pose(c);
    std::copy(c.pos, c.pos + 3, r.source);
    std::copy(c.pos, c.pos + 3, r.pos);
    std::copy(c.forward, c.forward + 3, r.front);
    return true;
}

void line_end(const float from[3], const float to[3], bool, bool objects, float end[3])
{
    fake_numbers("line_end", {from[0], from[1], from[2], to[0], to[1], to[2]}, {});
    float d[3], n2 = 0.0f, best = 1.0f;
    for (int i = 0; i < 3; ++i)
    {
        d[i] = to[i] - from[i];
        n2 += d[i] * d[i];
    }
    for (uint16_t id = 0; objects && id < 2000; ++id)
    {
        mcsamp::ObjectState s;
        if (!FakeObjects[id] || !mcsamp::object_state(id, s) || s.model != 19353)
            continue;
        float along = 0.0f, away = 0.0f;
        for (int i = 0; i < 3; ++i)
            along += n2 > 0.0f ? (FakePoses[id].pos[i] - from[i]) * d[i] / n2 : 0.0f;
        for (int i = 0; i < 3; ++i)
        {
            const float off = FakePoses[id].pos[i] - from[i] - d[i] * along;
            away += off * off;
        }
        if (along > 0.0f && along < best && away < 1.7f * 1.7f)
            best = along;
    }
    for (int i = 0; i < 3; ++i)
        end[i] = from[i] + d[i] * best;
}

bool camera_body(CameraBody kind, uint16_t id, BodyBounds &b)
{
    if (kind == CameraBody::Object)
    {
        if (id >= 2000 || !FakeObjects[id])
            return false;
        std::copy(FakePoses[id].pos, FakePoses[id].pos + 3, b.pos);
        b.radius = 0.866f;
    }
    else if (kind == CameraBody::Vehicle)
    {
        if (id >= 2000 || !Vehicles[id].exists)
            return false;
        b.pos[0] = Vehicles[id].x;
        b.pos[1] = Vehicles[id].y;
        b.pos[2] = Vehicles[id].z;
        b.radius = 2.5f;
    }
    else if (kind == CameraBody::Actor)
    {
        if (!fake_actor_at(id, b.pos))
            return false;
        b.radius = 1.0f;
    }
    else
    {
        if (id >= 1004 || !Remotes[id].present || Remotes[id].vehicle != 0xFFFF)
            return false;
        b.pos[0] = Remotes[id].x;
        b.pos[1] = Remotes[id].y;
        b.pos[2] = Remotes[id].z;
        b.radius = 1.0f;
    }
    std::copy(b.pos, b.pos + 3, b.centre);
    float x, y;
    b.visible = world_to_screen(b.pos, x, y) && x > -200.0f && x < 1480.0f && y > -200.0f && y < 920.0f;
    return true;
}

// ---- S19b arahan client
bool vehicle_info(uint16_t id, VehicleInfo &v)
{
    if (id >= 2000 || !Vehicles[id].exists)
        return false;
    v.pos[0] = Vehicles[id].x;
    v.pos[1] = Vehicles[id].y;
    v.pos[2] = Vehicles[id].z;
    v.health = Vehicles[id].health;
    v.passenger_seats = max_passengers(Vehicles[id].model);
    v.subtype = 1;
    return true;
}

bool camera_body_pose(CameraBody kind, uint16_t id, ObjectPose &pose)
{
    BodyBounds b;
    if (!camera_body(kind, id, b))
        return false;
    pose = ObjectPose();
    std::copy(b.pos, b.pos + 3, pose.pos);
    pose.right[0] = pose.forward[1] = pose.up[2] = 1.0f;
    return true;
}

uint32_t streaming_memory()
{
    return 512u * 1024u * 1024u;
}

MemoryUse memory_use()
{
    MemoryUse m;
    m.models = 214;
    m.models_limit = 512;
    m.game = 912;
    return m;
}

// S19d "hitobj:<model>": peluru kita kena objek server pertama dengan model tu, 0.2 m atas pusatnya
void fake_object_shot(int32_t model)
{
    for (uint16_t id = 1; id < 2000; ++id)
    {
        mcsamp::ObjectState s;
        if (!FakeObjects[id] || !mcsamp::object_state(id, s) || s.model != model)
            continue;
        Bullet b;
        b.type = 3;
        b.id = id;
        b.weapon = Armed ? Armed : 24;
        b.origin[0] = P.x;
        b.origin[1] = P.y;
        b.origin[2] = P.z + 0.6f;
        std::copy(FakePoses[id].pos, FakePoses[id].pos + 3, b.hit);
        b.hit[2] += 0.2f;
        b.offset[2] = 0.2f;
        mc_samp_log("FAKE shot hits object %u (model %d, weapon %u)", (unsigned)id, (int)model, (unsigned)b.weapon);
        mcsamp::combat_local_bullet(b);
        return;
    }
    mc_samp_log("FAKE shot at object model %d: no such object here", (int)model);
}

int object_line_cast(uint16_t id, const float from[3], const float to[3], float radius)
{
    fake_numbers("object_line_cast", {from[0], from[1], from[2], to[0], to[1], to[2]}, {radius});
    if (id >= 2000 || !FakeObjects[id])
        return -1;
    return mcsamp::camera_target_hit(from, to, FakePoses[id].pos, 0.5f + radius) ? 1 : 0;
}

// ---- S15c sempadan dunia palsu: ped yang pegun di luar melompat dulu (laju kecil), lepas tu bergerak ikut laju teras
namespace
{
float BoundsSpeed[3];
double BoundsPushAt;
}  // namespace

bool local_bounds_body(BoundsBody &b)
{
    if (P.dead || (InVehicle != 0xFFFF && Seat != 0))
        return false;
    b = BoundsBody();
    b.vehicle = InVehicle != 0xFFFF;
    b.pos[0] = P.x;
    b.pos[1] = P.y;
    b.pos[2] = P.z;
    if (b.vehicle)
    {
        b.speed[0] = Vehicles[InVehicle].vx;
        b.speed[1] = Vehicles[InVehicle].vy;
        b.speed[2] = Vehicles[InVehicle].vz;
    }
    else if (seconds() - BoundsPushAt < 0.5)
        std::copy(BoundsSpeed, BoundsSpeed + 3, b.speed);
    return true;
}

void local_bounds_push(const float speed[3])
{
    fake_numbers("local_bounds_push", {}, {speed[0], speed[1], speed[2]});
    const double now = seconds();
    const float frames = now - BoundsPushAt < 0.5 ? (float)(now - BoundsPushAt) * 50.0f : 0.0f;
    if (now - BoundsPushAt >= 0.5)
        mc_samp_log("FAKE bounds push of the %s at %.1f %.1f", InVehicle != 0xFFFF ? "vehicle" : "player", P.x, P.y);
    BoundsPushAt = now;
    if (InVehicle != 0xFFFF)
    {
        FakeVehicle &v = Vehicles[InVehicle];
        v.vx = speed[0];
        v.vy = speed[1];
        v.x += speed[0] * frames;
        v.y += speed[1] * frames;
        return;
    }
    if (Armed != 0)
        armed_weapon(0);
    std::copy(speed, speed + 3, BoundsSpeed);
    if (speed[0] == 0.0f && speed[1] == 0.0f)
        BoundsSpeed[0] = BoundsSpeed[1] = 0.02f;
    P.x += speed[0] * frames;
    P.y += speed[1] * frames;
}

void process()
{
    pickups_tick();
    cylinder_tick();
    // S5c: tembakan palsu semasa "fire": peluru senjata di tangan turun (server nampak lewat paket 204)
    if (aiming_now() && FireToo && seconds() >= NextShot)
    {
        NextShot = seconds() + 0.25;
        const int slot = slot_of(Armed);
        if (slot >= 0 && Slots[slot].ammo > 0)
            Slots[slot].ammo--;
    }
    if (P.dead && seconds() - P.death_time >= 3.0)
    {
        P.dead = false;
        P.health = 100.0f;
        mc_samp_log("FAKE respawn (GTA death flow simulated 3 s)");
    }
    if (!P.dead && P.pending_skin >= 0)
    {
        P.skin = P.pending_skin;
        P.pending_skin = -1;
        mc_samp_log("FAKE skin %d (deferred skin applied)", P.skin);
    }
}
}  // namespace game
}  // namespace mcsamp

// S3: arg "walk" samp_test
void fake_walk(bool on)
{
    Walk = on;
}

// S5b: pencetus samp_test "on:<teks>=stick" / "=attack"
void fake_stick_up(double duration)
{
    StickUntil = seconds() + duration;
}

void fake_attack()
{
    AttackPress = true;
}

void fake_press(char key)
{
    if (key == 'f')
    {
        PadPress.stop = true;
        FootKeys = 16;  // KEY_SECONDARY_ATTACK dalam sync selagi ditekan
        FootKeysUntil = seconds() + 0.2;
    }
    PadPress.passenger |= key == 'g';
    PadPress.drive_by |= key == 'h';
    MenuPress.move += (key == 'd') - (key == 'u');
    MenuPress.pick |= key == 'p';
    MenuPress.exit |= key == 'x';
}

// Pencetus samp_test "footkeys:<kekunci>:<saat>"
void fake_footkeys(const char *spec)
{
    unsigned keys = 0;
    float duration = 0.0f;
    if (std::sscanf(spec, "%u:%f", &keys, &duration) != 2)
        return;
    FootKeys = (uint16_t)keys;
    FootKeysUntil = seconds() + duration;
    mc_samp_log("FAKE foot keys %u for %.1f s", keys, duration);
}

// S9d: pencetus samp_test "swing": butang tumbuk 0.4 s (KEY_FIRE dalam sync 207); tumbukan GTA palsu kena pemain lain
// pertama dalam strim yang dekat (5 m) = GiveDamage lewat pintu #38 palsu
void fake_swing()
{
    SwingUntil = seconds() + 0.4;
    for (uint16_t i = 0; i < 1004; ++i)
        if (Remotes[i].present)
        {
            const float d = mcsamp::game::distance_to_me(i);
            mc_samp_log("FAKE swing weapon %u at remote player %u (%.1f m)%s", (unsigned)Armed, (unsigned)i, d,
                        d < 5.0f ? ": hits" : "");
            if (d < 5.0f)
                mcsamp::game::fake_damage(false, i, Armed);
            return;
        }
    mc_samp_log("FAKE swing weapon %u: no remote player streamed", (unsigned)Armed);
}

// S9d: pencetus "driveby:left" / "driveby:right": pemandu tembak ke sisi 2 s (KEY_LOOK_* + KEY_FIRE dalam sync 200);
// peluru GTA palsu kena pemain lain pertama dalam strim (30 m) = GiveDamage
void fake_driver_driveby(bool left)
{
    if (InVehicle == 0xFFFF || Seat != 0)
    {
        mc_samp_log("FAKE driver drive-by: not driving");
        return;
    }
    DriveByUntil = seconds() + 2.0;
    DriveByLeft = left;
    mc_samp_log("FAKE driver drive-by %s (vehicle %u, weapon %u)", left ? "left" : "right",
                (unsigned)InVehicle, (unsigned)Armed);
    for (uint16_t i = 0; i < 1004; ++i)
        if (Remotes[i].present)
        {
            const float d = mcsamp::game::distance_to_me(i);
            mc_samp_log("FAKE driver drive-by bullet at remote player %u (%.1f m)%s", (unsigned)i, d,
                        d < 30.0f ? ": hits" : "");
            if (d < 30.0f)
                mcsamp::game::fake_damage(false, i, Armed);
            return;
        }
}

// S6a: pencetus samp_test "enter" / "exit" / "drive"
void fake_vehicle_action(const char *action)
{
    if (!strcmp(action, "enter"))
    {
        int best = -1;
        float best_d = 1e9f;
        for (int i = 1; i < 2000; ++i)
        {
            const FakeVehicle &v = Vehicles[i];
            if (!v.exists)
                continue;
            const float d = (v.x - P.x) * (v.x - P.x) + (v.y - P.y) * (v.y - P.y);
            if (d < best_d)
            {
                best_d = d;
                best = i;
            }
        }
        if (best < 0 || InVehicle != 0xFFFF)
        {
            mc_samp_log("FAKE enter: no vehicle");
            return;
        }
        EnterTarget = (uint16_t)best;
        EnterPassenger = false;
        EnterAt = seconds() + 1.5;
        mc_samp_log("FAKE enter vehicle %d as driver (task 1.5 s, %.1f m away)", best, std::sqrt(best_d));
    }
    else if (!strcmp(action, "exit"))
    {
        if (InVehicle == 0xFFFF)
            return;
        ExitAt = seconds() + 1.0;
        mc_samp_log("FAKE exit vehicle %u (task 1 s)", (unsigned)InVehicle);
    }
    else if (!strcmp(action, "drive"))
    {
        DriveUntil = seconds() + 3.0;
        mc_samp_log("FAKE drive 3 s");
    }
    else if (!strcmp(action, "modshop"))
    {
        // S8a: event bengkel mod palsu untuk kenderaan yang kita pandu (skrip carmod1 tak wujud dalam game palsu)
        if (InVehicle == 0xFFFF || Seat != 0)
        {
            mc_samp_log("FAKE modshop: we do not drive a vehicle");
            return;
        }
        ModshopCar = InVehicle;
        ModshopStep = 0;
        ModshopAt = seconds() + 0.2;
        mc_samp_log("FAKE modshop: vehicle %u, carmod1 script events (enter Loco Low Co, components 1010 + 1009, "
                    "paintjob 2, colors 3/1, exit) every 0.6 s", (unsigned)InVehicle);
    }
    else if (!strcmp(action, "push"))
    {
        // S7b: kenderaan kosong ditolak 2 m/s selama 2 s: kenderaan yang kita duduk sebagai penumpang (tiada pemandu),
        // kalau tak kenderaan kosong terdekat dalam 20 m (bukan yang kita pandu, bukan treler yang sedang ditarik)
        int best = -1;
        float best_d = 400.0f;
        if (InVehicle != 0xFFFF && Seat > 0 && !fake_has_driver(InVehicle))
            best = InVehicle;
        else
            for (int i = 1; i < 2000; ++i)
            {
                const FakeVehicle &v = Vehicles[i];
                if (!v.exists || i == InVehicle || v.towed_by != 0xFFFF || fake_has_driver((uint16_t)i))
                    continue;
                const float d = (v.x - P.x) * (v.x - P.x) + (v.y - P.y) * (v.y - P.y);
                if (d < best_d)
                {
                    best_d = d;
                    best = i;
                }
            }
        if (best < 0)
        {
            mc_samp_log("FAKE push: no unoccupied vehicle near");
            return;
        }
        const FakeVehicle &v = Vehicles[best];
        float dx = v.x - P.x, dy = v.y - P.y;
        const float n = std::sqrt(dx * dx + dy * dy);
        if (n < 0.5f || best == InVehicle)
        {
            const float h = v.angle * 3.14159265f / 180.0f;  // penumpang / terlalu dekat: tolak ke hadapan kenderaan
            dx = -std::sin(h);
            dy = std::cos(h);
        }
        else
        {
            dx /= n;
            dy /= n;
        }
        PushId = (uint16_t)best;
        PushUntil = seconds() + 2.0;
        PushVx = dx * 2.0f / 50.0f;
        PushVy = dy * 2.0f / 50.0f;
        PushWalk = best != InVehicle;  // berjalan kaki: ped ikut kenderaan (kekal paling dekat, macam di telefon)
        mc_samp_log("FAKE push vehicle %d (%s, 2 s at 2 m/s)", best,
                    best == InVehicle ? "we sit in it as passenger" : "nearest unoccupied, we walk with it");
    }
    else if (!strcmp(action, "crash"))
    {
        // S7a: langgar dinding dengan kenderaan yang dipandu: bampar depan tercabut, cermin depan retak, bonet kemek,
        // lampu depan pecah, nyawa 750 (teras hantar RPC 106 bila nampak perubahan)
        if (InVehicle == 0xFFFF || Seat != 0)
        {
            mc_samp_log("FAKE crash: not driving");
            return;
        }
        FakeVehicle &v = Vehicles[InVehicle];
        v.damage.panels |= 0x00310000;
        v.damage.doors = (v.damage.doors & ~0xFFu) | 0x02;
        v.damage.lights |= 0x05;
        v.health = 750.0f;
        mc_samp_log("FAKE crash vehicle %u: panels %08X doors %08X lights %02X tyres %02X, health 750", (unsigned)InVehicle,
                    (unsigned)v.damage.panels, (unsigned)v.damage.doors, (unsigned)v.damage.lights,
                    (unsigned)v.damage.tyres);
    }
}

// S9f: pencetus samp_test "hold:<saat>": KEY_FIRE ditahan tanpa bidik dengan senjata di tangan (baling, detonator,
// senjata kawasan)
void fake_hold(double duration)
{
    HoldUntil = seconds() + duration;
    mc_samp_log("FAKE hold KEY_FIRE %.1f s, weapon %u", duration, (unsigned)Armed);
}

// S9g: pencetus samp_test "carkeys:<kekunci>:<saat>" (pemandu sahaja)
void fake_carkeys(const char *spec)
{
    unsigned keys = 0;
    double duration = 0.0;
    if (std::sscanf(spec, "%u:%lf", &keys, &duration) != 2 || duration <= 0.0)
    {
        mc_samp_log("FAKE car keys: bad spec \"%s\"", spec);
        return;
    }
    if (InVehicle == 0xFFFF || Seat != 0)
    {
        mc_samp_log("FAKE car keys %u: not driving", keys);
        return;
    }
    CarKeyList.push_back({(uint16_t)keys, seconds() + duration});
    mc_samp_log("FAKE car keys %u for %.2f s (vehicle %u)", keys, duration, (unsigned)InVehicle);
}

// S9i: pencetus samp_test "anim:<pustaka>:<nama>:<saat>": animasi bernama pada ped sendiri (ulang, tamat ikut masa),
// dilapor dalam sync 207 macam animasi GTA sebenar (contoh payung terjun PARACHUTE:PARA_float, senjata 46 di tangan)
void fake_anim(const char *spec)
{
    char lib[16] = {}, name[24] = {};
    double duration = 0.0;
    if (std::sscanf(spec, "%15[^:]:%23[^:]:%lf", lib, name, &duration) != 3 || duration <= 0.0)
    {
        mc_samp_log("FAKE anim: bad spec \"%s\"", spec);
        return;
    }
    FakeAnim &f = mcsamp::game::anim_of(mcsamp::game::LocalPed);
    f = FakeAnim();
    f.active = true;
    snprintf(f.lib, sizeof(f.lib), "%s", lib);
    snprintf(f.name, sizeof(f.name), "%s", name);
    f.loop = true;
    f.time = (int)(duration * 1000.0);
    f.start = seconds();
    mc_samp_log("FAKE anim self %s:%s for %.1f s, weapon %u", lib, name, duration, (unsigned)Armed);
}

// S9h: pencetus samp_test "turret:<darjah>:<saat>": kamera turret palsu pusing <darjah> (positif = ke kiri / lawan jam,
// konvensyen heading SA-MP) selama <saat>
void fake_turret(const char *spec)
{
    double degrees = 0.0, duration = 0.0;
    if (std::sscanf(spec, "%lf:%lf", &degrees, &duration) != 2 || duration <= 0.0)
    {
        mc_samp_log("FAKE turret camera: bad spec \"%s\"", spec);
        return;
    }
    if (!mcsamp::game::turret_camera())
    {
        mc_samp_log("FAKE turret camera: not driving a turret vehicle");
        return;
    }
    TurretYawFrom = mcsamp::game::turret_yaw_now();
    TurretYawDelta = degrees;
    TurretSweepStart = seconds();
    TurretSweepTime = duration;
    mc_samp_log("FAKE turret camera %+.1f degrees over %.2f s (vehicle %u, heading %.1f -> %.1f)", degrees, duration,
                (unsigned)InVehicle, TurretYawFrom, TurretYawFrom + degrees);
}

// S5c: pencetus samp_test "on:<teks>=aim" / "=fire": bidik (dan tembak) selama saat yang diberi
void fake_aim(double duration, bool fire)
{
    AimUntil = seconds() + duration;
    FireToo = fire;
    NextShot = 0.0;
    ReloadFrom = seconds() + 1.0;
    mc_samp_log("FAKE aim %.1f s%s, weapon %u", duration, fire ? " + fire" : "", (unsigned)Armed);
}

// S9a: pencetus "shotby" (samp_test.cpp)
void fake_shot_by()
{
    mcsamp::game::fake_shot_by_first_remote();
}

// S18a: fake_actor.cpp
uint8_t fake_armed_weapon()
{
    return Armed ? Armed : 24;
}

void fake_ped_place(float pos[3])
{
    pos[0] = P.x;
    pos[1] = P.y;
    pos[2] = P.z;
}

// S9b: pencetus "hit" / "miss" / "hurt", S9e: "hitcar" (samp_test.cpp)
void fake_combat(const char *action)
{
    mcsamp::game::fake_combat_action(action);
}

// S14c (ujian luar talian marker_check): slot radar GTA palsu yang dipakai, boleh diisi penuh
int &fake_radar_used()
{
    return mcsamp::game::RadarUsed;
}
