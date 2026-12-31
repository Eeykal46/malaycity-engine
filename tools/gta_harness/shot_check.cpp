// C++, tools/gta_harness/shot_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Peluru dalam paket 206 mesti sama dengan SA-MP PC (samp.dll 0.3.7-R5): titik kena ikut paksi badan / kenderaan yang kena
// (lag compensation 1) atau paksi dunia (2), tiada paket bila mati (0), siapa yang dilapor (motosikal, kereta, penumpang yang
// bersandar keluar), tembakan rapat, tembakan melebihi jarak senjata, senapang patah, sniper serta-merta tanpa gegaran. Kemudian
// peluru pemain lain dimain semula di skrin kita: mesti kena bahagian yang sama walaupun kereta tu dah berpusing.
// CWeapon, CBulletInfo, ped dan kereta GTA SEBENAR; paket dibuat di sini. Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/vehicles.h"
#include "tools/gta_harness/weapons.h"

#include "source/samp/core/combat.h"
#include "source/samp/core/game.h"
#include "source/samp/core/network.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Core/Camera.h"
#include "Code/Objects/ObjectData.h"
#include "Code/Peds/CivilianPed.h"
#include "Code/Renderer/Draw.h"
#include "Code/Weapons/BulletInfo.h"
#include "Code/Weapons/Weapon.h"

#include <chrono>
#include <cstdarg>
#include <string>
#include <vector>

using mcsamp::OnFoot;

// jam jambatan = jam game
namespace std
{
namespace chrono
{
inline namespace _V2
{
steady_clock::time_point steady_clock::now() noexcept
{
    return time_point(duration((int64_t)CTimer::m_snTimeInMilliseconds * 1000000));
}
}  // namespace _V2
}  // namespace chrono
}  // namespace std

static std::vector<mcsamp::Bullet> Bullets;  // paket 206 yang akan dihantar
static int Hurt = -1;                        // pemain dalam RPC 115 (GiveDamage) terakhir
static bool Online = true;                   // SA-MP ON
static std::string LastReplay;               // log peluru pemain lain yang terakhir
static mcsamp::ServerSettings Server;
namespace mcsamp
{
const ServerSettings &settings()
{
    return Server;
}
const Player &player(int)
{
    static Player p;
    return p;
}
void combat_local_bullet(const Bullet &b)
{
    Bullets.push_back(b);
}
bool combat_local_damage(bool taking, uint16_t other, float, uint32_t, uint32_t)
{
    if (!taking)
        Hurt = other;
    return true;
}
namespace game
{
void head_look_local(uint32)  // ped ujian tiada tulang
{
}
void head_look_remote(uint16_t, CPed *, uint32)
{
}
bool ground_ready(CPhysical *)
{
    return true;
}
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return Online;
}
extern "C" int mc_samp_on(void)
{
    return Online;
}
extern "C" void mc_samp_log(const char *format, ...)
{
    char text[512];
    va_list a;
    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    if (strstr(text, "bullet replay") || strstr(text, "GTA bullet, lag compensation off"))
        LastReplay = text;
    if (LogShown)
        printf("     [SAMP] %s\n", text);
}

void CAudioEngine::ReportCollision(CEntity *, CEntity *, UInt8, UInt8, CVector &, CVector *, float, float, Bool8, Bool8)
{
}
void CAutomobile::dmgDrawCarCollidingParticles(const CVector &, float, eWeaponType)
{
}
void CWeapon::AddGunshell(CEntity *, CVector const &, CVector2D const &, float)
{
}
void CBaseModelInfo::AddTexDictionaryRef()  // tiada kamus tekstur atau pustaka animasi di sini
{
}
void CAnimManager::AddAnimBlockRef(int32)
{
}
void CAnimManager::RemoveAnimBlockRef(int32)
{
}
static CVector Struck;  // titik terakhir pada kenderaan (GTA mencari kepala penumpang di sini; ped ujian tiada tulang)
void CWeapon::CheckForShootingVehicleOccupant(CEntity **, CColPoint *at, eWeaponType, const CVector &, const CVector &)
{
    Struck = at->GetPosition();
}

static const float FloorTop = 20.0f;
static const int FrameMs = 16;
static const float South = 180.0f, West = 90.0f, North = 0.0f;  // arah hadap: darjah lawan jam dari utara
static OnFoot Him;                                              // paket 207 pemain 1, dihantar setiap 40 ms
static bool Walking = true;

static void frame()
{
    static int next;
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += FrameMs;
    CTimer::m_FrameCounter++;
    if ((int)CTimer::m_snTimeInMilliseconds >= next && Walking)
    {
        next = CTimer::m_snTimeInMilliseconds + 40;
        game::remote_onfoot(1, Him);
    }
    game::remote_process();
    CWorld::Process();
}

static CPed *person(uint16_t id, const CVector &at)
{
    if (!game::remote_ped_of(id))
    {
        mcsamp::RemoteInfo r;
        r.id = id;
        r.skin = 7;
        r.x = at.x;
        r.y = at.y;
        r.z = at.z;
        r.color = 0xFFFFFFFF;
        game::remote_create(r);
    }
    return game::remote_ped_of(id);
}

static CPed *him(const CVector &at, float facing)
{
    person(1, at);
    Walking = true;
    Him = OnFoot();
    Him.x = at.x;
    Him.y = at.y;
    Him.z = at.z;
    // quaternion sync SA-MP = putaran songsang (z negatif), macam yang jambatan kita sendiri hantar
    Him.qw = std::cos(facing * PI / 360.0f);
    Him.qz = -std::sin(facing * PI / 360.0f);
    Him.health = 100;
    for (int i = 0; i < 90; ++i)
        frame();
    return game::remote_ped_of(1);
}

static void heading(CVehicle *v, float degrees)
{
    v->SetHeading(degrees * PI / 180.0f);
    v->SetMoveSpeed(0.0f, 0.0f, 0.0f);
    v->SetTurnSpeed(0.0f, 0.0f, 0.0f);
    v->UpdateRwMatrix();
}

static void ready(const CVector &from)
{
    Bullets.clear();
    Hurt = -1;
    Own->SetPosition(from + CVector(0.0f, -1.0f, 0.0f));
    Own->m_pPlayerData->m_fAttackButtonCounter = 0.0f;  // tiada sentakan dari tembakan sebelumnya
    CWorld::ResetLineTestOptions();
}

// senjata tangan ke satu titik (cabang GTA: sasaran diberi)
static void shoot(eWeaponType type, const CVector &from, const CVector &to)
{
    ready(from);
    CWeapon weapon(type, 50);
    CVector start = from, end = to;
    weapon.FireInstantHit(Own, &start, &start, NULL, &end, NULL, true, false);
    CWorld::ResetLineTestOptions();
}

// membidik dengan kamera di belakang bahu (cabang yang pemain guna masa main)
static void aim(eWeaponType type, const CVector &camera, const CVector &to, const CVector &gun)
{
    ready(gun);
    CCam &c = TheCamera.Cams[TheCamera.ActiveCam];
    const int16 mode = c.Mode;
    c.Mode = CCam::MODE_AIMWEAPON;
    c.Source = camera;
    c.Front = to - camera;
    c.Front.Normalise();
    CVector right = CrossProduct(c.Front, CVector(0.0f, 0.0f, 1.0f));
    right.Normalise();
    c.Up = CrossProduct(right, c.Front);
    c.FOV = 70.0f;
    CDraw::ms_fAspectRatio = 16.0f / 9.0f;
    CCamera::m_f3rdPersonCHairMultX = CCamera::m_f3rdPersonCHairMultY = 0.5f;  // titik bidik di tengah skrin
    CWeapon weapon(type, 50);
    CVector start = gun;
    weapon.FireInstantHit(Own, &start, &start, NULL, NULL, NULL, false, false);
    c.Mode = mode;
    CWorld::ResetLineTestOptions();
}

static void sniper(const CVector &camera, const CVector &to)
{
    ready(camera);
    CBulletInfo::Initialise();
    TheCamera.m_fCamShakeForce = 0.0f;
    TheCamera.m_uiCamShakeStart = 0;
    CCam &c = TheCamera.Cams[TheCamera.ActiveCam];
    const int16 mode = c.Mode;
    c.Mode = CCam::MODE_SNIPER;
    c.Source = camera;
    c.Front = to - camera;
    c.Front.Normalise();
    CWeapon weapon(WEAPONTYPE_SNIPERRIFLE, 50);
    weapon.FireSniper(Own, NULL, NULL);
    c.Mode = mode;
}

static bool near(const float a[3], float x, float y, float z, float slack = 0.06f)
{
    return std::fabs(a[0] - x) < slack && std::fabs(a[1] - y) < slack && std::fabs(a[2] - z) < slack;
}

static const char *text(const mcsamp::Bullet &b)
{
    static char s[4][160];
    static int n;
    char *out = s[n = (n + 1) % 4];
    snprintf(out, sizeof(s[0]), "type %d id %d weapon %d offset (%.2f, %.2f, %.2f)", (int)b.type, (int)(int16_t)b.id, (int)b.weapon, b.offset[0], b.offset[1], b.offset[2]);
    return out;
}

static mcsamp::Bullet sent()
{
    return Bullets.empty() ? mcsamp::Bullet() : Bullets.back();
}

// peluru pemain 2 yang kena kenderaan 20 pada titik ni (paksi kereta) di skrin dia; pulangkan titik kena di skrin kita (paksi kereta)
static CVector replay(CVehicle *car, const CVector &offset, const CVector &from)
{
    person(2, from);
    CPed *gunner = game::remote_ped_of(2);
    gunner->SetPosition(from);
    mcsamp::Bullet b;
    b.type = 2;
    b.id = 20;
    b.weapon = WEAPONTYPE_M4;
    b.offset[0] = offset.x;
    b.offset[1] = offset.y;
    b.offset[2] = offset.z;
    Struck = CVector(0.0f, 0.0f, 0.0f);
    LastReplay.clear();
    game::remote_bullet(2, b, true, true);
    if (LastReplay.find("hit vehicle 20") == std::string::npos)
        return CVector(99.0f, 99.0f, 99.0f);
    const CVector d = Struck - car->GetPosition();
    const CMatrix &m = car->GetMatrix();
    return CVector(DotProduct(d, m.GetRight()), DotProduct(d, m.GetForward()), DotProduct(d, m.GetUp()));
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    start_game();
    start_vehicles();
    start_weapons();
    CTimer::ms_fTimeStep = 50.0f * FrameMs / 1000.0f;
    CObjectData::ms_aObjectInfo[0].m_fMass = 99999.0f;
    handling(MODEL_INFERNUS, VEHICLE_TYPE_CAR, VT_INFERNUS, 1400.0f, 2725.0f);
    handling(MODEL_NRG500, VEHICLE_TYPE_BIKE, VT_NRG500, 400.0f, 200.0f);
    CModelInfo::GetModelInfo(MODEL_NRG500)->SetColModel(box_model(CVector(-0.35f, -0.9f, -0.4f), CVector(0.35f, 0.9f, 0.4f)), false);
    seats({MODEL_INFERNUS, MODEL_NRG500});
    for (int i = 0; i < 16; ++i)
        for (int j = 0; j < 20; ++j)
            make_floor(1100.0f + 20.0f * i, 1000.0f + 20.0f * j, FloorTop);

    printf("---- where the bullet hit a player: he looks south, the bullet comes from the south, 0.2 m to the east of his middle\n");
    const CVector place(1206.0f, 1053.0f, FloorTop + 1.0f);
    CPed *p = him(place, South);
    check(p->GetMatrix().GetForward().y < -0.99f, "he looks south (forward %.2f, %.2f)", p->GetMatrix().GetForward().x, p->GetMatrix().GetForward().y);
    const CVector body = p->GetPosition(), side(0.2f, 0.0f, 0.3f), range(0.0f, 8.0f, 0.0f);
    game::lag_compensation(1);
    shoot(WEAPONTYPE_M4, body + side - range, body + side + range);
    check(Bullets.size() == 1 && sent().type == 1 && sent().id == 1 && near(sent().offset, -0.2f, 0.3f, 0.3f), "mode 1 (server default): his chest, his right is west: %s", text(sent()));
    check(near(sent().hit, body.x + 0.2f, body.y - 0.3f, body.z + 0.3f), "    the hit position stays in the world (%.2f, %.2f, %.2f)", sent().hit[0], sent().hit[1], sent().hit[2]);
    game::lag_compensation(2);
    shoot(WEAPONTYPE_M4, body + side - range, body + side + range);
    check(sent().type == 1 && near(sent().offset, 0.2f, -0.3f, 0.3f), "mode 2 (position only): the difference in the world: %s", text(sent()));
    game::lag_compensation(0);
    shoot(WEAPONTYPE_M4, body + side - range, body + side + range);
    check(Bullets.empty() && Hurt == 1, "mode 0 (off): no packet 206, only the damage (RPC 115 for player %d)", Hurt);
    game::lag_compensation(1);
    shoot(WEAPONTYPE_M4, body + side - CVector(0.0f, 0.8f, 0.0f), body + side + range);
    check(sent().type == 1 && sent().weapon == WEAPONTYPE_M4, "from 0.8 m: the weapon is still in the packet: %s", text(sent()));

    printf("---- the camera aims: the hit is reported past the range of the weapon, the damage is not\n");
    const CVector gun = body + CVector(0.0f, -30.0f, 0.4f), camera = gun + CVector(0.6f, -3.0f, 0.5f);
    aim(WEAPONTYPE_PISTOL, camera, body + CVector(0.0f, 0.0f, 0.3f), gun);
    check(Bullets.size() == 1 && sent().type == 1 && Hurt == 1, "pistol (35 m) at 30 m: packet and damage: %s", text(sent()));
    CVector start(sent().origin[0], sent().origin[1], sent().origin[2]);
    check((start - gun).Magnitude() < 1.2f && (start - gun).Magnitude() > 0.1f, "    the bullet starts on the line of the camera, %.2f m from the gun", (start - gun).Magnitude());
    const CVector far_gun = body + CVector(0.0f, -45.0f, 0.4f);
    aim(WEAPONTYPE_PISTOL, far_gun + CVector(0.6f, -3.0f, 0.5f), body + CVector(0.0f, 0.0f, 0.3f), far_gun);
    check(Bullets.size() == 1 && sent().type == 1 && Hurt == -1, "pistol at 45 m: packet, no damage: %s", text(sent()));
    aim(WEAPONTYPE_PISTOL, camera, camera + CVector(0.0f, 1.0f, 3.0f), gun);
    check(Bullets.size() == 1 && sent().type == 0 && near(sent().offset, 0.0f, 0.0f, 0.0f), "into the air: %s", text(sent()));
    aim(WEAPONTYPE_PISTOL, camera, gun + CVector(5.0f, 5.0f, -1.4f), gun);
    check(sent().type == 0 && near(sent().offset, sent().hit[0], sent().hit[1], sent().hit[2]) && std::fabs(sent().hit[2] - FloorTop) < 0.05f, "into the ground: the world position: %s",
          text(sent()));
    shoot(WEAPONTYPE_SHOTGUN, body + side - range, body + side + range);
    check(Bullets.size() == 1 && sent().type == 1, "one shotgun blast = one packet (%d): %s", (int)Bullets.size(), text(sent()));

    printf("---- sniper\n");
    const CVector nest = body + CVector(0.0f, -45.0f, 12.0f);
    him(CVector(1206.0f, 1053.0f + 240.0f, FloorTop + 1.0f), South);
    const CVector target = p->GetPosition() + CVector(0.0f, 0.0f, 0.4f);
    sniper(nest, target);
    check(Bullets.size() == 1 && sent().type == 1 && sent().weapon == WEAPONTYPE_SNIPERRIFLE && Hurt == 1, "%.0f m: he is hit in the same moment: %s", (target - nest).Magnitude(), text(sent()));
    check(TheCamera.m_fCamShakeForce == 0.0f, "    the camera does not shake (%.2f)", TheCamera.m_fCamShakeForce);
    sniper(nest, target + CVector(0.0f, 0.0f, 30.0f));
    check(Bullets.empty(), "    a sniper bullet that hits nothing is not reported");
    CBulletInfo::Initialise();
    game::lag_compensation(0);
    sniper(nest, target);
    int frames = 0;
    for (; frames < 60 && Hurt != 1; ++frames)
    {
        CBulletInfo::Update();
        frame();
    }
    check(frames > 20 && frames < 60 && Bullets.empty(), "lag compensation off: the bullet flies like in GTA (%d frames), no packet", frames);
    game::lag_compensation(1);
    Online = false;
    sniper(nest, target);
    check(Hurt == -1 && TheCamera.m_fCamShakeForce > 0.1f, "GTA without a server: the bullet flies and the camera shakes (%.2f), like the original game", TheCamera.m_fCamShakeForce);
    Online = true;
    CBulletInfo::Initialise();
    game::remote_destroy(1);

    printf("---- a car that looks west, hit 2 m behind its middle, bullet from the south\n");
    Walking = false;
    CVehicle *car = spawn(20, MODEL_INFERNUS, 1246.0f, 1053.0f, FloorTop + 1.5f);
    for (int i = 0; i < 90; ++i)
        frame();
    heading(car, West);
    const CVector rear = car->GetPosition() + CVector(2.0f, 0.0f, 0.2f);
    shoot(WEAPONTYPE_M4, rear - range, rear + range);
    check(sent().type == 2 && sent().id == 20 && near(sent().offset, -1.0f, -2.0f, 0.2f), "its left side at the back: %s", text(sent()));
    const mcsamp::Bullet rear_shot = sent();
    game::lag_compensation(2);
    shoot(WEAPONTYPE_M4, rear - range, rear + range);
    check(sent().type == 2 && near(sent().offset, 2.0f, -1.0f, 0.2f), "mode 2: %s", text(sent()));
    game::lag_compensation(1);

    printf("---- another player's bullet at that place, the car has turned on our screen since then\n");
    const CVector part(rear_shot.offset[0], rear_shot.offset[1], rear_shot.offset[2]);
    for (float angle : {West, North, South, 37.0f})
    {
        heading(car, angle);
        // penembak di kiri belakang kereta, 12 m
        const CMatrix &m = car->GetMatrix();
        const CVector from = car->GetPosition() - 11.0f * m.GetRight() - 5.0f * m.GetForward() + CVector(0.0f, 0.0f, 0.5f);
        const CVector at = replay(car, part, from);
        check(dist(at, part) < 0.25f, "heading %.0f: it hits the same part of the car (%.2f, %.2f, %.2f)", angle, at.x, at.y, at.z);
    }
    game::remote_destroy(2);

    printf("---- people in vehicles\n");
    heading(car, West);
    CPed *passenger = person(1, car->GetPosition());
    game::remote_put_in_vehicle(1, 20, 1);
    for (int i = 0; i < 30; ++i)
        frame();
    check(passenger->m_nPedFlags.bInVehicle && passenger->m_pMyVehicle == car, "he sits in the car");
    CVector middle = car->GetPosition();
    shoot(WEAPONTYPE_M4, middle - range, middle + range);
    check(sent().type == 2 && sent().id == 20, "a shot at the car: the vehicle, not the person: %s", text(sent()));
    // badan dia diangkat atas bumbung: garis di situ hanya boleh kena orang yang bersandar keluar
    const CVector over(0.0f, 0.0f, 1.6f);
    passenger->SetPosition(middle + over);
    passenger->m_nPedFlags.bTestForShotInVehicle = true;  // CTaskSimpleGangDriveBy dan CTaskSimpleUseGun GTA
    shoot(WEAPONTYPE_M4, middle + over - range, middle + over + range);
    check(sent().type == 0, "he leans out for a drive-by, a shot over the roof goes past him like on PC: %s", text(sent()));
    game::remote_destroy(1);

    CVehicle *bike = spawn(22, MODEL_NRG500, 1266.0f, 1053.0f, FloorTop + 1.5f);
    for (int i = 0; i < 60; ++i)
        frame();
    CPed *rider = person(1, bike->GetPosition());
    game::remote_put_in_vehicle(1, 22, 0);
    for (int i = 0; i < 30; ++i)
        frame();
    check(rider->m_nPedFlags.bInVehicle && rider->m_pMyVehicle == bike, "he sits on the motorcycle");
    middle = rider->GetPosition();
    shoot(WEAPONTYPE_M4, middle + CVector(0.0f, 0.0f, 0.7f) - range, middle + CVector(0.0f, 0.0f, 0.7f) + range);
    check(sent().type == 1 && sent().id == 1, "his body on the motorcycle: the player: %s", text(sent()));
    shoot(WEAPONTYPE_M4, middle + CVector(0.0f, 0.0f, 0.2f) - range, middle + CVector(0.0f, 0.0f, 0.2f) + range);
    check(sent().type == 2 && sent().id == 22, "the motorcycle in front of him: the vehicle: %s", text(sent()));
    // dia menembak dari atas motosikal: garis bermula dalam badan dia sendiri
    mcsamp::Bullet past;
    past.type = 0;
    past.weapon = WEAPONTYPE_MICRO_UZI;
    past.hit[0] = past.offset[0] = middle.x;
    past.hit[1] = past.offset[1] = middle.y + 40.0f;
    past.hit[2] = past.offset[2] = middle.z + 6.0f;
    LastReplay.clear();
    game::remote_bullet(1, past, true, true);
    check(LastReplay.find("hit player 1") == std::string::npos && !LastReplay.empty(), "his own shot does not hit himself (%s)", LastReplay.c_str());

    printf("---- weapons from the server (RPC 22)\n");
    const auto ammo = [](eWeaponType type) {
        const int slot = Own->GetWeaponSlot(type);
        return Own->m_WeaponSlots[slot].m_eWeaponType == type ? (int)Own->m_WeaponSlots[slot].m_nAmmoTotal : -1;
    };
    game::clear_weapons();
    game::give_weapon(WEAPONTYPE_DESERT_EAGLE, 50);
    game::give_weapon(WEAPONTYPE_DESERT_EAGLE, 30);
    check(ammo(WEAPONTYPE_DESERT_EAGLE) == 80, "50 and 30 more bullets: %d", ammo(WEAPONTYPE_DESERT_EAGLE));
    game::give_weapon(WEAPONTYPE_DESERT_EAGLE, -20);
    check(ammo(WEAPONTYPE_DESERT_EAGLE) == 60, "-20 takes bullets away: %d", ammo(WEAPONTYPE_DESERT_EAGLE));
    game::give_weapon(WEAPONTYPE_DESERT_EAGLE, -500);
    check(ammo(WEAPONTYPE_DESERT_EAGLE) == 0, "-500 leaves none: %d", ammo(WEAPONTYPE_DESERT_EAGLE));
    game::give_weapon(WEAPONTYPE_M4, -1);
    check(ammo(WEAPONTYPE_M4) == 99999, "-1 for a gun he does not have: it never runs out, like on PC (%d)", ammo(WEAPONTYPE_M4));

    printf("---- my drive-by as a passenger\n");
    game::remote_destroy(1);
    game::put_in_vehicle(20, 1);
    for (int i = 0; i < 10; ++i)
        frame();
    check(Own->m_nPedFlags.bInVehicle && Own->m_pMyVehicle == car, "I sit in the car as a passenger");
    const struct
    {
        eWeaponType type;
        const char *name;
        bool works;
    } guns[] = {{WEAPONTYPE_DESERT_EAGLE, "Desert Eagle", true}, {WEAPONTYPE_SHOTGUN, "shotgun", true}, {WEAPONTYPE_MICRO_UZI, "Micro Uzi", true},
                {WEAPONTYPE_M4, "M4", true}, {WEAPONTYPE_SNIPERRIFLE, "sniper rifle", true}, {WEAPONTYPE_GRENADE, "grenade", false},
                {WEAPONTYPE_ROCKETLAUNCHER, "rocket launcher", false}, {WEAPONTYPE_BASEBALLBAT, "bat", false}};
    for (const auto &g : guns)
    {
        game::clear_weapons();
        game::give_weapon(g.type, 40);
        frame();
        const bool armed = game::local_driveby_armed();
        game::local_driveby_start();
        for (int i = 0; i < 3; ++i)
        {
            frame();
            Own->GetPedIntelligence()->Process();  // ped kosong people.h tiada dalam dunia: akalnya dijalankan di sini
        }
        const bool on = game::local_driveby();
        game::local_driveby_stop();
        frame();
        Own->GetPedIntelligence()->Process();
        check(armed == g.works && on == g.works && !game::local_driveby(), "%s: %s", g.name, on ? "leans out" : "GTA refuses it");
    }
    game::clear_weapons();
    game::give_weapon(WEAPONTYPE_MICRO_UZI, 1);
    game::weapon_ammo(WEAPONTYPE_MICRO_UZI, 0);
    check(!game::local_driveby_armed(), "no bullets left: not armed");

    printf("shot_check: %d checks failed\n", Failed);
    _Exit(Failed ? 1 : 0);  // GTA membebaskan sfera statik tumbukan masa program tamat (game telefon tak pernah tamat begitu)
}
