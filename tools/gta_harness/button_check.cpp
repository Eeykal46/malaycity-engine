// C++, tools/gta_harness/button_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Butang sentuh GTA SEBENAR (CTouchInterface::CreateAll / Clear / Update, CWidget) bersama kod kita dalam turutan satu frame
// sebenar: mc_samp_every_frame (baca kekunci sync) -> Clear (jari diberi kepada butang) -> skrip GTA -> mc_samp_after_game_process
// -> Update (pudar) -> lukis. Uji telefon 25 Dis 2026: payung terjun tak boleh dibuka sebab butang tumbuk yang tak nampak
// mencuri sentuhan butang payung. Skrip di sini = bait skrip GTA sebenar (0A52 / 0A53), dijalankan CRunningScript GTA.
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/people.h"
#include "tools/gta_harness/touch.h"

#include "source/samp/core/game.h"
#include "source/samp/core/network.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Control/script.h"
#include "Code/FrontEnd/HIDJoystickXbox360.h"
#include "Code/Task/TaskAnims.h"
#include "Code/Weapons/Weapon.h"

#include <chrono>
#include <vector>

namespace game = mcsamp::game;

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

static mcsamp::ServerSettings Server;
static bool Editing;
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
bool object_editing()
{
    return Editing;
}
}  // namespace mcsamp
static int Active = 1;
extern "C" int mc_samp_active(void)
{
    return Active;
}

// ---- skrip GTA: bait sebenar, dijalankan CRunningScript
struct Bytes
{
    std::vector<UInt8> b;
    Bytes &op(int code)
    {
        b.push_back(code & 0xFF);
        b.push_back(code >> 8);
        return *this;
    }
    Bytes &num(int n)  // int16
    {
        b.push_back(5);
        b.push_back(n & 0xFF);
        b.push_back((n >> 8) & 0xFF);
        return *this;
    }
    Bytes &global(int offset)
    {
        b.push_back(2);
        b.push_back(offset & 0xFF);
        b.push_back(offset >> 8);
        return *this;
    }
};
static const int Opened = 64;  // ofset global: berapa kali skrip menerima butang
static CRunningScript Script;
static bool ScriptRuns;

// PLAYER_PARACHUTE versi telefon: "if or 0A52 (butang payung dilepas) 0A53 (ketik dua kali skrin) then buka", setiap frame
static void start_script()
{
    static Bytes s;
    s.b.clear();
    s.op(0x0000);  // lompatan skrip luar = ofset negatif, jadi gelung tak boleh bermula di 0
    s.op(0x0001).num(0);
    s.op(0x00D6).num(21);
    s.op(0x0A52).num(T::WIDGET_PARACHUTE);
    s.op(0x0A53).num(T::WIDGET_LOOK);
    s.op(0x004D).num(-2);
    s.op(0x0008).global(Opened).num(1);
    s.op(0x0002).num(-2);
    Script.Init();
    Script.BaseAddressOfThisScript = Script.PCPointer = s.b.data();
    Script.bIsThisAStreamedScript = TRUE;
    Script.bActive = TRUE;
    ScriptRuns = true;
}
static int &opened()
{
    return *(int *)&CTheScripts::ScriptSpace[Opened];
}

// ---- satu frame dalam turutan sebenar
static uint16_t Keys;
static int AttackTaps;
static bool HoldsDrink;
static void frame()
{
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += FrameMs;
    CTimer::m_FrameCounter++;
    // mc_samp_every_frame (awal CGame::Process)
    mcsamp::OnFoot d;
    Keys = game::local_onfoot(d) ? d.keys : 0;
    if (HoldsDrink && game::local_attack_pressed())
        ++AttackTaps;
    T::Clear();
    if (ScriptRuns)
        Script.Process();
    // mc_samp_after_game_process (hujung CGame::Process)
    game::buttons_after_process();
    T::Update();
    fingers_after_frame();
}
static void frames(int n)
{
    while (n-- > 0)
        frame();
}
static void tap(const CVector2D &at, int hold = 5)  // kekunci yang sampai ke sync semasa ditekan
{
    Fingers[0].at = place(at.x, at.y);
    Fingers[0].down = true;
    uint16_t seen = 0;
    for (int i = 0; i < hold; ++i)
    {
        frame();
        seen |= Keys;
    }
    Fingers[0].down = false;
    frames(3);
    Keys |= seen;
}

static void animate(const char *name, const char *lib)  // 0812 dalam skrip GTA
{
    Own->GetPedIntelligence()->GetTaskManager()->SetTask(
        new CTaskSimpleRunNamedAnim(name, lib, ABA_FLAG_ISPARTIAL | ABA_FLAG_ISLOOPED, 1.0f, -1, true, false, false, false),
        CTaskManager::TASK_PRIORITY_PRIMARY, false);
}
static void stop_animation()
{
    Own->GetPedIntelligence()->GetTaskManager()->SetTask(NULL, CTaskManager::TASK_PRIORITY_PRIMARY, false);
}
static void weapon(eWeaponType type)
{
    Own->m_WeaponSlots[Own->m_nCurrentWeapon].m_eWeaponType = type;
}
static std::string screen()
{
    char s[80];
    snprintf(s, sizeof(s), "parachute %d, attack %d, sprint %d of 255", alpha(T::WIDGET_PARACHUTE), alpha(T::WIDGET_ATTACK),
             alpha(T::WIDGET_BUTTON_SPRINT));
    return s;
}
static const uint16_t KeyFire = 4, KeySprint = 8;

static void parachute()
{
    weapon(WEAPONTYPE_PARACHUTE);
    animate("FALL_SKYDIVE", "PARACHUTE");
    opened() = 0;
    start_script();
    frames(40);
    check(alpha(T::WIDGET_PARACHUTE) == 255 && alpha(T::WIDGET_ATTACK) == 0 && alpha(T::WIDGET_BUTTON_SPRINT) == 0,
          "falling: the parachute button is on screen, attack and sprint are not (%s)", screen().c_str());
    tap(AttackSpot);
    check(opened() == 1, "one tap on the parachute button opens the parachute (the script got it %d times)", opened());
    check(Keys & KeyFire, "that tap is KEY_FIRE for the server, like the left mouse button on PC (keys %u)", Keys);
    frames(60);
    opened() = 0;
    tap(EmptySpot, 3);
    check(opened() == 0, "one tap somewhere else does not open it");
    tap(EmptySpot, 3);
    check(opened() >= 1, "a double tap anywhere on the screen opens it too (Rockstar's second way)");
    // skrin penuh jari: kayu bedik tangan kiri sedang ditolak
    frames(60);
    opened() = 0;
    Fingers[1].at = place(120.0f, 300.0f);
    Fingers[1].down = true;
    frames(10);
    tap(AttackSpot);
    check(opened() == 1, "steering with the other thumb: the parachute button still works (%d times)", opened());
    Fingers[1].down = false;
    ScriptRuns = false;
    stop_animation();
    weapon(WEAPONTYPE_UNARMED);
    frames(40);
    check(alpha(T::WIDGET_PARACHUTE) == 0, "after the jump the parachute button is gone");
}

static void server_animation()
{
    game::Animation a;
    snprintf(a.name, sizeof(a.name), "DANCE_LOOP");
    snprintf(a.lib, sizeof(a.lib), "RAPPING");
    a.loop = true;
    a.time = 0;
    a.delta = 4.0f;
    const game::AnimResult r = game::animation(game::LocalPed, a);
    animate("DANCE_LOOP", "RAPPING");  // event skrip belum diproses di sini (tiada CWorld::Process): task yang sama terus
    frames(40);
    check(r == game::AnimResult::Played && alpha(T::WIDGET_ATTACK) == 255 && alpha(T::WIDGET_BUTTON_SPRINT) == 255,
          "ApplyAnimation from the server: attack and sprint stay on screen, so the player can stop it (%s)", screen().c_str());
    Keys = 0;
    tap(AttackSpot);
    check(Keys & KeyFire, "tapping attack during the animation is KEY_FIRE");
    Keys = 0;
    tap(SprintSpot);
    check((Keys & KeySprint) && !(Keys & KeyFire), "tapping sprint during the animation is KEY_SPRINT (keys %u)", Keys);

    Editing = true;
    frames(40);
    check(alpha(T::WIDGET_ATTACK) == 0 && alpha(T::WIDGET_BUTTON_SPRINT) == 0, "not while an object is being edited (%s)",
          screen().c_str());
    Editing = false;

    // kedai GTA: butang batal duduk atas butang lari
    T::m_WidgetPosition[T::WIDGET_POSITION_STORE_CANCEL] = WidgetPosition(600.0f, 405.0f, 26.0f, 26.0f);
    T::GetWidget(T::WIDGET_STORE_CANCEL)->SetOriginAndScale(600.0f, 405.0f, 26.0f, 26.0f);
    int left = 0;
    for (int i = 0; i < 40; ++i)
    {
        T::IsReleased(T::WIDGET_STORE_CANCEL, NULL, 2);
        frame();
    }
    check(alpha(T::WIDGET_STORE_CANCEL) == 255 && alpha(T::WIDGET_BUTTON_SPRINT) == 0 && alpha(T::WIDGET_ATTACK) == 255,
          "a shop button in the same place wins: cancel %d, sprint %d", alpha(T::WIDGET_STORE_CANCEL), alpha(T::WIDGET_BUTTON_SPRINT));
    Fingers[0].at = place(600.0f, 405.0f);
    Fingers[0].down = true;
    for (int i = 0; i < 10; ++i)
    {
        Fingers[0].down = i < 5;
        left += T::IsReleased(T::WIDGET_STORE_CANCEL, NULL, 2);
        frame();
    }
    check(left == 1, "and it gets the tap (%d)", left);
    stop_animation();
    frames(60);
    check(alpha(T::WIDGET_ATTACK) == 0 && alpha(T::WIDGET_BUTTON_SPRINT) == 0, "the animation is over: GTA decides again (%s)",
          screen().c_str());
}

static void script_animation()
{
    animate("VEND_USE", "VENDING");  // mesin air GTA
    frames(40);
    check(alpha(T::WIDGET_ATTACK) == 0 && alpha(T::WIDGET_BUTTON_SPRINT) == 0,
          "an animation of GTA's own scripts does not bring them back (%s)", screen().c_str());
    stop_animation();
    frames(5);
}

static void drink()
{
    HoldsDrink = true;
    frames(40);
    check(alpha(T::WIDGET_ATTACK) == 255, "a bottle in the hand: the attack button is on screen (%s)", screen().c_str());
    AttackTaps = 0;
    tap(AttackSpot);
    tap(AttackSpot);
    check(AttackTaps == 2, "two taps are two sips (%d)", AttackTaps);
    HoldsDrink = false;
    frames(40);
    check(alpha(T::WIDGET_ATTACK) == 0, "no bottle: no button");
}

// Butang penumpang (mcui #pb) duduk sebelah butang kereta GTA: seat_gta.cpp passenger_button_place, unit GTA 640 x 448
static bool seat_at(float x, float y, float size)
{
    float p[3] = {};
    const bool shown = game::passenger_button_place(p);
    const float seen[3] = {p[0] * 640.0f, p[1] * 448.0f, p[2] * 640.0f};
    const bool right = shown && fabsf(seen[0] - x) < 0.1f && fabsf(seen[1] - y) < 0.1f && fabsf(seen[2] - size) < 0.1f;
    if (!right)
        printf("     %s at %.1f, %.1f, size %.1f\n", shown ? "shown" : "hidden", seen[0], seen[1], seen[2]);
    return right;
}
static void passenger()
{
    const float up = 53.0f * Width / 640.0f * 448.0f / Height;  // 53 unit lebar = berapa unit tinggi
    CWidget *car = T::GetWidget(T::WIDGET_ENTER_CAR);
    car->SetOriginAndScale(607.0f, 246.0f, 20.4f, 20.4f);
    T::m_WidgetPosition[T::WIDGET_POSITION_SWAP_WEAPONS] = WidgetPosition(554.0f, 246.0f, 20.4f, 20.4f);  // dibaca GTA setiap frame
    frames(3);
    check(seat_at(554.0f, 246.0f, 20.4f), "the passenger seat button: left of GTA's car button, same size");
    for (int i = 0; i < 3; ++i)
    {
        T::IsReleased(T::WIDGET_SWAP_WEAPONS, NULL, 2);
        frame();
    }
    T::IsReleased(T::WIDGET_SWAP_WEAPONS, NULL, 2);
    check(seat_at(607.0f, 246.0f - up, 20.4f), "standing on a weapon pickup, GTA shows its swap button there: ours goes above the car button");
    frames(40);
    check(seat_at(554.0f, 246.0f, 20.4f), "off the pickup: back to the left");
    car->SetOriginAndScale(600.0f, 251.0f, 29.0f, 29.0f);  // telefon 3:2: butang besar
    frames(3);
    check(seat_at(538.0f, 251.0f, 29.0f), "big buttons (3:2 phones): further away, they do not touch");
    car->SetOriginAndScale(25.0f, 200.0f, 20.4f, 20.4f);
    frames(3);
    check(seat_at(25.0f, 200.0f - up, 20.4f), "the player moved the car button to the left edge: above it");
    car->SetOriginAndScale(25.0f, 40.0f, 20.4f, 20.4f);
    frames(3);
    check(seat_at(78.0f, 40.0f, 20.4f), "into the corner: right of it");
    float p[3];
    CHID::m_pInstance[0] = new CHIDJoystickXbox360("");
    const bool gamepad = game::passenger_button_place(p);
    CHID::m_pInstance[0] = NULL;
    check(!gamepad && game::passenger_button_place(p), "a gamepad is in use: no button; touch again: it is back");
}

// Server membekukan pemain: radar dan wang kekal (SA-MP PC), butang lain hilang
static void frozen()
{
    CPad *pad = CPad::GetPad(0);
    CWidget *radar = T::GetWidget(T::WIDGET_RADAR), *money = T::GetWidget(T::WIDGET_PLAYER_INFO), *attack = T::GetWidget(T::WIDGET_ATTACK);
    bool menu = false, stats = false;
    const auto run = [&](int n, bool selecting) {
        menu = stats = false;
        while (n-- > 0)
        {
            game::textdraw_select_frame(selecting);
            frame();
            menu = pad->GetEscapeJustDown() || menu;  // GTA: setiap frame, dan ia juga yang menghidupkan radar
            T::IsTouched(T::WIDGET_PLAYER_INFO, NULL, 1);  // Idle
            T::IsTouched(T::WIDGET_ATTACK, NULL, 1);
            stats = pad->GetDisplayVitalStats(Own) || pad->CycleWeaponLeftJustDown() || stats;
        }
    };
    const auto shown = [&](bool r, bool m, bool a) {
        const bool right = radar->GetEnabled() == r && money->GetEnabled() == m && attack->GetEnabled() == a;
        if (!right)
            printf("     radar %d money %d attack %d\n", radar->GetEnabled(), money->GetEnabled(), attack->GetEnabled());
        return right;
    };
    run(5, false);
    check(shown(true, true, true), "a player who can walk sees radar, money and buttons");
    pad->DisablePlayerControls = 0x20;  // CPlayerInfo::MakePlayerSafe
    run(5, false);
    check(shown(true, true, false), "frozen by the server: radar and money stay, the buttons go");
    Fingers[0].at = CVector2D(radar->m_RectScreen.GetCenter().x, radar->m_RectScreen.GetCenter().y);
    Fingers[0].down = true, run(5, false);
    Fingers[0].down = false, run(1, false);
    check(menu, "a tap on the radar still opens the menu");
    Fingers[0].at = CVector2D(money->m_RectScreen.GetCenter().x, money->m_RectScreen.GetCenter().y);
    Fingers[0].down = true, run(90, false);
    check(!stats, "a finger on the weapon icon does nothing");
    Fingers[0].down = false, run(3, false);
    run(5, true);
    check(shown(false, false, false), "choosing a TextDraw while frozen: all of it goes, like SA-MP PC");
    run(5, false);
    check(shown(true, true, false), "after it: back");
    pad->DisablePlayerControls = 0;
    run(5, false);
    check(shown(true, true, true) && !(radar->GetFlags() & WIDGET_FLAG_ENABLED_IN_CUTSCENE), "walking again");
    pad->DisablePlayerControls = 0x80;
    run(5, false);
    check(shown(false, false, false), "GTA's own cutscene control still hides them");
    pad->DisablePlayerControls = 0;
    frames(5);
}

int main()
{
    LogShown = getenv("MC_LOG") != NULL;
    start_game();
    make_buttons();
    frames(20);
    parachute();
    server_animation();
    script_animation();
    drink();
    passenger();
    frozen();
    printf("%d failed\n", Failed);
    return Failed != 0;
}
