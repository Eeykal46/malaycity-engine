// C++, source/controls/pc_controls.h, PC (MC_PC_CONTROLS). Dimasukkan oleh source/doors/mc_doors.h.
// Kawalan papan kekunci + tetikus macam GTA SA PC. Source mudah alih masih ada CControllerConfigManager Rockstar (jadual kekunci lalai PC),
// yang mengisi CPad::NewState setiap frame; fungsi CPad::Get... mudah alih saja yang tak membacanya (skrin sentuh + CHID). Pintu
// CPad menghantar setiap fungsi ke McPcPad di bawah: jawapan yang sama dengan GTA SA PC, dari NewState / OldState.
// Rujukan: sa_modern (Almamu, GPL-3), src/Game/Core/Pad.cpp, Task/TaskPlayer.cpp, Core/Camera.cpp, Vehicles/*.cpp.
//
// Setiap pintu: "if (mc_keyboard_pad()) ...". Telefon: mc_keyboard_pad() = 0 semasa kompil, jadi pintu tu hilang dan kod telefon tak berubah.
#pragma once

class CAutomobile;
class CCam;
class CHeli;
class CMouseControllerState;
class CPad;
class CPed;
class CPlayerPed;
class CPlane;
class CVehicle;

// Satu fungsi bagi setiap fungsi CPad mudah alih yang ada pintu (nama sama; pad = this)
struct McPcPad
{
    static short GetSteeringLeftRight(CPad *pad);
    static short GetSteeringUpDown(const CPad *pad);
    static short GetCarGunUpDown(const CPad *pad, const CAutomobile *part_owner);
    static short GetCarGunLeftRight(const CPad *pad);
    static short GetPedWalkLeftRight(const CPad *pad);
    static short GetPedWalkUpDown(const CPad *pad);
    static bool GetLookLeft(const CPad *pad);
    static bool GetLookRight(const CPad *pad);
    static bool GetLookBehindForCar(const CPad *pad);
    static bool GetLookBehindForPed(const CPad *pad);
    static bool GetHorn(const CPad *pad);
    static bool HornJustDown(const CPad *pad);
    static bool GetHydraulicJump(const CPad *pad);
    static short GetCarGunFired(const CPad *pad);
    static short CarGunJustDown(const CPad *pad);
    static bool UseRocket(const CPad *pad);
    static short GetHandBrake(const CPad *pad);
    static short GetBrake(const CPad *pad);
    static short GetAccelerate(const CPad *pad);
    static bool GetAccelerateJustDown(const CPad *pad);
    static bool GetExitVehicle(const CPad *pad);
    static bool ExitVehicleJustDown(const CPad *pad, bool check_touch, const CVehicle *vehicle);
    static bool DropItemJustDown(const CPad *pad);
    static int GetWeapon(const CPad *pad, const CPed *ped);
    static bool WeaponJustDown(const CPad *pad, const CPed *ped);
    static signed char GetMeleeAttack(const CPad *pad);
    static signed char MeleeAttackJustDown(const CPad *pad);
    static bool GetBlock(const CPad *pad);
    static bool CycleWeaponLeftJustDown(const CPad *pad);
    static bool CycleWeaponRightJustDown(const CPad *pad);
    static bool ShiftTargetLeftJustDown(const CPad *pad);
    static bool ShiftTargetRightJustDown(const CPad *pad);
    static bool NextStationJustUp(const CPad *pad);
    static bool LastStationJustUp(const CPad *pad);
    static int GetEnterTargeting(const CPad *pad);
    static bool GetTarget(const CPad *pad);
    static bool GetDuck(const CPad *pad);
    static bool DuckJustDown(const CPad *pad);
    static bool GetAbortClimb(const CPad *pad);
    static bool GetBunnyHopDown(const CPad *pad);
    static bool GetJump(const CPad *pad);
    static bool JumpJustDown(const CPad *pad);
    static bool DiveJustDown(const CPad *pad);
    static bool GetSprint(const CPad *pad);
    static bool SprintJustDown(const CPad *pad);
    static short GetDisplayVitalStats(const CPad *pad, const CPed *ped);
    static bool CollectPickupJustDown(const CPad *pad);
    static bool GetForceCameraBehindPlayer(const CPad *pad);
    static bool SniperZoomIn(const CPad *pad);
    static bool SniperZoomOut(const CPad *pad);
    static short AimWeaponLeftRight(const CPad *pad);
    static short AimWeaponUpDown(const CPad *pad);
    static bool ConversationYesJustDown(const CPad *pad);
    static bool ConversationNoJustDown(const CPad *pad);
    static bool GetGroupControlForward(const CPad *pad, bool check_widget);
    static bool GetGroupControlBack(const CPad *pad, bool check_widget);
    static bool GroupControlForwardJustDown(const CPad *pad, bool check_widget);
    static bool GroupControlBackJustDown(const CPad *pad, bool check_widget);
};

struct McPcKey
{
    int key, mapping, negative, button;  // OSKeyboardKey, HIDMapping (-1 = hujung jadual), bNegate, MouseButtons
};

// Pintu yang jalan sebelum jenis input diketahui (masa mula). Telefon: tiada kesan
#ifdef MC_PC_CONTROLS
bool mc_pc_input_is_touch(void);                             // os_mouse.inl: tiada kekunci lagi, GTA dalam mod sentuhan
bool mc_pc_hides_pointer(void);                              // os_mouse.inl: penunjuk Windows disorok walau GTA melepaskannya
bool mc_pc_in_menu(void);                                    // os_mouse.inl: menu utama atau jeda GTA terbuka
const McPcKey *mc_pc_keys(void);                             // CHIDKeyboardPC::DoDefaultMappings: jadual kekunci PC
int mc_pc_key(int code);                                     // RsKeyToOSWKey: KK_... yang betul, -1 = jawapan GTA
void mc_pc_mouse_buttons(CMouseControllerState *supported);  // CMousePointerStateHelper::GetMouseSetUp: tetikus ada semua butang
void mc_pc_use_options(void);                                // Menu_SwitchOffToGame: tetapan launcher ke dalam GTA (pc_options.cpp)
void mc_pc_keep_options(void);                               // Menu_SaveSettings: dan balik ke launcher
void mc_pc_window_mode(bool full);                           // window_size.cpp: seluruh skrin atau tetingkap (pc_options.cpp)
static inline bool mc_pc_camera_follows(void) { return true; }  // CCamera::GetCamDirectlyBehind: telefon mengunci kamera di belakang pesawat
#else
static inline bool mc_pc_camera_follows(void) { return false; }
static inline const McPcKey *mc_pc_keys(void) { return 0; }
static inline int mc_pc_key(int) { return -1; }
static inline void mc_pc_mouse_buttons(CMouseControllerState *) {}
static inline void mc_pc_use_options(void) {}
static inline void mc_pc_keep_options(void) {}
#endif
void mc_pc_mouse_moved(float *x, float *y);            // CPad::UpdatePads: gerakan tetikus frame ni (platform/pc/cpp/os_mouse.inl)
void mc_pc_mouse_wheel(CMouseControllerState *state);  // CPad::UpdateMouse: roda frame ni
bool mc_pc_no_widget(int widget, int frames);          // CTouchInterface: butang skrin yang tiada dalam mod papan kekunci

// Kamera (Camera.cpp)
int mc_pc_look(float x, float y, float fov, float *beta, float *alpha);
int mc_pc_look_only(float x, float y, float fov, float *beta, float *alpha);
int mc_pc_follow_alpha(float fov, float rest, float *alpha);
bool mc_pc_car_look(CCam *cam, CVehicle *vehicle, bool in_car, int looking, float *beta, float *alpha, float *target_alpha);
int mc_pc_car_zoom(int zoom, bool no_first_person);
int mc_pc_ped_zoom(int zoom);
void mc_pc_release_aim(void);

// Kekunci pemain sekarang untuk satu kawalan GTA ("PED_FIREWEAPON" = "MOUSE L"); NULL = gamepad, atau kawalan yang tiada kekunci. Telefon:
// NULL semasa kompil
#ifdef MC_PC_CONTROLS
const char *mc_pc_control_name(const char *control);
#else
#define mc_pc_control_name(control) ((const char *)0)
#endif

// Senjata dan jetpack (TaskPlayer.cpp, TaskJumpFall.cpp). weapon = eWeaponType
int mc_pc_first_person_weapon(int weapon);
int mc_pc_aim_step(CPlayerPed *ped, int weapon);
void mc_pc_jetpack(CPlayerPed *ped, float move_blend, signed char *thrust, signed char stop);

// Kenderaan (Vehicle.cpp, Planes.cpp, Heli.cpp)
extern bool mc_pc_fly_with_mouse, mc_pc_steer_with_mouse;  // launcher > Settings > Controls
void mc_pc_siren(CVehicle *vehicle);
float mc_pc_mouse_steering(CVehicle *vehicle, float steer);
void mc_pc_missile_lock(CPlane *plane);
void mc_pc_plane(CPlane *plane, const CPad *pad);
float mc_pc_plane_yaw(CPlane *plane, const CPad *pad);
void mc_pc_nozzle(CPlane *plane, const CPad *pad);
void mc_pc_heli(CHeli *heli, const CPad *pad);
bool mc_pc_flight_button(int mapping);
bool mc_pc_mouse_drives(const CVehicle *vehicle, const CPad *pad);

// Baris pertama fungsi kapal terbang / helikopter yang GTA mudah alih beri cabang papan kekunci sendiri: selepas baris ni, "CHID" dalam
// fungsi tu ialah struktur ni. Dengan papan kekunci PC, jenis input bukan salah satu yang GTA kenal, jadi cabang tu dilangkau.
#ifdef MC_PC_CONTROLS
#define MC_PC_FLIGHT_KEYS()                                                                                                     \
    struct CHID : ::CHID                                                                                                        \
    {                                                                                                                           \
        static HIDInputType GetInputType() { return mc_keyboard_pad() ? (HIDInputType)3 : ::CHID::GetInputType(); }             \
        static bool IsReleased(HIDMapping m) { return mc_keyboard_pad() ? mc_pc_flight_button(m) : ::CHID::IsReleased(m); }     \
    }
#else
#define MC_PC_FLIGHT_KEYS() (void)0
#endif
