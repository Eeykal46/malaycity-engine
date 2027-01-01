// C++, tools/gta_harness/pc_controls_check.cpp, Linux x86_64 (dibina oleh run.sh dengan MC_PC_CONTROLS).
// Kawalan PC dari hujung ke hujung atas kod GTA SEBENAR: kekunci dan tetikus SDL -> platform/shared/oswrapper/os_input.inl +
// platform/pc/cpp/os_mouse.inl -> LIBInput -> CControllerConfigManager -> CPad + pintu (source/controls) -> ped, kamera dan kenderaan
// GTA, dan kekunci dalam sync SA-MP (bit sama dengan SA-MP PC). Satu frame ikut turutan CGame::Process.
// Keluar 1 kalau ada yang gagal.
#include "platform/pc/cpp/key_bindings.h"

#define protected public
#define private public
#define HARNESS_REAL_EXPLOSIONS
#include "tools/gta_harness/vehicles.h"
#include "tools/gta_harness/real_data.h"

#include "Code/Core/Fire.h"
#include "Code/Objects/BreakObject.h"
#include "Code/Renderer/glass.h"
#include "Code/Weapons/ProjectileInfo.h"
#include "source/doors/mc_doors.h"
#include "tools/gta_harness/weapons.h"

#include "source/controls/pc_options.h"
#include "source/samp/core/network.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Control/gamelogic.h"
#include "Code/Core/controllerconfig.h"
#include "Code/Core/Pad.h"
#include "Code/Effects/fxSystem.h"
#include "Code/FrontEnd/HID.h"
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/FrontEnd/MobileMenuMap.h"
#include "Code/FrontEnd/MobileSettings.h"
#include "Code/FrontEnd/Radar.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/Objects/ObjectData.h"
#include "Code/Pipes/CustomBuildingRenderer.h"
#include "Code/Renderer/sprite2d.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskCar.h"
#define class struct  // m_pJetPackClump tiada label akses
#include "Code/Task/TaskJumpFall.h"
#undef class
#include "Code/Vehicles/WaterLevel.h"
#include "Code/Weapons/Weapon.h"
#include "Code/skeleton/skeleton.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_event/nv_event.h"

#include <SDL.h>

#include <chrono>
#include <cmath>
#include <set>
#include <vector>

// ---- pembungkus PC: susunan yang sama dengan os_wrapper.inl
#define MC_MOUSE
int windowSize[2] = {1920, 1080};
static SDL_atomic_t TouchEvents;
static SDL_Window *Window = (SDL_Window *)&windowSize;
extern "C" void mc_log(const char *, ...)
{
}
double OS_TimeAccurate()
{
    return CTimer::m_snTimeInMilliseconds / 1000.0;
}
unsigned int OS_ScreenGetWidth()
{
    return windowSize[0];
}
unsigned int OS_ScreenGetHeight()
{
    return windowSize[1];
}
#include "platform/pc/cpp/mc_pc.h"

#include "OSWrapper/OS_AND/ANDGamepad.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBInput.cpp"
#include "platform/shared/oswrapper/os_input.inl"
#include "platform/pc/cpp/os_mouse.inl"

// ---- lapisan UI palsu (mc_pc_ui.cpp): apa yang halaman terima, dan apa yang ia mahu
static bool PageUsesEscape, PageUnderMouse, EscapeLeft, SpaceHeld;
static int PagePointer;  // sebab yang sama dengan mc_pc_ui.cpp: 1 sentiasa, 2 menu server, 3 editor objek
static int PageGot;  // T, TAB dan ESC
extern "C" int mc_pc_ui_key(int, int meaning, int down)
{
    if (mc_samp_panel_open() || (meaning != SDL_SCANCODE_T && meaning != SDL_SCANCODE_TAB && meaning != SDL_SCANCODE_ESCAPE))
        return 0;
    PageGot += down;
    EscapeLeft = EscapeLeft || (down && meaning == SDL_SCANCODE_ESCAPE && !PageUsesEscape);
    return meaning != SDL_SCANCODE_TAB;
}
static McPcOptions Chosen = {40, 100, 100, 0, 1, 0};  // launcher
static int Kept;
static int WindowNow[3] = {1920, 1080, 1};  // SDL_pc.cpp: lebar, tinggi, seluruh skrin
extern "C" int mc_pc_window_now(int *width, int *height)
{
    *width = WindowNow[0], *height = WindowNow[1];
    return WindowNow[2];
}
extern "C" const McPcOptions *mc_pc_options(void)
{
    return &Chosen;
}
extern "C" void mc_pc_options_changed(const McPcOptions *now)
{
    Chosen = *now;
    Kept++;
}
extern "C" int mc_pc_ui_escape(void)
{
    const bool left = EscapeLeft;
    EscapeLeft = false;
    return left;
}
extern "C" int mc_pc_ui_mouse(const SDL_Event *)
{
    return PageUnderMouse && !SDL_GetRelativeMouseMode();
}
extern "C" int mc_pc_ui_pointer(int game_looks)
{
    return PagePointer == 2 ? !game_looks : PagePointer == 3 ? !SpaceHeld : PagePointer;
}
static struct
{
    float x;
    int held, pressed;
} EditorMouse;  // editor objek: mc_samp_pointer terakhir, dan berapa kali butang ditekan
extern "C" void mc_samp_pointer(float x, float, int held)
{
    EditorMouse.pressed += held && !EditorMouse.held;
    EditorMouse.x = x, EditorMouse.held = held;
}
extern "C" void mc_pc_ui_frame(void)
{
}
extern "C" Uint32 SDL_GetTicks(void)
{
    return CTimer::m_snTimeInMilliseconds;
}

static bool Focus = true, Captured, Shortcuts = true;
extern "C" int SDL_AtomicAdd(SDL_atomic_t *a, int v)
{
    const int before = a->value;
    a->value += v;
    return before;
}
extern "C" SDL_bool SDL_GetRelativeMouseMode(void)
{
    return Captured ? SDL_TRUE : SDL_FALSE;
}
extern "C" int SDL_SetRelativeMouseMode(SDL_bool on)
{
    Captured = on != SDL_FALSE;
    return 0;
}
extern "C" Uint32 SDL_GetWindowFlags(SDL_Window *)
{
    return Focus ? SDL_WINDOW_INPUT_FOCUS : 0;
}
extern "C" void mc_pc_shortcuts(int game_in_front)
{
    Shortcuts = !game_in_front;
}
void OS_ApplicationEvent(OSEventType, void *)
{
}
// ---- gamepad palsu
static bool PadButton[SDL_CONTROLLER_BUTTON_MAX];
static float PadAxis[SDL_CONTROLLER_AXIS_MAX];
extern "C" Uint8 SDL_GameControllerGetButton(SDL_GameController *, SDL_GameControllerButton button)
{
    return PadButton[button];
}
extern "C" Sint16 SDL_GameControllerGetAxis(SDL_GameController *, SDL_GameControllerAxis axis)
{
    return (Sint16)(PadAxis[axis] * 32767.0f);
}
void CRadar::RequestMapSection(int32, int32)  // tiada gambar di sini
{
}
void CSprite2d::SetTexture(char *)
{
    mpTexture = NULL;
}
void CSprite2d::SetTexture(char *, char *)
{
    mpTexture = NULL;
}

// ---- teras SA-MP
namespace std
{
namespace chrono
{
inline namespace _V2
{
steady_clock::time_point steady_clock::now() noexcept  // jam jambatan = jam game
{
    return time_point(duration((int64_t)CTimer::m_snTimeInMilliseconds * 1000000));
}
}  // namespace _V2
}  // namespace chrono
}  // namespace std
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
namespace game
{
void head_look_local(uint32)  // ped ujian tiada tulang
{
}
void head_look_remote(uint16_t, CPed *, uint32)
{
}
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return 1;
}
static bool Panel;  // panel mcui (chat) terbuka
extern "C" int mc_samp_panel_open(void)
{
    return Panel;
}

// ---- tiada bunyi, kesan, tekstur, laut
void CAudioEngine::ReportCollision(CEntity *, CEntity *, UInt8, UInt8, CVector &, CVector *, float, float, Bool8, Bool8)
{
}
void CAudioEngine::ReportWeaponEvent(int32, eWeaponType, CPhysical *)
{
}
void CAudioEngine::ReportFrontendAudioEvent(tAudioEvent, float, float)
{
}
void FxSystem_c::AddParticle(RwV3d *, RwV3d *, float, FxPrtMult_c *, float, float, float, bool8)
{
}
void FxSystem_c::AddParticle(RwMatrix *, RwV3d *, float, FxPrtMult_c *, float, float, float, bool8)
{
}
void CAnimManager::AddAnimBlockRef(int32)
{
}
void CAnimManager::RemoveAnimBlockRef(int32)
{
}
void CBaseModelInfo::AddTexDictionaryRef()
{
}
void CBaseModelInfo::RemoveRef()  // jetpack: klump ujian tak kenal modelnya
{
}
RpAtomic *CVehicle::CreateUpgradeAtomic(CBaseModelInfo *, const UpgradePosnDesc *, RwFrame *, bool)
{
    return NULL;
}
RwBool CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic *)
{
    return FALSE;
}
bool8 SurfaceInfos_c::CanClimb(uint32)  // data/surfinfo.dat tiada
{
    return true;
}
static bool Sea;  // laut di x < 0, aras 0
bool CWaterLevel::GetWaterLevelNoWaves(float x, float, float, float *level, float *big, float *small)
{
    if (!Sea || x > 0.0f)
        return false;
    *level = 0.0f;
    if (big)
        *big = 0.0f;
    if (small)
        *small = 0.0f;
    return true;
}
void CCamera::ImproveNearClip(CVehicle *, CPed *, CVector *, CVector *)  // baca rangka ped
{
}
bool CPedIK::PointGunInDirection(float, float, bool, float)  // tiada tulang: lengan sentiasa sampai ke sasaran
{
    return true;
}
void CTaskSimpleCarDrive::ProcessBopping(CPed *, bool8)  // kepala ikut irama radio
{
}
static AnimBlendFrameData Bones[MAX_PED_NODES];
RpHAnimHierarchy *GetAnimHierarchyFromSkinClump(RpClump *)
{
    static RwMatrix bone;
    static RpHAnimHierarchy skeleton;
    bone.right.x = bone.up.y = bone.at.z = 1.0f;
    bone.pos = Own->GetPosition();
    skeleton.pMatrixArray = &bone;
    return &skeleton;
}
RwInt32 RpHAnimIDGetIndex(RpHAnimHierarchy *, RwInt32)
{
    return 0;
}
RwMatrix *RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy *h)
{
    return h->pMatrixArray;
}

// ---- papan kekunci dan tetikus palsu: SDL ingat kekunci yang ditekan
static bool Down[SDL_NUM_SCANCODES];
static void key(SDL_Scancode code, bool down)
{
    if (Down[code] == down)
        return;
    Down[code] = down;
    SpaceHeld = Down[SDL_SCANCODE_SPACE];
    SDL_KeyboardEvent e = {};
    e.state = down ? SDL_PRESSED : SDL_RELEASED;
    e.keysym.scancode = code;
    e.keysym.sym = 'a';
    SendKey(e);
}
extern "C" void SDL_ResetKeyboard(void)
{
    for (int i = 0; i < SDL_NUM_SCANCODES; i++)
        if (Down[i])
            key((SDL_Scancode)i, false);
}
static void mouse_button(int which, bool down)
{
    SDL_Event e = {};
    e.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    e.button.button = (Uint8)which;
    MouseEvent(e);
}
static void mouse_move(int x, int y)
{
    SDL_Event e = {};
    e.type = SDL_MOUSEMOTION;
    e.motion.xrel = x;
    e.motion.yrel = y;
    MouseEvent(e);
}
static void mouse_wheel(int up)
{
    SDL_Event e = {};
    e.type = SDL_MOUSEWHEEL;
    e.wheel.y = up;
    MouseEvent(e);
}

static CPlayerPed *me()
{
    return (CPlayerPed *)Own;
}
static CPedIntelligence *mind()
{
    return Own->GetPedIntelligence();
}

// ---- satu frame: CGame::Process
static float FrameMs = 16.0f;
static mcsamp::OnFoot Foot;    // sync terakhir
static game::InCar Driving;
static game::Passenger Riding;
static game::KeyEdges Pressed;  // dikumpul sampai dibaca
static bool MenuOpen;           // menu server nampak
static struct
{
    int up, down, pick, exit;
} Menu;
static uint16_t Keys;
static uint8_t Extra;           // 1 Y, 2 N, 3 H
static void frame()
{
    ReleaseKeys();
    UpdateInputMode();
    AND_GamepadUpdate();
    LIB_InputUpdate(1);
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += (uint32)FrameMs;  // jam GTA membuang pecahannya
    CTimer::ms_fTimeStep = 50.0f * FrameMs / 1000.0f;
    CTimer::m_FrameCounter++;
    // mc_samp_every_frame
    uint8_t weapon = 0;
    Keys = 0;
    if (game::local_onfoot(Foot))
        Keys = Foot.keys, weapon = Foot.weapon;
    else if (game::local_incar(Driving))
        Keys = Driving.keys, weapon = Driving.weapon;
    else if (game::local_passenger(Riding))
        Keys = Riding.keys, weapon = Riding.weapon;
    Extra = weapon >> 6;
    game::KeyEdges now;
    game::key_edges(now);
    Pressed.stop |= now.stop;
    Pressed.passenger |= now.passenger;
    Pressed.drive_by |= now.drive_by;
    if (MenuOpen)
    {
        game::MenuKeys k;
        game::menu_keys(k);
        Menu.up += k.move < 0, Menu.down += k.move > 0, Menu.pick += k.pick, Menu.exit += k.exit;
    }

    CPad::UpdatePads();
    CTouchInterface::Clear();
    CHID::Update();
    for (int i = 0; i < MAX_PED_NODES; ++i)
        Own->m_aPedFrames[i] = &Bones[i];
    feet(Own, 1000);
    Own->m_extractedVelocity *= FrameMs / 1000.0f;
    CWeapon::UpdateWeapons();
    CWorld::Process();
    TheCamera.Process();
    CWorld::ProcessPedsAfterPreRender();  // masa melukis: task senjata menembak di sini
    CTouchInterface::Update();
    CHID::CheckForInputChange();
}
static void frames(int n)
{
    while (n-- > 0)
        frame();
}
static void seconds(float s)
{
    frames((int)(s * 1000.0f / FrameMs));
}
static void tap(SDL_Scancode code, int hold = 4)
{
    key(code, true), frames(hold), key(code, false), frames(2);
}
static const char *key_text()
{
    static char s[64];
    snprintf(s, sizeof(s), "keys %u extra %u", Keys, Extra);
    return s;
}

// ---- alat baca
static CCam &cam()
{
    return TheCamera.Cams[TheCamera.ActiveCam];
}
static float yaw()
{
    return std::atan2(cam().Front.y, cam().Front.x);
}
static float turned(float from)  // kiri positif
{
    return std::remainder(yaw() - from, 6.2831853f);
}
static CVector2D forward()
{
    CVector2D f(cam().Front.x, cam().Front.y);
    f.Normalise();
    return f;
}
static float went(const CVector &from, const CVector2D &way)
{
    const CVector d = Own->GetPosition() - from;
    return d.x * way.x + d.y * way.y;
}
static int FirstButton = -1;
static int touch_buttons()  // butang skrin yang akan dilukis (CTouchInterface::DrawAll)
{
    int n = 0;
    for (int i = 0; i < CTouchInterface::NUM_WIDGETS; ++i)
    {
        CWidget *w = CTouchInterface::GetWidget((CTouchInterface::WidgetIDs)i);
        if (!w || w->m_Color.alpha == 0 || i == CTouchInterface::WIDGET_RADAR || i == CTouchInterface::WIDGET_PLAYER_INFO)
            continue;
        const bool replaced = CHID::Replaces(w->GetHIDMapping());
        if (replaced && (!(w->m_nFlags & WIDGET_FLAG_RENDER_WHEN_IMPLEMENT_HID) || (mc_keyboard_pad() && w->IsButton())))
            continue;
        if (n++ == 0)
            FirstButton = i;
    }
    return n;
}
static bool hud(CTouchInterface::WidgetIDs id)
{
    CWidget *w = CTouchInterface::GetWidget(id);
    return w && !(CHID::Replaces(w->GetHIDMapping()) && !(w->m_nFlags & WIDGET_FLAG_RENDER_WHEN_IMPLEMENT_HID));
}

static void walking()
{
    printf("---- on foot\n");
    frames(3);
    check(CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD, "PC starts with keyboard controls, no key needed");
    check(Captured, "the mouse belongs to the game");
    check(!Shortcuts, "the Windows Shift popup is off while the game is in front");
    seconds(1.0f);
    check(touch_buttons() == 0, "no touch button is drawn (%d)", touch_buttons());
    check(hud(CTouchInterface::WIDGET_RADAR) && hud(CTouchInterface::WIDGET_PLAYER_INFO), "radar and health stay on screen");

    CVector from = Own->GetPosition();
    CVector2D way = forward();
    key(SDL_SCANCODE_W, true);
    seconds(1.5f);
    check(went(from, way) > 3.0f && Own->GetMoveState() == PEDMOVE_RUN, "W runs forward (%.1f m, state %d)", went(from, way), Own->GetMoveState());
    check(Foot.ud == (uint16_t)-128 && Foot.lr == 0 && Keys == 0, "W for the server: up, no key (%d %d, %s)", (int16_t)Foot.lr, (int16_t)Foot.ud, key_text());
    key(SDL_SCANCODE_LALT, true);
    seconds(1.0f);
    check(std::fabs(Own->m_vecMoveSpeed.Magnitude() * 50.0f - 1.4f) < 0.1f && Keys == 1024, "ALT walks, KEY_WALK as long as it is held (%.1f m/s, %s)",
          Own->m_vecMoveSpeed.Magnitude() * 50.0f, key_text());
    key(SDL_SCANCODE_LALT, false);
    key(SDL_SCANCODE_SPACE, true);
    seconds(1.0f);
    check(Own->GetMoveState() == PEDMOVE_SPRINT && Keys == 8, "SPACE sprints while it is held (state %d, %s)", Own->GetMoveState(), key_text());
    key(SDL_SCANCODE_SPACE, false);
    seconds(0.5f);
    check(Own->GetMoveState() == PEDMOVE_RUN && Keys == 0, "SPACE let go: running again (state %d, %s)", Own->GetMoveState(), key_text());
    key(SDL_SCANCODE_LSHIFT, true), frames(3);
    check(mind()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_JUMP) != NULL && Keys == 32, "left SHIFT jumps (%s)", key_text());
    key(SDL_SCANCODE_LSHIFT, false);
    key(SDL_SCANCODE_W, false);
    seconds(4.0f);  // melompat dan mendarat
    check(Own->GetMoveState() == PEDMOVE_STILL, "W let go: stands still (state %d)", Own->GetMoveState());
    from = Own->GetPosition(), way = forward();
    key(SDL_SCANCODE_S, true);
    seconds(1.5f);
    check(went(from, way) < -3.0f, "S comes towards the camera (%.1f m)", went(from, way));
    key(SDL_SCANCODE_S, false);
    seconds(1.0f);
    from = Own->GetPosition(), way = CVector2D(forward().y, -forward().x);
    key(SDL_SCANCODE_RIGHT, true);
    seconds(1.0f);
    check(went(from, way) > 1.5f && Foot.lr == 128, "the right arrow is D (%.1f m, %d)", went(from, way), (int16_t)Foot.lr);
    key(SDL_SCANCODE_RIGHT, false);
    seconds(1.0f);

    tap(SDL_SCANCODE_C);
    seconds(0.5f);
    check(Own->m_nPedFlags.bIsDucking, "C crouches");
    tap(SDL_SCANCODE_C);
    seconds(0.7f);
    check(!Own->m_nPedFlags.bIsDucking, "C again stands up");
    key(SDL_SCANCODE_C, true), seconds(1.0f);
    check(Keys == 2, "KEY_CROUCH as long as C is held (%s)", key_text());
    key(SDL_SCANCODE_C, false), seconds(0.5f);
    check(Keys == 0, "and not after it, although he still crouches (%s)", key_text());
    key(SDL_SCANCODE_SPACE, true), key(SDL_SCANCODE_W, true), seconds(0.7f);
    check(!Own->m_nPedFlags.bIsDucking, "running stands up from a crouch");
    key(SDL_SCANCODE_SPACE, false), key(SDL_SCANCODE_W, false), seconds(1.0f);
}

// Halaman UI dahulu, kemudian game: T, TAB, ESC dan penunjuk tetikus
static void page()
{
    printf("---- the page of the interface\n");
    PageGot = 0;
    bool typed = false;
    key(SDL_SCANCODE_T, true);
    for (int i = 0; i < 10; ++i)
        frame(), typed = typed || LIB_KeyboardState(KK_T) == OSPS_ButtonDown;
    key(SDL_SCANCODE_T, false), frames(3);
    check(PageGot == 1 && !typed, "T is for the page only (%d)", PageGot);
    key(SDL_SCANCODE_TAB, true), frames(4);
    check(PageGot == 2 && Keys == 1, "TAB is for the page, and still KEY_ACTION for the server (%d, %s)", PageGot, key_text());
    key(SDL_SCANCODE_TAB, false), frames(3);
    for (const bool used : {true, false})
    {
        PageUsesEscape = used;
        int menu = 0;  // CPad: ESC dilepas = menu jeda
        key(SDL_SCANCODE_ESCAPE, true);
        for (int i = 0; i < 20; ++i)
        {
            if (i == 2)
                key(SDL_SCANCODE_ESCAPE, false);
            frame();
            menu += LIB_KeyboardState(KK_ESCAPE) == OSPS_ButtonReleased;
        }
        if (used)
            check(menu == 0, "ESC that closes a panel of the page does not open the pause menu (%d)", menu);
        else
            check(menu == 1, "ESC with nothing open reaches the game once (%d)", menu);
    }
    PagePointer = 1, PageUnderMouse = true;
    frames(2);
    check(!Captured, "class selection, player list: the mouse pointer is free");
    mouse_button(SDL_BUTTON_LEFT, true), frames(3);
    check(Keys == 0, "a click on the page is no shot (%s)", key_text());
    mouse_button(SDL_BUTTON_LEFT, false), frames(2);
    PageUnderMouse = false;
    EditorMouse = {};
    mouse_button(SDL_BUTTON_LEFT, true), frames(3);
    check(Keys == 0 && EditorMouse.held == 1, "beside it neither: the pointer is no gun (%s)", key_text());
    mouse_button(SDL_BUTTON_LEFT, false), frames(3);
    check(EditorMouse.pressed == 1 && !EditorMouse.held, "the object editor sees it instead (%d)", EditorMouse.pressed);
    PagePointer = 0;
    frames(2);
    check(Captured && EditorMouse.x < 0, "and afterwards the mouse turns the camera again");
    mouse_button(SDL_BUTTON_LEFT, true), frames(3);
    check(Keys == 4, "and shoots (%s)", key_text());
    PagePointer = 1, frames(2);
    mouse_button(SDL_BUTTON_LEFT, false), frames(3);
    check(Keys == 0, "a button held while a panel opens is released (%s)", key_text());
    PagePointer = 0;
    seconds(3.0f);  // tumbukan tadi: dia berdiri dalam gaya bertumbuk dahulu

    // editor objek: pemain masih berjalan, SPACE ditahan = pandang keliling
    PagePointer = 3, frames(3);
    check(!Captured, "object editor: the pointer is free");
    const CVector from = Own->GetPosition();
    key(SDL_SCANCODE_W, true), seconds(1.0f), key(SDL_SCANCODE_W, false);
    check(dist(from, Own->GetPosition()) > 1.0f, "the player can walk meanwhile (%.1f m)", dist(from, Own->GetPosition()));
    seconds(0.5f);
    const float before = yaw();
    key(SDL_SCANCODE_SPACE, true), frames(3);
    const bool caught = Captured;
    for (int i = 0; i < 10; ++i)
        mouse_move(-20, 0), frame();
    key(SDL_SCANCODE_SPACE, false), frames(3);
    check(caught && std::fabs(turned(before)) > 0.05f && !Captured, "SPACE held: the mouse turns the camera, then the pointer is back (%.2f)", turned(before));
    PagePointer = 0;
    seconds(0.5f);
}

// Menu server: baris, pilih, keluar dari pad (game::menu_keys), dan bila tetikus jadi penunjuk
static void menu(const char *where, SDL_Scancode pick, SDL_Scancode up, SDL_Scancode down)
{
    MenuOpen = false, frames(3);
    Menu = {};
    key(pick, true), frames(2);
    MenuOpen = true, seconds(0.5f);
    check(!Menu.pick, "%s: a key held since before the menu picks nothing", where);
    key(pick, false), frames(3);
    tap(up), tap(down), tap(down);
    check(Menu.up == 1 && Menu.down == 2, "%s: one tap, one row (%d up, %d down)", where, Menu.up, Menu.down);
    Menu = {};
    key(down, true), seconds(1.0f), key(down, false), frames(3);
    check(Menu.down >= 6 && Menu.down <= 7, "%s: held, it moves on every 0.15 s (%d in a second)", where, Menu.down);
    tap(pick), tap(SDL_SCANCODE_F);
    check(Menu.pick == 1 && Menu.exit == 1, "%s: pick, exit (%d %d)", where, Menu.pick, Menu.exit);
    tap(SDL_SCANCODE_RETURN);
    check(Menu.exit == 2, "%s: ENTER leaves too", where);
    MenuOpen = false;
}

static void server_menu()
{
    printf("---- server menu\n");
    menu("on foot", SDL_SCANCODE_SPACE, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN);
    menu("on foot, W and S", SDL_SCANCODE_SPACE, SDL_SCANCODE_W, SDL_SCANCODE_S);
    PagePointer = 2, frames(3);
    check(Captured, "a player who can move keeps the mouse for the camera");
    mouse_button(SDL_BUTTON_LEFT, true), frames(3);
    check(Keys == 4, "and can shoot (%s)", key_text());
    mouse_button(SDL_BUTTON_LEFT, false), frames(3);
    game::set_controllable(false), frames(3);
    check(!Captured, "frozen by the server: the pointer is free for the menu");
    mouse_button(SDL_BUTTON_LEFT, true), frames(3);
    check(Keys == 0, "a click is no shot (%s)", key_text());
    mouse_button(SDL_BUTTON_LEFT, false), frames(3);
    menu("frozen", SDL_SCANCODE_SPACE, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN);
    game::set_controllable(true), frames(3);
    PagePointer = 0, seconds(0.5f);
}

// Kedai dan bengkel mod: skrip GTA telefon menunggu butang skrin STORE_*, dan kekunci PC menggantikannya macam GTA SA PC
static void shop_keys()
{
    printf("---- shops\n");
    const struct
    {
        SDL_Scancode code;
        bool accept, cancel;
        const char *what;
    } all[] = {{SDL_SCANCODE_SPACE, true, false, "SPACE picks and buys"},
               {SDL_SCANCODE_KP_ENTER, true, false, "ENTER of the number pad too"},
               {SDL_SCANCODE_F, false, true, "F goes back and leaves"},
               {SDL_SCANCODE_RETURN, false, true, "ENTER too"}};
    for (const auto &k : all)
    {
        key(k.code, true), frames(2);
        const bool accept = CHID::IsPressed(HID_MAPPING_ACCEPT, NULL), cancel = CHID::IsPressed(HID_MAPPING_CANCEL, NULL);
        key(k.code, false);
        bool accepted = false, cancelled = false;
        for (int i = 0; i < 3; ++i)
            frame(), accepted = accepted || CHID::IsReleased(HID_MAPPING_ACCEPT), cancelled = cancelled || CHID::IsReleased(HID_MAPPING_CANCEL);
        check(accept == k.accept && cancel == k.cancel && accepted == k.accept && cancelled == k.cancel, "%s", k.what);
    }
    seconds(0.5f);
}

static int MapClicks;
static float MapAt[2];
namespace mcsamp
{
void map_clicked(float x, float y)  // teras: RPC 119 OnPlayerClickMap
{
    MapClicks++;
    MapAt[0] = x, MapAt[1] = y;
}
}  // namespace mcsamp

static void click_map(int which, int x, int y, int drag = 0)
{
    SendMouseMove(x, y);
    const auto map = [] { frame(), CRadar::InitFrontEndMap(), Menu_MapUpdate(FrameMs / 1000.0f); };
    map(), mouse_button(which, true), map(), map();
    if (drag)
        SendMouseMove(x + drag, y), map();
    mouse_button(which, false), map(), map();
}

static void pause_map()
{
    printf("---- the map of the pause menu\n");
    gMobileMenu.MAP_OFFSET_X = 320.0f, gMobileMenu.MAP_OFFSET_Y = 224.0f, gMobileMenu.NEW_MAP_SCALE = 300.0f;
    const auto under_the_pointer = [] { return MapAt[0] == gMobileMenu.MAP_AREA_X && MapAt[1] == gMobileMenu.MAP_AREA_Y; };
    click_map(SDL_BUTTON_RIGHT, 960, 540);
    check(MapClicks == 1 && gMobileMenu.waypoint_blip && under_the_pointer(), "a right click puts the marker there, for the server too (%d, %.0f, %.0f)",
          MapClicks, MapAt[0], MapAt[1]);
    const float before = MapAt[0];
    click_map(SDL_BUTTON_RIGHT, 1200, 540);
    check(MapClicks == 1 && !gMobileMenu.waypoint_blip, "a second one takes it away, the server is not told (%d)", MapClicks);
    click_map(SDL_BUTTON_LEFT, 1200, 400);
    check(MapClicks == 2 && MapAt[0] != before && under_the_pointer(), "the left button does it too, somewhere else (%d, %.0f, %.0f)", MapClicks,
          MapAt[0], MapAt[1]);
    click_map(SDL_BUTTON_LEFT, 1200, 400, 90);
    check(MapClicks == 2 && gMobileMenu.waypoint_blip, "dragging the map is no click (%d)", MapClicks);
    click_map(SDL_BUTTON_RIGHT, 1200, 400);
    check(!gMobileMenu.waypoint_blip, "gone again");
    seconds(0.5f);
}

static float pitch()
{
    return std::asin(cam().Front.z);
}

static void looking()
{
    printf("---- the mouse turns the camera\n");
    seconds(0.5f);
    const float rate = 0.0025f * 2.5f * cam().FOV / 80.0f;  // GTA SA PC: 0.0025 setiap unit, kamera berjalan kaki 2.5 kali
    float from = yaw();
    mouse_move(100, 0), frame();
    check(std::fabs(turned(from) + 100.0f * rate) < 0.01f, "100 to the right turns it %.1f degrees in the same frame, like PC (%.1f)", 100.0f * rate * 57.3f,
          -turned(from) * 57.3f);
    from = yaw();
    seconds(1.0f);
    check(std::fabs(turned(from)) < 0.002f, "and it stays where the hand left it (%.2f degrees)", turned(from) * 57.3f);
    mouse_move(-100, 0), frame();
    check(std::fabs(turned(from) - 100.0f * rate) < 0.01f, "back to the left");
    float height = pitch();
    mouse_move(0, 20), frame();
    check(std::fabs(pitch() - height + 20.0f * rate) < 0.01f, "20 towards the hand looks down (%.1f degrees)", (pitch() - height) * 57.3f);
    mouse_move(0, -20), frame();
    check(std::fabs(pitch() - height) < 0.01f, "and up again");
    from = yaw();
    for (int i = 0; i < 10; ++i)
        mouse_move(7, 0), frame();
    check(std::fabs(turned(from) + 70.0f * rate) < 0.01f, "ten small moves are as far as one of the same length");

    from = yaw();
    key(SDL_SCANCODE_D, true), seconds(2.0f), key(SDL_SCANCODE_D, false);
    check(std::fabs(turned(from)) < 0.01f, "walking sideways does not turn it (%.1f degrees)", turned(from) * 57.3f);
    seconds(1.0f);

    // server membekukan pemain (TogglePlayerControllable 0): macam PC, kamera pun tak bergerak, tapi kekunci tetap sampai ke server
    from = yaw();
    game::set_controllable(false);
    frames(2);
    check(Captured, "frozen by the server: the mouse pointer stays away");
    CVector at = Own->GetPosition();
    key(SDL_SCANCODE_W, true), mouse_button(SDL_BUTTON_LEFT, true), mouse_move(300, 0), seconds(1.0f);
    check(std::fabs(turned(from)) < 0.002f && dist(at, Own->GetPosition()) < 0.05f, "frozen: no walking, no turning (%.1f degrees)", turned(from) * 57.3f);
    check(Keys == 4 && Foot.ud == (uint16_t)-128, "but the server still sees the keys, like PC (%s, up %d)", key_text(), (int16_t)Foot.ud);
    key(SDL_SCANCODE_W, false), mouse_button(SDL_BUTTON_LEFT, false);
    game::set_controllable(true);
    seconds(0.5f);
    check(std::fabs(turned(from)) < 0.002f, "free again: the camera does not jump (%.1f degrees)", turned(from) * 57.3f);

    // ALT + TAB
    Focus = false;
    mouse_button(SDL_BUTTON_RIGHT, true), frames(2);
    check(!Captured && Shortcuts, "another window in front: the pointer and the Shift popup are back");
    check(!CPad::GetPad(0)->NewState.RightShoulder1, "a held mouse button is let go");
    Focus = true;
    mouse_move(500, 0), frames(3);
    check(Captured && std::fabs(turned(from)) < 0.002f, "back in the game: no jump");

    // chat terbuka
    key(SDL_SCANCODE_W, true), frames(3);
    Panel = true;
    frames(3);
    check(!Captured && Foot.ud == 0, "the chat opens: the pointer is free, W is let go");
    mouse_move(500, 0), mouse_button(SDL_BUTTON_LEFT, true), frames(3), mouse_button(SDL_BUTTON_LEFT, false);
    Panel = false;
    Down[SDL_SCANCODE_W] = false;
    frames(3);
    check(Captured && std::fabs(turned(from)) < 0.002f && Keys == 0, "the chat closes: nothing of it reached the game");

    const int zoom = TheCamera.m_nPedZoom;
    int seen = 0;
    for (int i = 0; i < 3; ++i)
    {
        tap(SDL_SCANCODE_V);
        seen |= 1 << TheCamera.m_nPedZoom;
    }
    check(TheCamera.m_nPedZoom == zoom && seen == (1 << ZOOM_ONE | 1 << ZOOM_TWO | 1 << ZOOM_THREE), "V goes through the three distances and back (%x)", seen);

    float behind = yaw();
    mouse_button(SDL_BUTTON_MIDDLE, true), seconds(0.5f);
    check(std::fabs(std::fabs(turned(behind)) - 3.14159f) < 0.3f, "the middle button looks back (%.0f degrees)", turned(behind) * 57.3f);
    mouse_button(SDL_BUTTON_MIDDLE, false), seconds(0.5f);
    check(std::fabs(turned(behind)) < 0.05f, "and forward again");
}

static void give(uint8_t weapon, int ammo)
{
    game::clear_weapons();
    game::give_weapon(weapon, ammo);
    game::armed_weapon(weapon);
    seconds(0.5f);
}
static int ammo()
{
    return Own->GetWeapon()->m_nAmmoTotal;
}
static bool aims()
{
    return TheCamera.IsTargetingActive(me());
}

static void aiming()
{
    printf("---- aiming and shooting\n");
    give(24, 100);
    check(!aims() && ammo() == 100, "a Desert Eagle in the hand, not aimed");
    mouse_button(SDL_BUTTON_RIGHT, true), seconds(0.7f);
    check(aims() && cam().Mode == CCam::MODE_AIMWEAPON && mind()->GetTaskUseGun() && Keys == 128, "the right button aims as long as it is held (mode %d, %s)",
          cam().Mode, key_text());
    float from = yaw();
    const float rate = 0.0025f * 2.5f * cam().FOV / 80.0f;
    mouse_move(-60, 0), frame();
    check(std::fabs(turned(from) - 60.0f * rate) < 0.01f, "the mouse aims with the same speed (%.1f of %.1f degrees)", turned(from) * 57.3f, 60.0f * rate * 57.3f);
    mouse_move(60, 0), seconds(0.5f);
    mouse_button(SDL_BUTTON_LEFT, true), seconds(1.0f);
    const int left = ammo();
    check(left < 100 && Keys == (128 | 4), "the left button fires (%d bullets left, %s)", left, key_text());
    mouse_button(SDL_BUTTON_LEFT, false), seconds(1.5f);
    const int stopped = ammo();
    seconds(1.0f);
    check(ammo() == stopped && aims() && Keys == 128, "let go: no more shots, still aiming (%d, %s)", ammo(), key_text());
    mouse_button(SDL_BUTTON_RIGHT, false), seconds(0.7f);
    give(22, 100);  // pistol: boleh bergerak dan tunduk sambil membidik
    mouse_button(SDL_BUTTON_RIGHT, true), seconds(0.7f);
    CVector at = Own->GetPosition();
    CVector2D way = forward();
    key(SDL_SCANCODE_W, true), seconds(1.0f), key(SDL_SCANCODE_W, false);
    check(went(at, way) > 0.3f && aims(), "W steps forward while aiming (%.1f m)", went(at, way));
    seconds(0.5f);
    tap(SDL_SCANCODE_C), seconds(0.7f);
    check(Own->m_nPedFlags.bIsDucking && aims(), "C crouches while aiming");
    tap(SDL_SCANCODE_C), seconds(0.7f);
    check(!Own->m_nPedFlags.bIsDucking && aims(), "and stands up");
    mouse_button(SDL_BUTTON_RIGHT, false), seconds(0.7f);
    check(!aims() && cam().Mode == CCam::MODE_FOLLOWPED && !mind()->GetTaskUseGun() && Keys == 0, "let go: the gun goes down, the normal camera is back (mode %d, %s)",
          cam().Mode, key_text());
    const int hip = ammo();
    mouse_button(SDL_BUTTON_LEFT, true), seconds(0.7f), mouse_button(SDL_BUTTON_LEFT, false), seconds(1.5f);
    check(ammo() < hip && !aims(), "the left button alone fires from the hip (%d of %d)", ammo(), hip);
    key(SDL_SCANCODE_LCTRL, true), seconds(0.7f);
    const uint16_t control = Keys;
    key(SDL_SCANCODE_LCTRL, false), seconds(1.5f);
    check(control == 4, "left CTRL is the left button (keys %u)", control);

    printf("---- scope\n");
    give(34, 20);
    mouse_button(SDL_BUTTON_RIGHT, true), seconds(0.7f);
    check(cam().Mode == CCam::MODE_SNIPER && Keys == 128, "sniper: the right button looks through the scope (mode %d, %s)", cam().Mode, key_text());
    const float wide = cam().FOV;
    for (int i = 0; i < 6; ++i)
        mouse_wheel(1), frames(3);
    const float near = cam().FOV;
    check(near < wide - 1.0f, "the wheel zooms in (%.1f to %.1f)", wide, near);
    for (int i = 0; i < 12; ++i)
        mouse_wheel(-1), frames(3);
    check(cam().FOV > near + 1.0f, "and out (%.1f)", cam().FOV);
    from = yaw();
    const float scope = 0.0025f * 3.0f * cam().FOV / 80.0f;
    mouse_move(30, 0), frame();
    check(std::fabs(turned(from) + 30.0f * scope) < 0.01f, "the scope follows the hand (%.2f of %.2f degrees)", -turned(from) * 57.3f, 30.0f * scope * 57.3f);
    mouse_button(SDL_BUTTON_RIGHT, false), seconds(0.7f);
    check(cam().Mode == CCam::MODE_FOLLOWPED && !aims(), "let go: out of the scope (mode %d)", cam().Mode);

    printf("---- heavy weapons\n");
    CWeaponInfo::GetWeaponInfo(WEAPONTYPE_MINIGUN, WEAPONSKILL_STD)->m_nFlags |= WEAPONINFO_ONLYFREEAIM | WEAPONINFO_MOVEFIRE;  // macam data/weapon.dat
    give(38, 500);
    mouse_button(SDL_BUTTON_RIGHT, true), seconds(0.7f);
    check(aims() && cam().Mode == CCam::MODE_AIMWEAPON, "minigun: aimed over the shoulder, not from the eyes (mode %d)", cam().Mode);
    mouse_button(SDL_BUTTON_RIGHT, false), seconds(0.7f);
    give(35, 10);
    mouse_button(SDL_BUTTON_RIGHT, true), seconds(0.7f);
    check(cam().Mode == CCam::MODE_ROCKETLAUNCHER, "rocket launcher: from the eyes (mode %d)", cam().Mode);
    mouse_button(SDL_BUTTON_RIGHT, false), seconds(0.7f);
    check(cam().Mode == CCam::MODE_FOLLOWPED, "let go: normal camera (mode %d)", cam().Mode);

    printf("---- changing weapons\n");
    game::clear_weapons();
    game::give_weapon(24, 50);
    game::give_weapon(31, 100);
    game::armed_weapon(24);
    seconds(0.5f);
    const int pistol = Own->m_nCurrentWeapon;
    tap(SDL_SCANCODE_E), seconds(0.3f);
    check(Own->GetWeapon()->m_eWeaponType == WEAPONTYPE_M4, "E: the next weapon (%d)", Own->GetWeapon()->m_eWeaponType);
    tap(SDL_SCANCODE_Q), seconds(0.3f);
    check(Own->m_nCurrentWeapon == pistol, "Q: back (%d)", Own->GetWeapon()->m_eWeaponType);
    mouse_wheel(-1), seconds(0.3f);
    const int down = Own->GetWeapon()->m_eWeaponType;
    mouse_wheel(1), seconds(0.3f);
    check(down != WEAPONTYPE_DESERT_EAGLE && Own->GetWeapon()->m_eWeaponType == WEAPONTYPE_DESERT_EAGLE, "the wheel changes them too (%d, %d)", down,
          Own->GetWeapon()->m_eWeaponType);
    game::clear_weapons();
    seconds(0.3f);
}

// Paket 204 (GetPlayerTargetPlayer, GetPlayerTargetActor): tetikus tak mengunci, jadi orang di bawah penyasar
static void targets()
{
    printf("---- the person under the crosshair\n");
    give(24, 100);
    CVector from, to;
    TheCamera.Find3rdPersonCamTargetVector(8.0f, Own->GetPosition(), from, to);
    mouse_button(SDL_BUTTON_RIGHT, true), seconds(0.7f);
    check(aims() && game::local_target() == -1 && game::local_target_actor() == -1, "nobody there");
    TheCamera.Find3rdPersonCamTargetVector(8.0f, Own->GetPosition(), from, to);
    mcsamp::RemoteInfo r;
    r.id = 3;
    r.skin = 7;
    r.x = to.x, r.y = to.y, r.z = to.z;
    r.color = 0xFFFFFFFF;
    game::remote_create(r);
    frames(2);
    check(game::local_target() == 3 && game::local_target_actor() == -1 && !Own->GetWeaponLockOnTarget(), "a player (%d), without a lock", game::local_target());
    game::remote_destroy(3);
    frames(2);
    check(game::local_target() == -1, "he is gone (%d)", game::local_target());
    mcsamp::game::ActorInfo a;
    a.id = 9;
    a.skin = 211;
    a.pos[0] = to.x, a.pos[1] = to.y, a.pos[2] = to.z;
    a.health = 100.0f;
    game::actor_create(a);
    frames(2);
    check(game::local_target_actor() == 9 && game::local_target() == -1, "an actor (%d)", game::local_target_actor());
    mouse_button(SDL_BUTTON_RIGHT, false), seconds(0.3f);
    check(game::local_target_actor() == -1, "the gun goes down: nobody (%d)", game::local_target_actor());
    game::actor_destroy(9);
    game::clear_weapons();
    seconds(0.5f);
}

static void server_keys()
{
    printf("---- keys only the server uses\n");
    const struct
    {
        SDL_Scancode code;
        uint16_t keys;
        uint8_t extra;
        const char *name;
    } all[] = {
        {SDL_SCANCODE_Y, 0, 1, "Y: KEY_YES"},           {SDL_SCANCODE_N, 0, 2, "N: KEY_NO"},
        {SDL_SCANCODE_H, 0, 3, "H: KEY_CTRL_BACK"},     {SDL_SCANCODE_TAB, 1, 0, "TAB: KEY_ACTION"},
        {SDL_SCANCODE_F, 16, 0, "F: KEY_SECONDARY_ATTACK"}, {SDL_SCANCODE_RETURN, 16, 0, "ENTER: KEY_SECONDARY_ATTACK"},
        {SDL_SCANCODE_KP_4, 8192, 0, "numpad 4: KEY_ANALOG_LEFT"}, {SDL_SCANCODE_KP_6, 16384, 0, "numpad 6: KEY_ANALOG_RIGHT"},
    };
    for (const auto &k : all)
    {
        key(k.code, true), seconds(1.0f);
        const uint16_t keys = Keys;
        const uint8_t extra = Extra;
        key(k.code, false), frames(3);
        check(keys == k.keys && extra == k.extra && Keys == 0 && Extra == 0, "%s for the whole second, gone after it (%u %u)", k.name, keys, extra);
    }
    Pressed = game::KeyEdges();
    tap(SDL_SCANCODE_F);
    check(Pressed.stop && !Pressed.passenger && !Pressed.drive_by, "F ends a dance, a call, a drink");
    Pressed = game::KeyEdges();
    tap(SDL_SCANCODE_G);
    check(!Pressed.stop && Pressed.passenger && !Pressed.drive_by, "G gets in as a passenger");
    Pressed = game::KeyEdges();
    tap(SDL_SCANCODE_H);
    check(!Pressed.stop && !Pressed.passenger && !Pressed.drive_by, "H on foot starts no drive-by");
    key(SDL_SCANCODE_F11, true), frames(3), key(SDL_SCANCODE_F11, false), key(SDL_SCANCODE_F12, true), frames(3), key(SDL_SCANCODE_F12, false), frames(3);
    check(CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD && CHID::bAllowKeyboardInstance, "F11 and F12 do not switch Rockstar's touch mode on");
}

// ---- kenderaan
static CVehicle *Car;
static uint16_t NextId = 1;
static int RealData;  // berapa kenderaan guna angka handling.cfg sebenar (GTA_DATA)
static void kinds()
{
    handling(MODEL_INFERNUS, VEHICLE_TYPE_CAR, VT_INFERNUS, 1400.0f, 2725.0f);
    handling(MODEL_COPCARLA, VEHICLE_TYPE_CAR, VT_POLICE_LS, 1600.0f, 4500.0f);
    handling(MODEL_FORKLIFT, VEHICLE_TYPE_CAR, VT_FORKLIFT, 1000.0f, 1500.0f);
    handling(MODEL_TOWTRUCK, VEHICLE_TYPE_CAR, VT_TOWTRUCK, 3500.0f, 12000.0f);
    handling(MODEL_DOZER, VEHICLE_TYPE_CAR, VT_DOZER, 10000.0f, 35000.0f);
    handling(MODEL_RHINO, VEHICLE_TYPE_CAR, VT_RHINO, 25000.0f, 250000.0f);
    handling(MODEL_POLMAV, VEHICLE_TYPE_HELI, VT_POLICEMAV, 4500.0f, 26343.0f)->mFlags = MF_IS_HELI;
    handling(MODEL_STUNT, VEHICLE_TYPE_PLANE, VT_STUNT, 5000.0f, 24000.0f);
    handling(MODEL_RUSTLER, VEHICLE_TYPE_PLANE, VT_RUSTLER, 5000.0f, 24000.0f);
    handling(MODEL_HYDRA, VEHICLE_TYPE_PLANE, VT_HYDRA, 9000.0f, 48000.0f);
    handling(MODEL_HUNTER, VEHICLE_TYPE_HELI, VT_HUNTER, 10000.0f, 150000.0f)->mFlags = MF_IS_HELI;  // Hydra baca titik tolakan modelnya
    for (const auto &two : {std::make_pair(MODEL_NRG500, false), std::make_pair(MODEL_BMX, true)})
    {
        const bool bmx = two.second;
        const tVehicleType id = bmx ? VT_BMX : VT_NRG500;
        handling(two.first, bmx ? VEHICLE_TYPE_BMX : VEHICLE_TYPE_BIKE, id, bmx ? 100.0f : 400.0f, bmx ? 39.0f : 200.0f);
        // badan sebesar motosikal (kotak lalai = kereta 2 x 5 m: hujungnya cecah jalan bila hidung naik)
        CModelInfo::GetModelInfo(two.first)->SetColModel(box_model(CVector(-0.25f, -1.0f, -0.35f), CVector(0.25f, 1.0f, 0.5f)), false);
        tBikeHandlingData *b = mod_HandlingManager.GetBikePointer(id);
        memset((void *)b, 0, sizeof(*b));
        b->nVehicleID = id;
        b->fLeanFwdCOMMult = 0.3f, b->fLeanFwdForceMult = 0.1f, b->fLeanBakCOMMult = 0.3f, b->fLeanBakForceMult = 0.1f;
        b->fMaxBankAngle = 50.0f, b->fFullAnimAngle = 40.0f, b->fDesLeanReturnFrac = 0.95f, b->fSpeedSteerFrac = 0.6f;
        b->fSlippySpeedSteerMult = 0.5f, b->fNoRiderCOMz = 0.1f, b->fWheelieBalancePoint = 30.0f, b->fStoppieBalancePoint = -35.0f;
        b->fWheelieSteerMult = -0.01f, b->fRearBalanceMult = 0.7f, b->fFrontBalanceMult = 0.6f;
        mod_HandlingManager.ConvertBikeDataToGameUnits(b);
    }
    handling(MODEL_SPEEDER, VEHICLE_TYPE_BOAT, VT_SPEEDER, 2200.0f, 20210.0f);
    CModelInfo::GetModelInfo(MODEL_SPEEDER)->SetColModel(box_model(CVector(-1.6f, -4.5f, -0.7f), CVector(1.6f, 4.5f, 1.1f)), false);  // badan sebesar bot laju
    // angka buatan (bukan data game) yang cukup untuk terbang dan belayar di CI; GTA_DATA menggantikannya dengan yang sebenar
    tFlyingHandlingData *heli = mod_HandlingManager.GetFlyingPointer(VT_POLICEMAV), *plane = mod_HandlingManager.GetFlyingPointer(VT_RUSTLER);
    heli->fYawMult = -0.0006f, heli->fYawStabilise = 0.005f, heli->fSideSlipMult = 0.03f, heli->fRollMult = 0.0011f, heli->fRollStabilise = 1.4f;
    heli->fPitchMult = 0.0011f, heli->fPitchStabilise = 1.4f, heli->fFormLiftMult = 0.6f, heli->fAttackLiftMult = 0.002f, heli->fWindMult = 0.2f;
    heli->fMoveRes = 0.998f, heli->vecTurnRes = CVector(0.99f, 0.99f, 0.995f), heli->vecSpeedRes = CVector(2.0f, 2.0f, 8.0f);
    plane->fThrustFallOff = 0.3f, plane->fYawMult = -0.0001f, plane->fYawStabilise = 0.004f, plane->fSideSlipMult = 0.1f, plane->fRollMult = 0.002f;
    plane->fRollStabilise = -0.006f, plane->fPitchMult = 0.0002f, plane->fPitchStabilise = 0.002f, plane->fFormLiftMult = 0.008f, plane->fAttackLiftMult = 0.1f;
    plane->fWindMult = 0.2f, plane->vecTurnRes = CVector(0.997f, 0.997f, 0.99f), plane->vecSpeedRes = CVector(12.0f, 18.0f, 12.0f);
    tHandlingData *boat = mod_HandlingManager.GetPointer(VT_SPEEDER);
    boat->fDragCoeff = 1.0f, boat->nPercentSubmerged = 25, boat->fTractionMultiplier = 2.4f, boat->fTractionLoss = 14.0f, boat->fTractionBias = 0.6f;
    boat->Transmission.m_fMaxVelocity = 180.0f, boat->Transmission.m_fEngineAcceleration = 2.4f, boat->Transmission.m_fEngineInertia = 5.0f;
    boat->fBrakeDeceleration = 0.05f, boat->fBrakeBias = 0.02f, boat->fSteeringLock = 20.0f, boat->fSuspensionForce = 1.3f, boat->fSuspensionDamping = 3.0f;
    boat->fSuspensionUpperLimit = 0.1f, boat->fSuspensionLowerLimit = 0.5f, boat->fSuspensionBias = 2.0f;
    mod_HandlingManager.ConvertDataToGameUnits(boat);
    tBoatHandlingData *hull = mod_HandlingManager.GetBoatPointer(VT_SPEEDER);
    hull->fThrustOffsetY = 0.6f, hull->fThrustOffsetZ = 0.5f, hull->fThrustAppOffsetZ = 0.5f, hull->fAquaplaneForce = 7.5f, hull->fAquaplaneLimit = 0.7f;
    hull->fAquaplaneOffsetY = -0.5f, hull->vecMoveResistance = CVector(0.7f, 0.998f, 0.999f), hull->vecTurnResistance = CVector(0.85f, 0.98f, 0.96f);
    const std::pair<const char *, tVehicleType> real[] = {{"INFERNUS", VT_INFERNUS}, {"NRG500", VT_NRG500}, {"BMX", VT_BMX}, {"MAVERICK", VT_POLICEMAV},
                                                          {"RUSTLER", VT_RUSTLER}, {"SPEEDER", VT_SPEEDER}};
    for (const auto &r : real)
        RealData += real_handling(r.first, r.second);
    seats({MODEL_INFERNUS, MODEL_COPCARLA, MODEL_FORKLIFT, MODEL_TOWTRUCK, MODEL_DOZER, MODEL_RHINO, MODEL_POLMAV, MODEL_STUNT, MODEL_RUSTLER, MODEL_HYDRA, MODEL_NRG500,
           MODEL_BMX, MODEL_SPEEDER});
}

static void board(int model, float z = 21.0f, int seat = 0, float x = 1004.3f, float y = 1003.7f)
{
    const uint16_t id = NextId++;
    if (dist(Own->GetPosition(), CVector(x, y, z)) > 200.0f)  // kenderaan jauh dari pemain dibekukan
        Own->Teleport(CVector(x + 4.0f, y, z), false), frames(5);
    Car = spawn(id, model, x, y, z);
    Car->m_nVehicleFlags.bEngineOn = true;
    if (!game::put_in_vehicle(id, (uint8_t)seat))
        check(false, "model %d: could not sit in seat %d", model, seat);
    seconds(z > 30.0f ? 0.1f : 1.0f);
}
static void leave()
{
    const int buttons = mc_keyboard_pad() ? touch_buttons() : 0;
    check(buttons == 0, "model %d: no touch button on the screen (%d, first %d)", Car->GetModelIndex(), buttons, FirstButton);
    game::vehicle_destroy(game::vehicle_id_of(Car));
    Car = NULL;
    Own->SetPosition(CVector(1044.3f, 1043.7f, 21.0f));
    seconds(0.5f);
}
static float speed()
{
    return DotProduct(Car->m_vecMoveSpeed, Car->GetMatrix().GetForward()) * 50.0f;
}

// pemandu lain: paket 200 dengan kekunci tu, seperti dari server
static uint16_t InCarKeys;
static void remote_frame(CVehicle *v, uint16_t id)
{
    game::InCar d;
    const CVector &at = v->GetPosition();
    game::quat_from_matrix(v->GetMatrix(), d.qw, d.qx, d.qy, d.qz);
    d.x = at.x, d.y = at.y, d.z = at.z;
    d.keys = InCarKeys;
    d.car_health = 1000.0f;
    d.health = 100;
    game::remote_incar(1, id, d);
    game::remote_process();
    frame();
}

static void driving()
{
    printf("---- a car\n");
    board(MODEL_INFERNUS);
    check(Car->GetStatus() == STATUS_PLAYER && touch_buttons() == 0, "at the wheel, no touch button (%d)", touch_buttons());
    key(SDL_SCANCODE_W, true), seconds(1.5f);
    check(speed() > 3.0f && Keys == 8 && Driving.lr == 0, "W accelerates, KEY_SPRINT (%.1f m/s, %s)", speed(), key_text());
    key(SDL_SCANCODE_A, true), seconds(0.5f);
    check(Driving.lr == (uint16_t)-128 && Car->GetSteerAngle() > 0.02f, "A steers left (%.2f, %d)", Car->GetSteerAngle(), (int16_t)Driving.lr);
    key(SDL_SCANCODE_A, false), key(SDL_SCANCODE_RIGHT, true), seconds(0.5f);
    check(Driving.lr == 128 && Car->GetSteerAngle() < -0.02f, "the right arrow steers right (%.2f, %d)", Car->GetSteerAngle(), (int16_t)Driving.lr);
    key(SDL_SCANCODE_RIGHT, false), key(SDL_SCANCODE_W, false);
    key(SDL_SCANCODE_SPACE, true), frames(5);
    check(Car->m_nVehicleFlags.bIsHandbrakeOn && Keys == 128, "SPACE is the handbrake (%s)", key_text());
    key(SDL_SCANCODE_SPACE, false);
    key(SDL_SCANCODE_S, true), seconds(5.0f);
    check(speed() < -1.0f && Keys == 32, "S brakes, then reverses, KEY_JUMP (%.1f m/s, %s)", speed(), key_text());
    key(SDL_SCANCODE_S, false), seconds(3.0f);
    key(SDL_SCANCODE_H, true), frames(5);
    check(Car->m_cHorn && Keys == 2, "H sounds the horn (%s)", key_text());
    key(SDL_SCANCODE_H, false), frames(5);
    check(!Car->m_cHorn && Keys == 0, "H let go: quiet");

    key(SDL_SCANCODE_Q, true), seconds(0.5f);
    check(cam().LookingLeft && Keys == 256, "Q looks left, KEY_LOOK_LEFT (%s)", key_text());
    key(SDL_SCANCODE_Q, false), key(SDL_SCANCODE_E, true), seconds(0.5f);
    check(cam().LookingRight && Keys == 64, "E looks right, KEY_LOOK_RIGHT (%s)", key_text());
    key(SDL_SCANCODE_Q, true), seconds(0.5f);
    check(cam().LookingBehind && Keys == (64 | 256), "both look back (%s)", key_text());
    key(SDL_SCANCODE_Q, false), key(SDL_SCANCODE_E, false), seconds(0.5f);
    check(!cam().LookingLeft && !cam().LookingRight && !cam().LookingBehind && Keys == 0, "and forward again");

    const struct
    {
        SDL_Scancode code;
        uint16_t keys;
        uint8_t extra;
        const char *name;
    } all[] = {
        {SDL_SCANCODE_LCTRL, 1, 0, "left CTRL: KEY_ACTION"}, {SDL_SCANCODE_LALT, 4, 0, "left ALT: KEY_FIRE"},
        {SDL_SCANCODE_2, 512, 0, "2: KEY_SUBMISSION"},       {SDL_SCANCODE_KP_8, 2048, 0, "numpad 8: KEY_ANALOG_UP"},
        {SDL_SCANCODE_KP_2, 4096, 0, "numpad 2: KEY_ANALOG_DOWN"}, {SDL_SCANCODE_KP_4, 8192, 0, "numpad 4: KEY_ANALOG_LEFT"},
        {SDL_SCANCODE_KP_6, 16384, 0, "numpad 6: KEY_ANALOG_RIGHT"}, {SDL_SCANCODE_Y, 0, 1, "Y: KEY_YES"}, {SDL_SCANCODE_N, 0, 2, "N: KEY_NO"},
        {SDL_SCANCODE_CAPSLOCK, 2, 0, "CAPS LOCK: horn"},
    };
    for (const auto &k : all)
    {
        key(k.code, true), seconds(0.5f);
        const uint16_t keys = Keys;
        const uint8_t extra = Extra;
        key(k.code, false), frames(3);
        check(keys == k.keys && extra == k.extra && Keys == 0 && Extra == 0, "%s as long as it is held (%u %u)", k.name, keys, extra);
    }
    mouse_button(SDL_BUTTON_LEFT, true), seconds(0.5f);
    check(Keys == 4, "left button: KEY_FIRE (%s)", key_text());
    mouse_button(SDL_BUTTON_LEFT, false), seconds(0.5f);
    Pressed = game::KeyEdges();
    tap(SDL_SCANCODE_G);
    check(!Pressed.passenger, "G inside a car does nothing");

    float from = yaw();
    const float rate = 0.0025f * 2.0f * 0.8f * cam().FOV / 80.0f;  // CARCAM_SET fStickMult 0.8, PC sama
    mouse_move(100, 0), frame();
    check(std::fabs(turned(from) + 100.0f * rate) < 0.02f, "the mouse looks around (%.1f of %.1f degrees)", -turned(from) * 57.3f, 100.0f * rate * 57.3f);
    from = yaw();
    seconds(0.8f);
    check(std::fabs(turned(from)) < 0.03f, "it stays for a moment (%.1f degrees)", turned(from) * 57.3f);

    const int zoom = TheCamera.m_nCarZoom;
    std::string seen;
    for (int i = 0; i < 5; ++i)
    {
        tap(SDL_SCANCODE_V);
        seen += std::to_string(TheCamera.m_nCarZoom) + " ";
    }
    check(TheCamera.m_nCarZoom == zoom && seen == "1 0 5 3 2 ", "V: far, near, inside, cinematic, and round again (%d: %s)", zoom, seen.c_str());
    while (TheCamera.m_nCarZoom != zoom)
        tap(SDL_SCANCODE_V);
    mouse_wheel(1), frame();
    int up = McPcPad::NextStationJustUp(CPad::GetPad(0));
    frame(), up += 2 * McPcPad::NextStationJustUp(CPad::GetPad(0));
    frame(), up += 4 * McPcPad::NextStationJustUp(CPad::GetPad(0));
    check(up == 2 || up == 1, "one step of the wheel is one radio station (%d)", up);
    leave();

    board(MODEL_INFERNUS);
    tap(SDL_SCANCODE_F), seconds(0.3f);
    check(mind()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR) != NULL, "F gets out");
    seconds(4.0f);
    check(!Own->m_nPedFlags.bInVehicle, "he stands beside it");
    Own->SetPosition(Car->GetPosition() + CVector(-2.2f, 0.5f, 0.0f));
    seconds(0.5f);
    tap(SDL_SCANCODE_RETURN), seconds(0.2f);
    check(mind()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER) != NULL, "ENTER gets in again");
    seconds(5.0f);
    check(Own->m_nPedFlags.bInVehicle && Car->pDriver == Own, "at the wheel");
    leave();
}

static void siren()
{
    printf("---- police car\n");
    board(MODEL_COPCARLA);
    check(!Car->m_nVehicleFlags.bSirenOrAlarm, "the siren is off");
    tap(SDL_SCANCODE_H, 6), seconds(0.3f);
    check(Car->m_nVehicleFlags.bSirenOrAlarm && Driving.siren == 1, "a short H switches it on, also for the server (%d)", Driving.siren);
    key(SDL_SCANCODE_H, true), seconds(0.5f);
    const bool horn = Car->m_cHorn != 0;
    key(SDL_SCANCODE_H, false), seconds(0.3f);
    check(horn && Car->m_nVehicleFlags.bSirenOrAlarm, "H held is the horn, the siren stays on");
    tap(SDL_SCANCODE_H, 6), seconds(0.3f);
    check(!Car->m_nVehicleFlags.bSirenOrAlarm && Driving.siren == 0, "a short H again: off");
    leave();
}

static void bikes()
{
    printf("---- motorbike and bicycle\n");
    board(MODEL_NRG500);
    key(SDL_SCANCODE_W, true), seconds(2.0f);
    check(speed() > 2.0f && Keys == 8, "NRG-500: W accelerates (%.1f m/s, %s)", speed(), key_text());
    CPad *pad = CPad::GetPad(0);
    key(SDL_SCANCODE_DOWN, true), seconds(0.3f);
    check(Driving.ud == 128 && pad->GetSteeringUpDown() == 128, "arrow down leans back (%d)", (int16_t)Driving.ud);
    key(SDL_SCANCODE_DOWN, false), key(SDL_SCANCODE_UP, true), seconds(0.5f);
    check(Driving.ud == (uint16_t)-128 && pad->GetSteeringUpDown() == -128, "arrow up leans forward (%d)", (int16_t)Driving.ud);
    key(SDL_SCANCODE_UP, false), key(SDL_SCANCODE_W, false);
    leave();

    board(MODEL_BMX);
    key(SDL_SCANCODE_W, true), seconds(2.0f);
    check(speed() > 1.0f && Keys == 8, "BMX: W pedals (%.1f m/s, %s)", speed(), key_text());
    key(SDL_SCANCODE_LCTRL, true), seconds(0.5f);
    const uint16_t hop = Keys;
    key(SDL_SCANCODE_LCTRL, false);
    float highest = 0.0f;
    for (int i = 0; i < 40; ++i)
        frame(), highest = std::fmax(highest, Car->m_vecMoveSpeed.z);
    check(hop == (8 | 1) && highest > 0.02f, "left CTRL held and let go jumps, KEY_ACTION (keys %u, %.3f)", hop, highest);
    key(SDL_SCANCODE_W, false);
    leave();
}

static void special()
{
    printf("---- moving parts\n");
    const struct
    {
        int model;
        const char *name;
        SDL_Scancode out, in;
        uint16_t out_key;
    } parts[] = {
        {MODEL_FORKLIFT, "forklift: numpad 8 raises the fork", SDL_SCANCODE_KP_8, SDL_SCANCODE_KP_2, 2048},
        {MODEL_TOWTRUCK, "tow truck: numpad 8 lowers the hook", SDL_SCANCODE_KP_8, SDL_SCANCODE_KP_2, 2048},
        {MODEL_DOZER, "dozer: numpad 2 raises the blade", SDL_SCANCODE_KP_2, SDL_SCANCODE_KP_8, 4096},
    };
    for (const auto &p : parts)
    {
        board(p.model);
        const int rest = ((CAutomobile *)Car)->m_nSuspensionHydraulics;
        key(p.out, true), seconds(1.0f);
        const int out = ((CAutomobile *)Car)->m_nSuspensionHydraulics;
        const uint16_t keys = Keys;
        key(p.out, false), seconds(0.5f);
        const int held = ((CAutomobile *)Car)->m_nSuspensionHydraulics;
        key(p.in, true), seconds(6.0f), key(p.in, false);
        check(out > rest + 100 && keys == p.out_key && held == out && ((CAutomobile *)Car)->m_nSuspensionHydraulics == 0, "%s, it stays there, the other key brings it back (%d %d %d %d, keys %u)",
              p.name, rest, out, held, (int)((CAutomobile *)Car)->m_nSuspensionHydraulics, keys);
        // pemain lain dengan kekunci yang sama: bahagian yang sama bergerak ke arah yang sama
        leave();
        CAutomobile *his = (CAutomobile *)spawn(NextId++, p.model, 1004.3f, 1003.7f, 21.0f);
        CPed *ped = driver(1, (uint16_t)(NextId - 1), 1004.3f, 1003.7f, 21.0f);
        InCarKeys = p.out_key;
        for (int i = 0; i < 60; ++i)
            remote_frame(his, (uint16_t)(NextId - 1));
        check(ped && his->m_nSuspensionHydraulics > 100, "another player's: the same key moves it the same way (%d)", (int)his->m_nSuspensionHydraulics);
        InCarKeys = 0;
        game::remote_destroy(1);
        game::vehicle_destroy((uint16_t)(NextId - 1));
        seconds(0.5f);
    }
}

static void hydraulics()
{
    printf("---- hydraulics\n");
    board(MODEL_INFERNUS);
    CAutomobile *car = (CAutomobile *)Car;
    car->hFlagsLocal |= HF_HYDRAULICS_INSTALLED;
    seconds(0.5f);
    const int low = car->m_nSuspensionHydraulics;
    tap(SDL_SCANCODE_H), seconds(1.0f);
    const float flat = car->m_fLineLength[0] - car->m_fLineLength[1];
    check(low < 500 && car->m_nSuspensionHydraulics >= 500, "H lifts the car (%d, %d)", low, (int)car->m_nSuspensionHydraulics);
    key(SDL_SCANCODE_KP_8, true), seconds(0.5f);
    const float front = car->m_fLineLength[0] - car->m_fLineLength[1];  // roda depan kiri, belakang kiri
    const uint16_t keys = Keys;
    key(SDL_SCANCODE_KP_8, false), seconds(0.5f), key(SDL_SCANCODE_KP_2, true), seconds(0.5f);
    const float back = car->m_fLineLength[0] - car->m_fLineLength[1];
    key(SDL_SCANCODE_KP_2, false), key(SDL_SCANCODE_KP_4, true), seconds(0.5f);
    const float side = car->m_fLineLength[0] - car->m_fLineLength[2];  // kiri, kanan
    key(SDL_SCANCODE_KP_4, false), seconds(0.5f);
    check(std::fabs(flat) < 0.01f && front * back < -0.0001f && std::fabs(side) > 0.01f && keys == 2048,
          "numpad 8, 2 and 4 tilt it to three different sides (%.2f, %.2f, %.2f, keys %u)", front, back, side, keys);
    tap(SDL_SCANCODE_H), seconds(2.0f);
    check(car->m_nSuspensionHydraulics < 500, "H again: down (%d)", (int)car->m_nSuspensionHydraulics);
    leave();
}

static void flying()
{
    printf("---- helicopter\n");
    board(MODEL_POLMAV, 120.0f);
    CHeli *heli = (CHeli *)Car;
    heli->m_fEngineSpeed = 0.22f;
    key(SDL_SCANCODE_W, true), seconds(1.0f);
    check(heli->m_fThrottleControl > 0.9f && Keys == 8, "W climbs (%.2f, %s)", heli->m_fThrottleControl, key_text());
    key(SDL_SCANCODE_W, false), key(SDL_SCANCODE_S, true), seconds(0.3f);
    check(heli->m_fThrottleControl < -0.9f && Keys == 32, "S descends (%.2f, %s)", heli->m_fThrottleControl, key_text());
    key(SDL_SCANCODE_S, false), key(SDL_SCANCODE_UP, true), seconds(0.3f);
    const float nose = heli->m_fPitchControl;
    key(SDL_SCANCODE_UP, false), key(SDL_SCANCODE_LEFT, true), seconds(0.3f);
    const float left = heli->m_fRollControl;
    check(Driving.lr == (uint16_t)-128, "arrow left for the server (%d)", (int16_t)Driving.lr);
    key(SDL_SCANCODE_LEFT, false), seconds(0.3f);
    check(nose == -1.0f && left == 1.0f && heli->m_fRollControl == 0.0f, "the arrows tilt it (%.2f, %.2f, %.2f)", nose, left, heli->m_fRollControl);
    key(SDL_SCANCODE_E, true), seconds(0.5f);
    const float right = heli->m_fYawControl;
    key(SDL_SCANCODE_E, false), key(SDL_SCANCODE_Q, true), seconds(0.5f);
    check(right > 0.5f && heli->m_fYawControl < -0.5f, "Q and E turn it (%.2f, %.2f)", heli->m_fYawControl, right);
    key(SDL_SCANCODE_Q, false), seconds(0.5f);
    float from = yaw();
    for (int i = 0; i < 20; ++i)
        mouse_move(10, 0), frame();
    const float mouse_roll = heli->m_fRollControl;
    check(mouse_roll < -0.2f, "the mouse tilts it to the right (%.2f)", mouse_roll);
    check(std::fabs(turned(from)) < 0.05f, "not the camera (%.1f degrees)", turned(from) * 57.3f);
    seconds(1.0f);
    check(std::fabs(heli->m_fRollControl) < std::fabs(mouse_roll), "and it comes back by itself (%.2f)", heli->m_fRollControl);
    seconds(1.0f), from = yaw();
    mouse_button(SDL_BUTTON_RIGHT, true), frames(2);
    for (int i = 0; i < 20; ++i)
        mouse_move(10, 0), frame();
    check(turned(from) < -0.5f && std::fabs(heli->m_fRollControl) < 0.1f, "the right button held: the mouse looks around it (%.0f degrees, %.2f)", turned(from) * 57.3f, heli->m_fRollControl);
    mouse_button(SDL_BUTTON_RIGHT, false);
    leave();

    printf("---- aeroplanes\n");
    board(MODEL_RUSTLER, 120.0f);
    CPlane *plane = (CPlane *)Car;
    key(SDL_SCANCODE_W, true), seconds(1.0f);
    check(plane->m_fThrottleControl > 0.9f, "W accelerates (%.2f)", plane->m_fThrottleControl);
    key(SDL_SCANCODE_DOWN, true), seconds(0.5f);
    const float climb = plane->m_fPitchControl;
    key(SDL_SCANCODE_DOWN, false), key(SDL_SCANCODE_LEFT, true), seconds(0.5f);
    const float roll = plane->m_fRollControl;
    key(SDL_SCANCODE_LEFT, false);
    check(climb > 0.8f && roll < -0.8f, "the arrows are the stick (%.2f, %.2f)", climb, roll);
    key(SDL_SCANCODE_Q, true), seconds(0.5f);
    check(plane->m_fYawControl < -0.8f && Keys == (8 | 256), "Q is the left rudder (%.2f, %s)", plane->m_fYawControl, key_text());
    key(SDL_SCANCODE_Q, false);
    seconds(3.0f);
    const auto behind = [] {  // darjah antara kamera dan arah terbang
        return std::remainder(yaw() - std::atan2(Car->m_vecMoveSpeed.y, Car->m_vecMoveSpeed.x), 6.2831853f) * 57.3f;
    };
    mouse_button(SDL_BUTTON_RIGHT, true), frames(2);
    for (int i = 0; i < 20; ++i)
        mouse_move(20, 0), frame();
    const float aside = behind();
    mouse_button(SDL_BUTTON_RIGHT, false), seconds(5.0f);
    check(std::fabs(aside) > 60.0f && std::fabs(behind()) < 20.0f, "the right button held looks around it, let go: the camera comes back behind it (%.0f, then %.0f degrees, %.0f m/s)",
          aside, behind(), Car->m_vecMoveSpeed.Magnitude2D() * 50.0f);
    check(plane->m_fLGearAngle == 0.0f, "the wheels stay down by themselves (%.2f)", plane->m_fLGearAngle);
    tap(SDL_SCANCODE_2), seconds(2.0f);
    check(plane->m_fLGearAngle == 1.0f && Driving.landing_gear == 1, "2 raises them, also for the server (%.2f)", plane->m_fLGearAngle);
    tap(SDL_SCANCODE_2), seconds(2.0f);
    check(plane->m_fLGearAngle == 0.0f && Driving.landing_gear == 0, "2 again lowers them (%.2f)", plane->m_fLGearAngle);
    key(SDL_SCANCODE_W, false);
    leave();

    board(MODEL_STUNT, 120.0f);
    plane = (CPlane *)Car;
    tap(SDL_SCANCODE_2), seconds(0.3f);
    check(plane->m_fxActive, "Stuntplane: 2 switches the smoke on");
    tap(SDL_SCANCODE_2), seconds(0.3f);
    check(!plane->m_fxActive, "and off");
    leave();

    board(MODEL_HYDRA, 120.0f);
    plane = (CPlane *)Car;
    const int nozzle = plane->m_nSuspensionHydraulics;
    key(SDL_SCANCODE_KP_8, true), seconds(1.0f), key(SDL_SCANCODE_KP_8, false);
    const int up = plane->m_nSuspensionHydraulics;
    key(SDL_SCANCODE_KP_2, true), seconds(1.0f), key(SDL_SCANCODE_KP_2, false);
    check(up != nozzle || plane->m_nSuspensionHydraulics != up, "Hydra: numpad 8 and 2 turn the jets (%d %d %d)", nozzle, up, (int)plane->m_nSuspensionHydraulics);
    leave();
}

// Launcher > Settings > Controls: Steer With Mouse (dan Fly With Mouse dimatikan)
static void mouse_steering()
{
    printf("---- steering with the mouse\n");
    const auto push = [](int x, int y, int times) {
        for (int i = 0; i < times; ++i)
            mouse_move(x, y), frame();
    };
    board(MODEL_INFERNUS);
    float from = yaw();
    push(-20, 0, 10);
    check(Car->fSteer == 0.0f && turned(from) > 0.3f, "switched off, as usual: the mouse turns the camera only (%.2f, %.0f degrees)", Car->fSteer, turned(from) * 57.3f);
    leave();

    mc_pc_steer_with_mouse = true;
    board(MODEL_INFERNUS);
    from = yaw();
    push(-20, 0, 10);
    const float turn = Car->fSteer;
    check(turn > 0.55f && turn < 0.7f && Car->GetSteerAngle() > 0.02f, "to the left: the wheels turn left, 0.0035 for every step of the mouse (%.2f)", turn);
    check(std::fabs(turned(from)) < 0.05f && Driving.lr == 0, "and the camera stays (%.1f degrees)", turned(from) * 57.3f);
    seconds(2.0f);
    check(std::fabs(Car->fSteer) < 0.15f * turn, "the hand rests: the wheels come back to the middle (%.2f)", Car->fSteer);
    push(-40, 0, 20);
    const float far_left = Car->fSteer;
    seconds(1.0f);
    check(far_left == 1.0f && Car->fSteer == 1.0f, "pushed all the way they stay there (%.2f, %.2f)", far_left, Car->fSteer);
    key(SDL_SCANCODE_D, true), seconds(1.0f);
    check(Car->fSteer < -0.9f, "D takes the wheel (%.2f)", Car->fSteer);
    key(SDL_SCANCODE_D, false), seconds(1.0f);
    check(std::fabs(Car->fSteer) < 0.02f, "D let go: straight on (%.2f)", Car->fSteer);
    push(20, 0, 10);
    check(Car->fSteer < -0.55f, "the mouse has it again, to the right (%.2f)", Car->fSteer);
    from = yaw();
    mouse_button(SDL_BUTTON_RIGHT, true);
    push(-20, 0, 10);
    check(std::fabs(turned(from)) > 0.2f && Car->fSteer < 0.0f, "the right button held: the mouse looks around (%.0f degrees, %.2f)", turned(from) * 57.3f, Car->fSteer);
    seconds(2.0f);
    check(std::fabs(Car->fSteer) < 0.05f, "and the wheels are straight (%.2f)", Car->fSteer);
    mouse_button(SDL_BUTTON_RIGHT, false), seconds(0.5f);
    push(-40, 0, 20);
    leave();
    board(MODEL_INFERNUS);
    check(Car->fSteer == 0.0f, "another car starts straight (%.2f)", Car->fSteer);
    leave();

    board(MODEL_NRG500);
    CRideAnimData &rider = ((CBike *)Car)->RideAnimData;
    push(-15, 0, 10);
    const float left = Car->fSteer;
    push(0, 15, 10);
    const float back = rider.m_fLeanFwd;
    push(0, -30, 20);
    check(left > 0.35f && back < -0.35f && rider.m_fLeanFwd > 0.35f, "motorbike: left, lean back, lean forward (%.2f, %.2f, %.2f)", left, back, rider.m_fLeanFwd);
    key(SDL_SCANCODE_DOWN, true), seconds(1.0f), key(SDL_SCANCODE_DOWN, false);
    check(rider.m_fLeanFwd < -0.9f, "arrow down leans back (%.2f)", rider.m_fLeanFwd);
    leave();

    board(MODEL_INFERNUS, 21.0f, 1);
    from = yaw();
    push(-20, 0, 10);
    check(Car->fSteer == 0.0f && turned(from) > 0.3f, "a passenger looks around (%.0f degrees)", turned(from) * 57.3f);
    leave();
    mc_pc_steer_with_mouse = false;

    mc_pc_fly_with_mouse = false;
    board(MODEL_POLMAV, 120.0f);
    ((CHeli *)Car)->m_fEngineSpeed = 0.22f;
    key(SDL_SCANCODE_W, true), seconds(1.0f), key(SDL_SCANCODE_W, false);
    from = yaw();
    push(10, 0, 20);
    check(((CHeli *)Car)->m_fRollControl == 0.0f && turned(from) < -0.3f, "helicopter, flying with the mouse switched off: the mouse looks around (%.2f, %.0f degrees)",
          ((CHeli *)Car)->m_fRollControl, turned(from) * 57.3f);
    leave();
    mc_pc_fly_with_mouse = true;
}

static void riding()
{
    printf("---- passenger\n");
    board(MODEL_INFERNUS, 21.0f, 1);
    check(Own->m_nPedFlags.bInVehicle && Car->pDriver != Own, "in the passenger seat");
    game::give_weapon(28, 100);
    game::armed_weapon(28);
    Pressed = game::KeyEdges();
    key(SDL_SCANCODE_H, true), seconds(0.3f);
    check(Pressed.drive_by && !Car->m_cHorn && Keys == 2, "H asks for the drive-by, no horn (%s)", key_text());
    key(SDL_SCANCODE_H, false), frames(3);
    check(game::local_driveby_start(), "the drive-by starts");
    seconds(1.0f);
    key(SDL_SCANCODE_A, true), mouse_button(SDL_BUTTON_LEFT, true), seconds(1.0f);
    check(ammo() < 100 && Keys == 4 && Riding.lr == (uint16_t)-128, "the left button fires out of the window, the server sees the keys (%d, %s, %d)", ammo(), key_text(),
          (int16_t)Riding.lr);
    mouse_button(SDL_BUTTON_LEFT, false), key(SDL_SCANCODE_A, false), seconds(0.5f);
    game::local_driveby_stop();
    game::clear_weapons();
    seconds(0.5f);
    leave();
}

static int fight_command(int n)  // arahan terakhir task lawan selepas n frame, -1 = tiada
{
    frames(n);
    const CTaskSimpleFight *fight = mind()->GetTaskFighting();
    return fight ? fight->m_nLastCommand : -1;
}
static void fists()
{
    printf("---- fists\n");
    game::clear_weapons();
    seconds(0.5f);
    mouse_button(SDL_BUTTON_LEFT, true);
    int command = fight_command(5);
    check(command == MCOMMAND_ATTACK_1 && Keys == 4, "the left button punches (command %d, %s)", command, key_text());
    mouse_button(SDL_BUTTON_LEFT, false), seconds(4.0f);
    mouse_button(SDL_BUTTON_RIGHT, true), seconds(0.7f);
    check(!aims() && Keys == 128, "the right button: nobody near to aim at, only the key is sent, like PC (mode %d, %s)", cam().Mode, key_text());
    key(SDL_SCANCODE_F, true);
    command = fight_command(5);
    check(command == MCOMMAND_ATTACK_2 && Keys == (128 | 16), "F with it: the second attack (command %d, %s)", command, key_text());
    key(SDL_SCANCODE_F, false), seconds(3.0f);
    key(SDL_SCANCODE_LSHIFT, true);
    command = fight_command(60);
    check(command == MCOMMAND_BLOCK && Keys == (128 | 32), "SHIFT with it: blocks (command %d, %s)", command, key_text());
    key(SDL_SCANCODE_LSHIFT, false), mouse_button(SDL_BUTTON_RIGHT, false), seconds(3.0f);
    check(!aims() && !mind()->GetTaskFighting(), "let go: the fists go down");
}

static void jetpack()
{
    printf("---- jetpack\n");
    game::special_start(game::LocalPed, 2);
    seconds(0.1f);
    if (CTaskSimpleJetPack *t = mind()->GetTaskJetPack())  // model ujian tiada bentuk
        t->m_pJetPackClump = new_clump();
    seconds(1.0f);
    check(mind()->GetTaskJetPack() != NULL, "SetPlayerSpecialAction: a jetpack");
    const float ground = Own->GetPosition().z;
    key(SDL_SCANCODE_SPACE, true), seconds(1.5f);
    const float high = Own->GetPosition().z;
    check(high > ground + 1.0f && Keys == 8, "SPACE rises (%.1f m, %s)", high - ground, key_text());
    key(SDL_SCANCODE_SPACE, false);
    key(SDL_SCANCODE_F, true), frames(3);
    check(Keys == 0, "F is not sent with a jetpack, like PC (%s)", key_text());
    key(SDL_SCANCODE_F, false);
    key(SDL_SCANCODE_LSHIFT, true), seconds(6.0f);
    check(Own->GetPosition().z < ground + 0.3f, "SHIFT comes down (%.1f m)", Own->GetPosition().z - ground);
    key(SDL_SCANCODE_LSHIFT, false), seconds(1.0f);
    tap(SDL_SCANCODE_F), seconds(1.0f);
    check(!mind()->GetTaskJetPack(), "F on the ground takes it off");
    game::special_stop(game::LocalPed, 2);
    seconds(1.0f);
}

static void hands_up()
{
    printf("---- hands up\n");
    game::special_start(game::LocalPed, 10);
    int kept = 0;
    for (; kept < 400; ++kept)
    {
        frame();
        if (kept < 12 && getenv("MC_TRACE"))
        {
            CTaskManager *m = Own->GetPedIntelligence()->GetTaskManager();
            printf("     frame %d:", kept);
            for (int i = 0; i < CTaskManager::TASK_PRIORITY_MAX; ++i)
                printf(" %d", m->m_tasks[i] ? m->m_tasks[i]->GetTaskType() : -1);
            for (ListLink *l = (*RPANIMBLENDCLUMPDATA(Own->GetRwObject()))->GetList()->pNext; l; l = l->pNext)
            {
                CAnimBlendAssociation *a = ANIMBLENDASSOC_FROM_LINK(l);
                printf("  anim %d amount %.2f delta %.1f", a->GetAnimId(), a->GetBlendAmount(), a->GetBlendDelta());
            }
            printf("\n");
        }
        if (kept > 1 && !game::special_has(game::LocalPed, 10))
            break;
    }
    check(kept == 400, "SetPlayerSpecialAction: hands up, still up after %d frames", kept);
    game::special_stop(game::LocalPed, 10);
    seconds(1.0f);
}

// PLAYER_PARACHUTE versi telefon membaca butang skrin 0A52 / 0A53 (CTouchInterface), setiap frame
static void parachute()
{
    typedef CTouchInterface T;
    printf("---- parachute (GTA's own script reads its touch button)\n");
    int opened = 0;
    auto script = [&](int n) {
        while (n-- > 0)
        {
            frame();
            opened += T::IsReleased(T::WIDGET_PARACHUTE, NULL, 2);
        }
    };
    script(20);
    check(opened == 0 && touch_buttons() == 0, "falling: no button on the screen, nothing opens by itself (%d, %d)", opened, touch_buttons());
    mouse_button(SDL_BUTTON_LEFT, true), script(5), mouse_button(SDL_BUTTON_LEFT, false), script(5);
    check(opened == 1, "the left button opens it once (%d)", opened);
}

static void watching()
{
    printf("---- spectating\n");
    game::SpectatorInput in;
    auto watch = [&](int n) {
        while (n-- > 0)
        {
            game::spectate_frame(true);
            game::spectator_input(in);
            frame();  // pintu mc_samp_camera_process dalam TheCamera.Process
            game::spectate_after_process();
        }
    };
    watch(30);
    const float from = yaw();
    mouse_move(80, 0), watch(1);
    check(std::fabs(turned(from)) > 0.1f, "the mouse turns the spectator's camera (%.1f degrees)", turned(from) * 57.3f);
    key(SDL_SCANCODE_W, true), key(SDL_SCANCODE_D, true), key(SDL_SCANCODE_SPACE, true), watch(10);
    check(in.ud == -128 && in.lr == 128 && in.keys == 8, "W, D and SPACE for the server (%d %d %u)", in.ud, in.lr, in.keys);
    key(SDL_SCANCODE_W, false), key(SDL_SCANCODE_D, false), key(SDL_SCANCODE_SPACE, false);
    mouse_button(SDL_BUTTON_LEFT, true), watch(10);
    check(in.keys == 4 && in.ud == 0, "the left button is KEY_FIRE (%u)", in.keys);
    mouse_button(SDL_BUTTON_LEFT, false), watch(3);
    game::spectate_end();
    seconds(0.5f);
}

static void pad_button(SDL_GameControllerButton b, bool down)
{
    PadButton[b] = down;
}
static void gamepad()
{
    printf("---- gamepad\n");
    Own->SetPosition(CVector(1044.3f, 1043.7f, 21.0f));
    Controllers[0] = (SDL_GameController *)&PadButton;
    seconds(0.5f);
    check(CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD, "plugged in, not used yet: still the keyboard");
    pad_button(SDL_CONTROLLER_BUTTON_A, true), frames(3);
    check(CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD, "its first button switches to the gamepad");
    pad_button(SDL_CONTROLLER_BUTTON_A, false), seconds(1.0f);
    check(touch_buttons() == 0 && Captured, "no touch button, no mouse pointer (%d)", touch_buttons());
    const CVector from = Own->GetPosition();
    PadAxis[SDL_CONTROLLER_AXIS_LEFTY] = -1.0f, seconds(1.5f);
    check(dist(from, Own->GetPosition()) > 3.0f && (int16_t)Foot.ud < -100, "the left stick runs (%.1f m, %d)", dist(from, Own->GetPosition()), (int16_t)Foot.ud);
    pad_button(SDL_CONTROLLER_BUTTON_A, true), seconds(1.0f);
    check(Own->GetMoveState() == PEDMOVE_SPRINT && Keys == 8, "A sprints (%s)", key_text());
    pad_button(SDL_CONTROLLER_BUTTON_A, false), PadAxis[SDL_CONTROLLER_AXIS_LEFTY] = 0.0f, seconds(1.0f);
    const struct
    {
        SDL_GameControllerButton button;
        uint16_t keys;
        uint8_t extra;
        const char *name;
    } all[] = {
        {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, 0, 1, "arrow right: KEY_YES"},     {SDL_CONTROLLER_BUTTON_DPAD_LEFT, 0, 2, "arrow left: KEY_NO"},
        {SDL_CONTROLLER_BUTTON_DPAD_DOWN, 0, 3, "arrow down: KEY_CTRL_BACK"}, {SDL_CONTROLLER_BUTTON_RIGHTSTICK, 512, 0, "R3: KEY_SUBMISSION"},
        {SDL_CONTROLLER_BUTTON_Y, 16, 0, "Y: KEY_SECONDARY_ATTACK"},
    };
    for (const auto &k : all)
    {
        pad_button(k.button, true), seconds(0.5f);
        const uint16_t keys = Keys;
        const uint8_t extra = Extra;
        pad_button(k.button, false), frames(5);
        check(keys == k.keys && extra == k.extra && Keys == 0 && Extra == 0, "%s as long as it is held (%u %u)", k.name, keys, extra);
    }
    Pressed = game::KeyEdges();
    pad_button(SDL_CONTROLLER_BUTTON_Y, true), frames(5), pad_button(SDL_CONTROLLER_BUTTON_Y, false), frames(5);
    check(Pressed.stop && !Pressed.passenger, "Y ends a dance, a call, a drink");
    Pressed = game::KeyEdges();
    pad_button(SDL_CONTROLLER_BUTTON_DPAD_UP, true), frames(5), pad_button(SDL_CONTROLLER_BUTTON_DPAD_UP, false), frames(5);
    check(!Pressed.stop && Pressed.passenger, "arrow up gets in as a passenger");

    MenuOpen = true, frames(3), Menu = {};
    for (const auto b : {SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_Y})
        pad_button(b, true), frames(5), pad_button(b, false), frames(5);
    PadAxis[SDL_CONTROLLER_AXIS_LEFTY] = 1.0f, frames(5), PadAxis[SDL_CONTROLLER_AXIS_LEFTY] = 0.0f, frames(5);
    check(Menu.up == 1 && Menu.down == 2 && Menu.pick == 1 && Menu.exit == 1, "server menu: arrows or stick, A, Y (%d %d %d %d)", Menu.up, Menu.down, Menu.pick, Menu.exit);
    MenuOpen = false;

    board(MODEL_INFERNUS);
    const struct
    {
        int button, axis;
        uint16_t keys;
        const char *name;
        uint16_t first = 0;  // juga, tetapi hanya sekejap selepas ditekan
    } drive[] = {
        {SDL_CONTROLLER_BUTTON_A, -1, 8, "A accelerates"},          {SDL_CONTROLLER_BUTTON_X, -1, 32, "X brakes"},
        {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, -1, 32 | 8, "R1 is the handbrake (standing: the wheels spin)", 128}, {SDL_CONTROLLER_BUTTON_LEFTSTICK, -1, 2, "L3 is the horn"},
        {SDL_CONTROLLER_BUTTON_B, -1, 4, "B fires"},                {-1, SDL_CONTROLLER_AXIS_TRIGGERLEFT, 256, "L2 looks left"},
        {-1, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 64, "R2 looks right"}, {SDL_CONTROLLER_BUTTON_RIGHTSTICK, -1, 512, "R3 is KEY_SUBMISSION"},
    };
    for (const auto &d : drive)
    {
        if (d.axis >= 0)
            PadAxis[d.axis] = 1.0f;
        else
            PadButton[d.button] = true;
        seconds(0.1f);
        const uint16_t first = Keys;
        seconds(0.4f);
        const uint16_t keys = Keys;
        if (d.axis >= 0)
            PadAxis[d.axis] = 0.0f;
        else
            PadButton[d.button] = false;
        seconds(0.3f);
        check((d.first ? (first & d.first) != 0 : first == d.keys) && keys == d.keys && Keys == 0, "%s as long as it is held (%u, %u, then %u)", d.name, first, keys, Keys);
    }
    leave();
    tap(SDL_SCANCODE_W);
    check(CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD, "a key on the keyboard: the keyboard again");
    pad_button(SDL_CONTROLLER_BUTTON_B, true), frames(3), pad_button(SDL_CONTROLLER_BUTTON_B, false), frames(3);
    check(CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD, "a button on the gamepad: the gamepad again");
    Controllers[0] = NULL, frames(5);
    check(CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD, "unplugged: the keyboard");
}

// Launcher > Settings > Controls: kekunci yang pemain tukar (platform/pc/cpp/key_bindings.cpp)
static void changed_keys()
{
    printf("---- changed keys\n");
    using mcpc::changed_keys_json;
    using mcpc::use_keys;
    using mcpc::usual_keys;
    using mcpc::valid_keys;
    const auto all_different = [] {
        std::set<int> seen;
        for (int i = 0; i < MC_PC_MOUSE + 8; ++i)
            if (!seen.insert(mc_pc_key_meaning(i)).second || mc_pc_key_source(mc_pc_key_meaning(i)) != i)
                return false;
        return true;
    };
    mcpc::Keys keys = usual_keys();
    check(valid_keys(keys) && changed_keys_json() == "{}" && keys.size() == 15, "15 keys to choose, nothing changed at first");
    keys["forward"] = "KeyE";
    use_keys(keys);
    check(changed_keys_json() == "{\"69\":[\"W\",87],\"87\":[\"E\",69]}", "E is W, so W is E (%s)", changed_keys_json().c_str());
    keys["backward"] = "KeyW", keys["fire"] = "ControlLeft", keys["chat"] = "Mouse3", keys["voice"] = "Mouse0", keys["jump"] = "Space", keys["sprint"] = "ShiftLeft";
    check(valid_keys(keys) && (use_keys(keys), all_different()), "whatever he changes, every key has exactly one function");
    check(mc_pc_key_meaning(SDL_SCANCODE_E) == SDL_SCANCODE_W && mc_pc_key_meaning(SDL_SCANCODE_W) == SDL_SCANCODE_S && mc_pc_key_meaning(SDL_SCANCODE_S) == SDL_SCANCODE_E &&
              mc_pc_key_meaning(MC_PC_MOUSE + SDL_BUTTON_X1) == SDL_SCANCODE_T && mc_pc_key_meaning(MC_PC_MOUSE + SDL_BUTTON_LEFT) == SDL_SCANCODE_B,
          "three keys in a circle, mouse buttons too");
    check(mc_pc_key_meaning_vk('S') == 'E' && mc_pc_key_meaning_vk('B') != 'B' && mc_pc_key_meaning_vk(0x77) == 0x77 && mc_pc_key_meaning(SDL_SCANCODE_ESCAPE) == SDL_SCANCODE_ESCAPE,
          "the same for the codes of Windows; F8 and ESC never change");

    Own->SetPosition(CVector(1044.3f, 1043.7f, 21.0f));
    seconds(1.0f);
    CVector at = Own->GetPosition();
    CVector2D way = forward();
    key(SDL_SCANCODE_E, true), seconds(1.0f);
    check(went(at, way) > 1.5f && Foot.ud == (uint16_t)-128 && Keys == 0, "E runs forward, for the server too (%.1f m, %s)", went(at, way), key_text());
    key(SDL_SCANCODE_LSHIFT, true), seconds(1.0f);
    check(Own->GetMoveState() == PEDMOVE_SPRINT && Keys == 8, "left SHIFT sprints (%s)", key_text());
    key(SDL_SCANCODE_LSHIFT, false), key(SDL_SCANCODE_E, false), seconds(1.0f);
    at = Own->GetPosition(), way = forward();
    key(SDL_SCANCODE_W, true), seconds(1.0f), key(SDL_SCANCODE_W, false);
    check(went(at, way) < -1.5f, "W comes towards the camera (%.1f m)", went(at, way));
    seconds(1.0f);
    give(24, 20);
    key(SDL_SCANCODE_LCTRL, true), seconds(0.5f), key(SDL_SCANCODE_LCTRL, false), seconds(0.5f);
    const int left = ammo();
    mouse_button(SDL_BUTTON_LEFT, true), seconds(0.5f), mouse_button(SDL_BUTTON_LEFT, false), seconds(0.5f);
    check(left < 20 && ammo() == left, "left CTRL shoots, the left mouse button does not (%d, %d)", left, ammo());
    game::clear_weapons(), seconds(0.5f);
    PageGot = 0;
    mouse_button(SDL_BUTTON_X1, true), frames(3), mouse_button(SDL_BUTTON_X1, false), frames(3);
    check(PageGot == 1, "mouse button 4 opens the chat (%d)", PageGot);

    gMobileMenu.pendingScreen = (MenuScreen *)&PageGot;  // menu jeda terbuka
    key(SDL_SCANCODE_E, true);
    LIB_InputUpdate(1);
    const bool menu = LIB_KeyboardState(KK_E) == OSPS_ButtonPressed || LIB_KeyboardState(KK_E) == OSPS_ButtonDown;
    gMobileMenu.pendingScreen = NULL;
    key(SDL_SCANCODE_E, false);
    LIB_InputUpdate(1);
    check(menu && LIB_KeyboardState(KK_E) != OSPS_ButtonDown && LIB_KeyboardState(KK_W) != OSPS_ButtonDown, "GTA's own menu keeps the usual keys, and what is pressed there is let go");
    frames(5);

    // "Press ~k~~PED_FIREWEAPON~" dari server
    const auto shown = [](const char *control) { return std::string(game::control_key(control) ? game::control_key(control) : "-"); };
    const std::string fire = shown("PED_FIREWEAPON"), up = shown("GO_FORWARD"), yes = shown("CONVERSATION_YES"), none = shown("VEHICLE_RADIO_TRACK_SKIP");
    use_keys(usual_keys());
    check(fire == "L CTRL" && up == "E" && yes == "Y" && none == "-" && shown("PED_FIREWEAPON") == "MOUSE L" && shown("VEHICLE_ENTER_EXIT") == "F",
          "keys in the texts of a server: the player's own (%s, %s, %s; usual %s)", fire.c_str(), up.c_str(), yes.c_str(), shown("PED_FIREWEAPON").c_str());
    use_keys(keys);

    keys["left"] = "KeyE";
    check(!valid_keys(keys), "two on one key are refused");
    use_keys(keys);
    check(changed_keys_json() == "{}" && mc_pc_key_meaning(SDL_SCANCODE_E) == SDL_SCANCODE_E, "and the usual ones are used");
    keys = usual_keys(), keys["left"] = "Escape";
    const bool escape = valid_keys(keys);
    keys = usual_keys(), keys.erase("voice");
    check(!escape && !valid_keys(keys), "ESC, or a set that is not complete: refused");
    seconds(0.5f);
}

// Tetapan launcher ke dalam tetapan GTA, dan balik (source/controls/pc_options.cpp)
static void options()
{
    printf("---- settings of the launcher\n");
    MobileSettings::Set(MS_MouseSensitivityX, 40), MobileSettings::Set(MS_MouseSensitivityY, 25);
    mc_pc_use_options();
    check(MobileSettings::Get(MS_MouseSensitivityY) == 25 && !mc_pc_steer_with_mouse && mc_pc_fly_with_mouse, "the same speed as in GTA: his own up-down speed stays");
    mc_pc_keep_options();
    check(!Kept, "saving GTA's settings without a change tells the launcher nothing");
    MobileSettings::Set(MS_MouseSensitivityX, 70), MobileSettings::Set(MS_DrawDistance, 55);
    mc_pc_keep_options(), mc_pc_keep_options();
    check(Kept == 1 && Chosen.mouse == 70 && Chosen.draw_distance == 55 && Chosen.picture == 100 && Chosen.fly_with_mouse, "changed in GTA's menu: the launcher shows it too, once (%d, %d, %d)",
          Kept, Chosen.mouse, Chosen.draw_distance);
    MobileSettings::Set(MS_MouseSensitivityX, 0), mc_pc_keep_options();
    MobileSettings::Set(MS_MouseSensitivityX, 40), MobileSettings::Set(MS_MouseSensitivityY, 40), mc_pc_keep_options();
    check(Kept == 3 && Chosen.mouse == 40, "down to nothing and up again: both are kept (%d, %d)", Kept, Chosen.mouse);
    mc_pc_use_options();
    check(MobileSettings::Get(MS_MouseSensitivityX) == 40, "closing the menu later does not bring the old value back");
}

// Tetingkap ditarik, dan ALT+ENTER (source/graphics/window_size.cpp). Enjin RenderWare dan fail susun atur GTA tiada di sini
static int CameraTold, LayoutRead;
RsEventStatus RsEventHandler(RsEvent event, void *param)  // rsCAMERASIZE: RwCam.cpp CameraSize
{
    CameraTold += event == rsCAMERASIZE;
    RsGlobal.screenWidth = ((RwRect *)param)->w, RsGlobal.screenHeight = ((RwRect *)param)->h;
    return rsEVENTPROCESSED;
}
void CTouchInterface::LoadTouchControls()
{
    const bool wide = (float)RsGlobal.screenWidth / RsGlobal.screenHeight >= 1.5f;  // tools/layout_check/gta_buttons.py
    float radar[] = {50.0f, wide ? 70.0f : 60.0f, 45.0f, 45.0f}, hud[] = {555.0f, wide ? 70.0f : 62.0f, 75.0f, 45.0f};
    mc_pc_fit_widget("WIDGET_POSITION_RADAR", radar), mc_pc_fit_widget("WIDGET_POSITION_PLAYER_INFO", hud);
    LayoutRead++;
    m_WidgetPosition[WIDGET_POSITION_RADAR] = WidgetPosition(radar[0], radar[1], radar[2], radar[3]);
    m_WidgetPosition[WIDGET_POSITION_PLAYER_INFO] = WidgetPosition(hud[0], hud[1], hud[2], hud[3]);
}
static void window_size()
{
    printf("---- the window changes its size\n");
    CTouchInterface::LoadTouchControls(), CTouchInterface::CreateAll();
    CWidget *radar = NULL;
    const auto follow = [&](int w, int h, bool full) {
        WindowNow[0] = w, WindowNow[1] = h, WindowNow[2] = full;
        const int told = CameraTold;
        const bool changes = w != RsGlobal.screenWidth || h != RsGlobal.screenHeight;
        mc_pc_follow_window(), mc_pc_follow_window();
        frames(2);
        radar = CTouchInterface::GetWidget(CTouchInterface::WIDGET_RADAR);
        return RsGlobal.screenWidth == w && RsGlobal.screenHeight == h && windowSize[0] == w && windowSize[1] == h && CameraTold == told + changes;
    };
    const auto shape = [&](const char *when) {
        const CRect r = radar->GetScreenRect(), i = CTouchInterface::GetWidget(CTouchInterface::WIDGET_PLAYER_INFO)->GetScreenRect();
        const float w = std::fabs(r.right - r.left), h = std::fabs(r.top - r.bottom), top = std::fmin(r.top, r.bottom), info = std::fmin(i.top, i.bottom);
        check(r.left >= 0.0f && top >= 0.0f && std::fabs(w / h - 1.0f) < 0.01f && r.right < 0.25f * RsGlobal.screenWidth, "%s: the radar is round, in its corner (%.0f %.0f, %.0f x %.0f)",
              when, r.left, top, w, h);
        check(info >= 0.0f && i.right <= RsGlobal.screenWidth && i.left > 0.7f * RsGlobal.screenWidth, "%s: weapon and money in the other one (%.0f - %.0f, from %.0f)", when, i.left, i.right, info);
    };
    Chosen.picture = 60;
    mc_pc_window_mode(true), MobileSettings::Set(MS_Resolution, 60), mc_pc_keep_options();
    check(follow(1920, 1080, true) && MobileSettings::Get(MS_Resolution) == 60, "full screen, the size of the picture is his (%d)", MobileSettings::Get(MS_Resolution));
    shape("1920 x 1080");
    int read = LayoutRead;
    check(follow(1280, 720, false) && LayoutRead == read, "a window: the camera is told once");
    check(MobileSettings::Get(MS_Resolution) == 100, "its picture is as large as the window (%d)", MobileSettings::Get(MS_Resolution));
    shape("1280 x 720");
    check(follow(1024, 768, false) && LayoutRead == read + 1, "pulled to 4:3: the places of the other layout are read");
    shape("1024 x 768");
    check(follow(2560, 1080, true) && LayoutRead == read + 2 && MobileSettings::Get(MS_Resolution) == 60, "ALT+ENTER on a wide monitor (%d)", MobileSettings::Get(MS_Resolution));
    shape("2560 x 1080");
    follow(3840, 1080, true), shape("3840 x 1080");
    follow(2560, 1080, true);
    WindowNow[0] = 0;
    mc_pc_follow_window();
    check(RsGlobal.screenWidth == 2560, "minimized: nothing changes");
    check(follow(1920, 1080, true), "and back");
    seconds(1.0f);
    check(touch_buttons() == 0, "no touch button came with the new layout (%d)", touch_buttons());
}

// Perkara yang sama pada 30, 60, 90 dan 120 FPS (had FPS launcher): GTA mudah alih ditulis untuk 30
struct Value
{
    std::string first;  // nama
    float second;       // nilai
    float allowed;      // beza yang dibenarkan daripada 60 FPS
    bool from60;        // 30 FPS tak dibanding: di situ GTA asal dibiarkan (lebih lembut kepada pemain)
};
static std::vector<Value> Measured;
static void measure(const char *what, float value, float allowed = 0.08f, bool from60 = false)
{
    Measured.push_back(Value{what, value, allowed, from60});
}
static float flat_speed()
{
    return Car->m_vecMoveSpeed.Magnitude2D() * 50.0f;
}
static float heading()
{
    const CVector f = Car->GetMatrix().GetForward();
    return std::atan2(f.y, f.x);
}
static void measure_ped()
{
    game::clear_weapons();
    Own->SetPosition(CVector(1044.3f, 1003.7f, 21.0f));
    seconds(1.5f);
    CVector at = Own->GetPosition();
    key(SDL_SCANCODE_W, true), seconds(1.0f);
    at = Own->GetPosition(), seconds(2.0f);
    measure("running, m in 2 s", dist(at, Own->GetPosition()));
    key(SDL_SCANCODE_SPACE, true), seconds(1.0f);
    at = Own->GetPosition(), seconds(2.0f);
    measure("sprinting, m in 2 s", dist(at, Own->GetPosition()));
    key(SDL_SCANCODE_SPACE, false), seconds(1.0f);
    at = Own->GetPosition();
    float highest = 0.0f, landed = 0.0f;
    key(SDL_SCANCODE_LSHIFT, true), seconds(0.1f), key(SDL_SCANCODE_LSHIFT, false);
    for (float t = 0.0f; t < 2.0f; t += FrameMs / 1000.0f)
    {
        frame();
        highest = std::fmax(highest, Own->GetPosition().z - at.z);
        if (Own->GetPosition().z - at.z > 0.1f)
            landed = t;
    }
    measure("running jump, highest m", highest);
    measure("running jump, s in the air", landed);
    key(SDL_SCANCODE_W, false), seconds(1.0f);

    Own->m_nHealth = 100.0f;
    Own->SetPosition(CVector(1044.3f, 1003.7f, 41.0f));
    Own->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    float fastest = 0.0f, falling = 0.0f;
    for (float t = 0.0f; t < 4.0f; t += FrameMs / 1000.0f)
    {
        frame();
        fastest = std::fmin(fastest, Own->m_vecMoveSpeed.z * 50.0f);
        if (Own->GetPosition().z > 21.5f)
            falling = t;
    }
    measure("20 m fall, s", falling);
    measure("20 m fall, m/s at the ground", -fastest);
    measure("20 m fall, health left", Own->m_nHealth);
    Own->m_nHealth = 100.0f;
    seconds(4.0f);

    // jatuh dari bangunan selepas ditembak di tepinya: GTA berhenti kalau dia "tersangkut" (laju kecil selama beberapa frame)
    Own->Teleport(CVector(1044.3f, 1003.7f, 41.0f), false);
    Own->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    CTaskSimpleInAir *fall = new CTaskSimpleInAir(false, true, false);
    float over = 0.0f;
    for (bool done = false; over < 5.0f && !done; over += FrameMs / 1000.0f)
        done = fall->ProcessPed(Own), frame();
    measure("falling to death from 20 m, m fallen when it is over", 41.0f - Own->GetPosition().z);
    delete fall;
    Own->m_nHealth = 100.0f;
    seconds(4.0f);
}
static void measure_guns()
{
    const struct
    {
        uint8_t id;
        const char *name;
    } guns[] = {{24, "Deagle"}, {28, "Uzi"}, {31, "M4"}, {38, "Minigun"}, {25, "Shotgun"}};  // flamethrower perlukan fail FX; gelungnya sama dengan minigun
    for (const auto &g : guns)
    {
        give(g.id, 5000);
        mouse_button(SDL_BUTTON_RIGHT, true), seconds(1.0f);
        const int before = ammo();
        mouse_button(SDL_BUTTON_LEFT, true), seconds(6.0f), mouse_button(SDL_BUTTON_LEFT, false);
        // minigun: gelungnya 1/30 s, dibundarkan ke frame penuh oleh GTA (SA-MP PC pun begitu): 20% lebih pada 120 FPS, dibiarkan
        // shotgun: isi semula setiap tembakan (weapon.dat: klip 1), jadi 11 tembakan sahaja; satu lebih atau kurang = hujung tetingkap 6 s
        measure((std::string(g.name) + ", shots in 6 s").c_str(), before - ammo(), g.id == 38 ? 0.21f : g.id == 25 ? 0.10f : 0.08f);
        mouse_button(SDL_BUTTON_RIGHT, false), seconds(1.5f);
    }
    game::clear_weapons();
}
static void held(SDL_Scancode k, float s, float &turned_by)  // darjah badan berpusing semasa kekunci ditekan
{
    float last = heading();
    turned_by = 0.0f;
    key(k, true);
    for (float t = 0.0f; t < s; t += FrameMs / 1000.0f)
    {
        frame();
        turned_by += std::remainder(heading() - last, 6.2831853f) * 57.29578f, last = heading();
    }
    key(k, false);
}
static void measure_car(int model, const char *name)
{
    char text[100];
    const auto say = [&](const char *what, float value) { snprintf(text, sizeof(text), "%s, %s", name, what), measure(text, value); };
    board(model, 21.0f, 0, 1004.3f, -380.0f);
    seconds(1.0f);
    CVector at = Car->GetPosition();
    const float straight = heading();
    key(SDL_SCANCODE_W, true), seconds(2.0f);
    say("m/s after 2 s", flat_speed());
    seconds(3.0f);
    say("m/s after 5 s", flat_speed());
    say("m in 5 s", dist(at, Car->GetPosition()));
    seconds(7.0f);
    say("m/s after 12 s", flat_speed());
    key(SDL_SCANCODE_W, false);
    const float off = std::fabs(std::remainder(heading() - straight, 6.2831853f)) * 57.29578f;
    check(off < 2.0f, "%s at %.0f FPS drives straight without steering (%.2f degrees off after 12 s)", name, 1000.0f / FrameMs, off);
    const float rolling = flat_speed();
    seconds(2.0f);
    say("% of the speed left, rolling 2 s", 100.0f * flat_speed() / rolling);
    at = Car->GetPosition();
    key(SDL_SCANCODE_S, true);
    for (float t = 0.0f; t < 15.0f && speed() > 0.2f; t += FrameMs / 1000.0f)
        frame();
    key(SDL_SCANCODE_S, false);
    say("m to stop", dist(at, Car->GetPosition()));
    check(Own->m_nPedFlags.bInVehicle, "%s at %.0f FPS: still sitting on it", name, 1000.0f / FrameMs);
    leave();
    board(model, 21.0f, 0, 1004.3f, 900.0f);
    seconds(1.0f);
    key(SDL_SCANCODE_W, true), seconds(1.5f);
    float turned_by;
    held(SDL_SCANCODE_A, 2.0f, turned_by);
    key(SDL_SCANCODE_W, false);
    say("degrees turned in 2 s", turned_by);
    leave();
}
static void measure_aircraft()
{
    float turned_by;
    board(MODEL_POLMAV);
    const float ground = Car->GetPosition().z;
    key(SDL_SCANCODE_W, true);
    float t = 0.0f;
    for (; t < 12.0f && Car->GetPosition().z < ground + 1.0f; t += FrameMs / 1000.0f)
        frame();
    key(SDL_SCANCODE_W, false);
    measure("helicopter, s from engine start to 1 m up", t);
    leave();
    board(MODEL_POLMAV, 120.0f);
    ((CAutomobile *)Car)->m_aWheelAngularVelocity[1] = 0.22f;  // rotor laju penuh
    const float z = Car->GetPosition().z;
    key(SDL_SCANCODE_W, true), seconds(4.0f);
    measure("helicopter, m up in 4 s", Car->GetPosition().z - z);
    held(SDL_SCANCODE_Q, 2.0f, turned_by);
    measure("helicopter, degrees turned in 2 s", turned_by);
    seconds(1.0f);
    key(SDL_SCANCODE_UP, true), seconds(1.0f), key(SDL_SCANCODE_UP, false);
    measure("helicopter, nose up/down after 1 s, degrees", std::asin(Car->GetMatrix().GetForward().z) * 57.29578f);
    key(SDL_SCANCODE_UP, true), seconds(3.0f), key(SDL_SCANCODE_UP, false);
    measure("helicopter, m/s forward after 4 s", flat_speed());
    key(SDL_SCANCODE_W, false);
    leave();
    board(MODEL_RUSTLER, 400.0f);
    Car->m_vecMoveSpeed = CVector(0.0f, 0.8f, 0.0f);  // 40 m/s
    const float high = Car->GetPosition().z;
    key(SDL_SCANCODE_W, true), seconds(6.0f);
    measure("aeroplane, m/s after 6 s", Car->m_vecMoveSpeed.Magnitude() * 50.0f);
    // sudut sayap GTA dikira selepas graviti satu frame ditambah: 0.8 m beza ketinggian dari 60 ke 120 FPS selepas 6 s terbang, dibiarkan
    measure("aeroplane, height after 6 s of flight that starts at 100 m", 100.0f + Car->GetPosition().z - high, 0.025f);
    const float nose = std::asin(Car->GetMatrix().GetForward().z);
    key(SDL_SCANCODE_DOWN, true), seconds(1.0f), key(SDL_SCANCODE_DOWN, false);
    measure("aeroplane, degrees pulled up in 1 s", (std::asin(Car->GetMatrix().GetForward().z) - nose) * 57.29578f);
    key(SDL_SCANCODE_W, false);
    leave();
}
static void measure_boat()
{
    float turned_by;
    Sea = true;
    board(MODEL_SPEEDER, 0.5f, 0, -1000.0f, -1000.0f);
    seconds(2.0f);
    key(SDL_SCANCODE_W, true), seconds(4.0f);
    measure("boat, m/s after 4 s", flat_speed());
    seconds(16.0f);
    measure("boat, m/s after 20 s", flat_speed());
    held(SDL_SCANCODE_A, 2.0f, turned_by);
    measure("boat, degrees turned in 2 s", turned_by);
    key(SDL_SCANCODE_W, false);
    key(SDL_SCANCODE_S, true), seconds(3.0f);
    measure("boat, m/s after 3 s of braking", speed());
    key(SDL_SCANCODE_S, false);
    leave();
    Sea = false;
}
// 2 m di atas jalan mesti jatuh: SetVehiclePos dengan pemandu, dan CreateVehicle yang kosong. (SetVehiclePos pada kenderaan kosong yang dah berhenti
// memang kekal di udara, macam SA-MP: open.mp/docs/scripting/functions/SetVehiclePos.)
static void measure_fall(int model, const char *name)
{
    char text[100];
    board(model, 21.0f, 0, 1004.3f, 900.0f);
    seconds(1.0f);
    const uint16_t id = game::vehicle_id_of(Car);
    game::vehicle_position(id, 1004.3f, 880.0f, 23.0f);
    seconds(1.5f);
    snprintf(text, sizeof(text), "%s put 2 m above the road with its driver, m fallen", name);
    measure(text, 23.0f - Car->GetPosition().z);
    leave();
    CVehicle *v = spawn(NextId++, model, 1034.3f, 1003.7f, 23.0f);
    seconds(1.5f);
    snprintf(text, sizeof(text), "%s created 2 m above the road, nobody in it, m fallen", name);
    measure(text, 23.0f - v->GetPosition().z);
    game::vehicle_destroy(game::vehicle_id_of(v));
    seconds(0.3f);
}
static void measure_fire()
{
    board(MODEL_INFERNUS);
    Car->m_nHealth = 200.0f;
    float t = 0.0f;
    for (; t < 20.0f && Car->GetStatus() != STATUS_WRECKED; t += FrameMs / 1000.0f)
        frame();
    measure("burning car, s until it explodes", t);
    Own->m_nHealth = 100.0f;
    leave();
}
static void measure_small()  // kiraan setiap frame dalam GTA: enjin rosak, kaca jatuh, serpihan, hujan
{
    board(MODEL_INFERNUS);
    Car->m_nHealth = 900.0f;
    ((CAutomobile *)Car)->Damage.SetEngineStatus(ENGINE_STATUS_MAX);
    seconds(3.0f);
    measure("broken engine, health lost in 3 s", 900.0f - Car->m_nHealth);
    leave();

    CFallingGlassPane pane;
    pane.Matrix.SetUnity();
    pane.MoveSpeed = CVector(0.0f, 0.0f, 0.0f), pane.Spin = CVector(0.0f, 0.0f, 0.02f);
    pane.TimeOfActivation = 0, pane.GroundZ = -1000.0f, pane.Active = true, pane.bShattered = pane.bWindScreen = false;
    for (float t = 0.0f; t < 0.999f; t += FrameMs / 1000.0f)
        frame(), pane.Update();
    measure("falling glass, degrees turned in 1 s", std::atan2(pane.Matrix.yx, pane.Matrix.xx) * 57.29578f);

    struct Pieces  // medan BreakObject_c, yang semuanya peribadi
    {
        bool8 smashed, active, sparks, last;
        int32 count;
        BreakGroup_t *groups;
        int32 age;
        float ground;
        RwV3d normal;
    };
    static_assert(sizeof(Pieces) == sizeof(BreakObject_c), "BreakObject_c changed");
    BreakObject_c object;
    Pieces &pieces = *(Pieces *)&object;
    memset((void *)&pieces, 0, sizeof(pieces));
    pieces.groups = new BreakGroup_t[1];
    memset((void *)pieces.groups, 0, sizeof(BreakGroup_t));
    pieces.groups[0].m_atRest = true, pieces.groups[0].m_timer = 90;
    pieces.count = 1, pieces.active = true;
    float gone = 0.0f;
    for (; gone < 9.0f && pieces.active; gone += FrameMs / 1000.0f)
        frame(), object.Update(CTimer::GetTimeStep());
    pieces.groups = NULL, pieces.count = 0;
    measure("broken pieces, s until they are gone", gone);

    int drops = 0;
    for (float t = 0.0f; t < 2.999f; t += FrameMs / 1000.0f)
        frame(), drops += !mc_samp_extra_frame();
    measure("rain, times drops are added in 3 s", drops);
}
static void measure_harm()  // yang mengambil nyawa atau kenderaan pemain
{
    board(MODEL_INFERNUS);
    seconds(0.5f);
    CMatrix &m = (CMatrix &)Car->GetMatrix();
    const CVector at = Car->GetPosition();
    float t = 0.0f;
    for (; t < 12.0f && Car->m_nHealth > 249.5f; t += FrameMs / 1000.0f)
    {
        m.SetRotateY(3.14159f);  // kotak ujian bergolek balik sendiri: tahan di atas bumbungnya
        m.GetTranslate() = at + CVector(0.0f, 0.0f, 0.3f);
        Car->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f), Car->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
        frame();
    }
    measure("car on its roof, s until it burns", t, 0.3f, true);  // diperiksa setiap 32 frame: 1.5 s + 0 - 0.5 s
    leave();
    Own->m_nHealth = 100.0f;

    board(MODEL_INFERNUS);
    seconds(0.5f);
    CMatrix &side = (CMatrix &)Car->GetMatrix();
    const CVector here = Car->GetPosition();
    side.SetRotateY(1.25f);
    side.GetTranslate() = here + CVector(0.0f, 0.0f, 0.55f);
    for (t = 0.0f; t < 6.0f && Car->GetMatrix().GetUp().z < 0.95f; t += FrameMs / 1000.0f)
        frame();
    measure("car on its side, s until it is on its wheels", t, 0.08f, true);
    leave();

    Sea = true;
    Own->Teleport(CVector(-996.0f, -1000.0f, 0.5f), false);
    frames(5);
    CVehicle *v = spawn(NextId++, MODEL_INFERNUS, -1000.0f, -1000.0f, 0.5f);
    for (t = 0.0f; t < 60.0f && v->GetPosition().z > -3.0f; t += FrameMs / 1000.0f)
        frame(), Own->m_nHealth = 100.0f;
    measure("car in the sea, s until it is 3 m under", t, 0.08f, true);
    game::vehicle_destroy(game::vehicle_id_of(v));
    Sea = false;
    Own->Teleport(CVector(1044.3f, 1043.7f, 21.0f), false);
    seconds(1.0f);

    // gas pemedih mata: 10% setiap frame. Nyawa hilang dalam 15 s, purata 12 kaleng
    float gas = 0.0f;
    for (int n = 0; n < 12; ++n)
    {
        Own->Teleport(CVector(1044.3f, 1003.7f, 21.0f), false);
        seconds(0.3f);
        Own->m_nHealth = 100.0f;
        CProjectileInfo::AddProjectile(Own, WEAPONTYPE_TEARGAS, Own->GetPosition() + CVector(0.0f, 1.5f, -0.5f), 0.0f, NULL, NULL);
        seconds(15.0f);
        gas += 100.0f - Own->m_nHealth;
        CProjectileInfo::RemoveAllProjectiles();
        seconds(0.5f);
    }
    Own->m_nHealth = 100.0f;
    measure("tear gas, health lost in 15 s", gas / 12.0f, 0.25f, true);  // rawak

    // api 1.5 m dari kereta kosong: 1 dalam 32 setiap frame. Masa sampai kereta terbakar, purata 40 kali
    float caught = 0.0f;
    for (int n = 0; n < 40; ++n)
    {
        CVehicle *near_fire = spawn(NextId++, MODEL_INFERNUS, 1034.3f, 1003.7f, 21.0f);
        frames(3);
        gFireManager.StartFire(near_fire->GetPosition() + CVector(1.5f, 0.0f, -0.4f), 0.8f, false, NULL, 20000, 0, true);
        float s = 0.0f;
        for (; s < 10.0f && !near_fire->m_pFire; s += FrameMs / 1000.0f)
            frame(), gFireManager.Update();
        caught += s;
        gFireManager.ExtinguishPoint(near_fire->GetPosition(), 20.0f);
        game::vehicle_destroy(game::vehicle_id_of(near_fire));
        frames(3);
    }
    measure("a car beside a fire, s until it burns", caught / 40.0f, 0.35f, true);  // rawak

    // molotov membakar selama 3 s: GTA mengira frame letupan dalam satu bait
    CExplosion::AddExplosion(NULL, NULL, EXP_TYPE_MOLOTOV, CVector(1010.0f, 1010.0f, 20.5f), 0, false, 0.0f, true);
    for (t = 0.0f; t < 8.0f && CExplosion::TestForExplosionInArea(EXP_TYPE_MOLOTOV, 1000.0f, 1020.0f, 1000.0f, 1020.0f, 10.0f, 30.0f); t += FrameMs / 1000.0f)
        frame();  // CWorld::Process sudah memanggil CExplosion::Update
    CExplosion::ClearAllExplosions();
    gFireManager.ExtinguishPoint(CVector(1010.0f, 1010.0f, 20.5f), 50.0f);
    Own->m_nHealth = 100.0f;
    measure("a molotov burns, s", t);

    // memanjat macam pemain: W ke dinding, SHIFT ditahan sampai berdiri di atas. Dinding 1.6 - 2.6 m, 5 jarak
    float lost = 0.0f, worst = 0.0f, worst_wall = 0.0f;
    int climbed = 0, up = 0;
    for (float h = 1.6f; h < 2.65f; h += 0.1f)
        for (float from = 1.0f; from < 2.05f; from += 0.25f)
        {
            CBuilding *wall = new CBuilding();
            wall->SetModelIndexNoCreate(3001);
            wall->SetPosition(CVector(1044.3f, 970.0f, 20.0f + h - 0.5f));  // kotak 20 x 20 x 1 m, tepinya di y = 960
            CWorld::Add(wall);
            Own->Teleport(CVector(1044.3f, 960.0f - from, 21.0f), false);
            Own->SetHeading(0.0f), Own->m_fDesiredHeading = 0.0f;
            seconds(0.4f);
            Own->m_nHealth = 100.0f;
            key(SDL_SCANCODE_W, true), seconds(0.2f), key(SDL_SCANCODE_LSHIFT, true);
            bool climb = false;
            for (float s = 0.0f; s < 4.5f; s += FrameMs / 1000.0f)
            {
                frame();
                climb |= Own->GetPedIntelligence()->GetTaskClimb() != NULL;
                if (climb && Own->GetPosition().z > 20.0f + h + 0.7f)
                    key(SDL_SCANCODE_W, false);
            }
            key(SDL_SCANCODE_LSHIFT, false), key(SDL_SCANCODE_W, false);
            seconds(0.5f);
            climbed += climb;
            up += climb && Own->GetPosition().z > 20.0f + h + 0.7f;
            const float hurt = 100.0f - Own->m_nHealth;
            lost += hurt;
            if (hurt > worst)
                worst = hurt, worst_wall = h;
            Own->Teleport(CVector(1044.3f, 950.0f, 21.0f), false);
            CWorld::Remove(wall);
            delete wall;
            seconds(0.3f);
        }
    Own->m_nHealth = 100.0f;
    measure("walls climbed, of 55", up);
    check(climbed == 55 && lost < 0.5f, "%.0f FPS: climbing costs no health (%d walls, %.1f lost, the worst %.1f at %.1f m)", 1000.0f / FrameMs, climbed, lost, worst, worst_wall);
}
static void frame_rates()
{
    printf("---- the same things at 30, 60, 90 and 120 frames a second (%s)\n", RealData ? "real handling.cfg" : "handling numbers of the test");
    for (int j = 0; j < 62; ++j)  // jalan lurus 1.2 km ke lapangan ujian
        for (int i = 0; i < 2; ++i)
            make_floor(1000.0f + 20.0f * i, -400.0f + 20.0f * j, 20.0f);
    std::vector<std::vector<Value>> all;
    for (const int fps : {30, 60, 90, 120})
    {
        FrameMs = 1000.0f / fps;
        Measured.clear();
        measure_ped();
        measure_guns();
        measure_car(MODEL_INFERNUS, "car");
        measure_car(MODEL_NRG500, "motorbike");
        measure_car(MODEL_BMX, "bicycle");
        measure_aircraft();
        measure_boat();
        measure_fall(MODEL_INFERNUS, "car");
        measure_fall(MODEL_NRG500, "motorbike");
        measure_fall(MODEL_BMX, "bicycle");
        measure_fire();
        measure_small();
        measure_harm();
        all.push_back(Measured);
    }
    FrameMs = 16.0f;
    for (size_t i = 0; i < all[0].size(); ++i)
    {
        const float usual = all[1][i].second;  // 60: telefon dan PC biasa
        bool same = std::fabs(usual) > 0.1f;  // sifar di semua FPS = tiada apa berlaku, bukan sama
        for (const auto &one : all)
        {
            // 30 FPS: setiap tembakan tunggu frame seterusnya (33 ms), jadi boleh kurang, tak boleh lebih
            const bool waits = &one == &all[0] && one[i].first.find("shots") != std::string::npos && one[i].second < usual;
            const bool skipped = &one == &all[0] && one[i].from60;
            same = same && (waits || skipped || std::fabs(one[i].second - usual) <= one[i].allowed * std::fabs(usual));
        }
        check(same, "%s: %.2f, %.2f, %.2f, %.2f", all[0][i].first.c_str(), all[0][i].second, usual, all[2][i].second, all[3][i].second);
    }
}

int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    LogShown = getenv("MC_LOG") != NULL;
    RsGlobal.screenWidth = windowSize[0], RsGlobal.screenHeight = windowSize[1];
    // osw.cpp main
    ControlsManager.MakeControllerActionsBlank();
    ControlsManager.InitDefaultControlConfiguration();
    ControlsManager.InitDefaultControlConfigMouse(MousePointerStateHelper.GetMouseSetUp(), false);
    ControlsManager.InitDefaultControlConfigJoyPad(32);
    MobileSettings::Initialize();
    CTouchInterface::m_nMaxTouches = 2;
    CTouchInterface::CreateAll();

    // animasi ujian semuanya 1 saat; yang ni sependek dalam data, kalau tidak dia mula berlari dan berhenti lambat
    for (int id : {ANIM_STD_STARTWALK, ANIM_STD_RUNSTOP1, ANIM_STD_RUNSTOP2})
        AnimSeconds[std::to_string(ANIM_STD_PED) + ":" + std::to_string(id)] = 0.3f;
    start_game();
    start_vehicles();
    start_weapons();
    CObjectData::ms_aObjectInfo[0].m_fMass = 99999.0f;
    CDraw::ms_fAspectRatio = 16.0f / 9.0f;  // CDraw::CalculateAspectRatio, sebelum gambar pertama
    for (int i = 0; i < 20; ++i)
        for (int j = 0; j < 20; ++j)
            make_floor(860.0f + 20.0f * i, 860.0f + 20.0f * j, 20.0f);
    for (int item : {330, 342, 343, 344, 345, 354, 370, 1484, 1485, 1486, 1543, 1544, 1546, 1665, 1950, 2912, 3027, 3044, 3131})  // jetpack, payung, botol, ...
        if (!CModelInfo::GetModelInfo(item))
        {
            CModelInfo::AddAtomicModel(item)->SetColModel(&CModelInfo::GetModelInfo(WeaponModel)->GetColModel(), false);
            CStreaming::ms_aInfoForModel[item].SetStatus(STRINFO_LOADED);
        }
    CPlayerPed::SetupPlayerPed(0);
    Own = CWorld::Players[0].pPed;
    me()->SetInitialState(false);  // CREATE_PLAYER
    Own->GetPedIntelligence()->AddTaskDefault(new CTaskSimplePlayerOnFoot(), false);
    Own->SetPosition(CVector(1044.3f, 1043.7f, 21.0f));  // bukan di sempadan dua petak: garis kaki GTA tak kena apa-apa
    Own->m_nHealth = 100.0f;
    CGameLogic::GameState = CGameLogic::GAMESTATE_PLAYING;
    TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
    walking();
    page();
    server_menu();
    shop_keys();
    pause_map();
    looking();
    aiming();
    targets();
    server_keys();
    fists();
    jetpack();
    hands_up();
    parachute();
    watching();
    kinds();
    driving();
    siren();
    bikes();
    special();
    hydraulics();
    flying();
    mouse_steering();
    riding();
    changed_keys();
    options();
    window_size();
    frame_rates();
    gamepad();
    printf("pc_controls_check: %d failed\n", Failed);
    return Failed != 0;
}
