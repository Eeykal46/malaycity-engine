// C++, source/samp/game_mobile/player_gta.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Jambatan pemain sendiri SA-MP -> GTA (source/samp/core/game.h), fasa S2. Panggil fungsi dan pembolehubah GTA ikut nama
// dari source (game/gtasa-android-matching), tiada hook, tiada alamat. Rujukan: client Android lama
// (game/playerped.cpp, game/Camera.cpp, game/game.cpp, net/localplayer.cpp Spawn, net/netgame.cpp
// ProcessLoadingScreen). Client lama guna ScriptCommand untuk banyak benda; di sini badan pengendali opcode yang sama
// (Control/script*.cpp) dipanggil terus: 01B4 SET_PLAYER_CONTROL, 04D7 FREEZE_CHAR_POSITION, 0173 SET_CHAR_HEADING,
// 04BB SET_AREA_VISIBLE, 0860 SET_CHAR_AREA_VISIBLE, 04E4 REQUEST_COLLISION, 015F/0160 kamera tetap, 0373 + 02EB
// kamera belakang pemain, 018C bunyi, 06D7 keretapi, SET_PLAYER_MODEL (skin), SET_CHAR_HEALTH 0 (mati).
#include "../core/game.h"
#include "../core/local_player.h"

#include "mc_doors.h"
#include "mc_samp.h"
#include "../core/network.h"
#include "remote_gta.h"

#include "Code/Animation/AnimManagerData.h"
#include "Code/Audio/AudioEngine.h"
#include "Code/Collision/ColStore.h"
#include "Code/Control/entryexits.h"
#include "Code/Control/gamelogic.h"
#include "Code/Control/restart.h"
#include "Code/Control/script.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Game.h"
#include "Code/Core/Pad.h"
#include "Code/Core/TimeCycle.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/dma.h"
#include "Code/Core/player.h"
#include "Code/Event/Events.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/FrontEnd/hud.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/PedModelInfo.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Draw.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Task/TaskBasic.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskManager.h"
#include "Code/Vehicles/train.h"
#include "Code/Weapons/WeaponInfo.h"

#include <algorithm>
#include <cmath>

namespace
{
// client lama ProcessLoadingScreen: ped disimpan di bukit Verdant Bluffs (tak nampak), kamera atas Los Santos
const CVector ParkPosition(1133.0504f, -2038.4034f, 69.1f);
const CVector LoadingCamera(1093.0f, -2036.0f, 90.0f);
const CVector LoadingLookAt(384.0f, -1557.0f, 20.0f);

int32 PendingSkin = -1;  // skin diminta masa ped dalam kenderaan / mati: dipakai bila ped berjalan kaki
unsigned LogCount;

bool log_ok()
{
    ++LogCount;
    return LogCount <= 80 || LogCount % 100 == 0;
}

CPlayerPed *ped()
{
    return FindPlayerPed(-1);
}

bool is_dying(CPlayerPed *p)
{
    return p->GetPedState() == PED_DIE || p->GetPedState() == PED_DEAD;
}

// client lama CGame::DisplayHUD (dua bait = CTheScripts::bDisplayHud + CHud::bScriptDontDisplayRadar, sama dengan
// opcode DISPLAY_HUD + DISPLAY_RADAR). S11c: HudWanted = keadaan yang aliran SA-MP mahu (skrin muat / pilih kelas
// sorok, spawn tunjuk); mod pilih TextDraw sorok sementara di atasnya, jadi spawn semasa mod pilih tak tunjuk HUD dan
// HUD kembali ikut HudWanted bila mod pilih tamat. DrunkHud: tahap mabuk > 5000, HudOff: F7 / F10 (sama, sementara).
bool HudWanted = true;
bool SelectMode, DrunkHud, HudOff;

bool hud_wanted_now()
{
    return HudWanted && !SelectMode && !DrunkHud && !HudOff;
}

void apply_hud()
{
    const bool show = hud_wanted_now();
    CTheScripts::bDisplayHud = show;
    CHud::bScriptDontDisplayRadar = !show;
}

void hud(bool show)
{
    HudWanted = show;
    apply_hud();
}

unsigned InteriorOrders, CameraOrders;

// S11c: bit kawalan sendiri dalam CPad::DisablePlayerControls (GTA guna 0x1-0x100: kamera, kren, garaj, ped, fade,
// skrip 0x20, telefon, cutscene, shortcut). Bukan 0 = kawalan pemain mati + CTouchInterface::Update matikan widget
// (butang sentuh pudar), tanpa sentuh bit skrip 0x20 TogglePlayerControllable server. Dipasang / dibuang setiap frame:
// menu jeda GTA simpan + pulih nilai penuh (CachePlayerControls / RestorePlayerControls).
constexpr UInt16 SelectControls = 0x8000;
constexpr UInt16 ScriptControls = 0x20;

// Pemain yang server bekukan (TogglePlayerControllable) masih nampak radar, wang dan nyawa dalam SA-MP PC; GTA mudah alih menyorok
// setiap widget selagi kawalan mati, kecuali yang bertanda ni. Mengetik radar masih membuka menu jeda, macam ESC.
void keep_hud(bool frozen)
{
    for (const CTouchInterface::WidgetIDs id : {CTouchInterface::WIDGET_RADAR, CTouchInterface::WIDGET_PLAYER_INFO})
        if (CWidget *w = CTouchInterface::GetWidget(id))
            w->SetFlags(frozen ? w->GetFlags() | WIDGET_FLAG_ENABLED_IN_CUTSCENE : w->GetFlags() & ~WIDGET_FLAG_ENABLED_IN_CUTSCENE);
}

bool is_ped_model(int32 model)
{
    if (model < 0 || model >= NUM_MODEL_INFOS)
        return false;
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(model);
    return mi && mi->GetModelType() == MI_TYPE_PED;
}

// Kolisi kawasan tujuan dimuat dulu (CStreaming::LoadSceneCollision) supaya ped tak jatuh tembus tanah selepas pindah
// jauh. Client lama tahan ped sekejap selepas teleport jauh (MC_SpawnHoldStart); di sini kolisi dimuat terus.
void load_collision(const CVector &pos)
{
    if (CColStore::HasCollisionLoaded(pos, CGame::currArea))
        return;
    CTimer::Suspend();
    CStreaming::LoadSceneCollision(pos);
    CTimer::Resume();
}

// CPed::Teleport (client lama McTeleportLocalPlayer): pindah + bersihkan task, laju sifar. Teleport pemain mula dengan
// FlushImmediately: dalam kenderaan, task kereta dibatal segera (CTaskSimpleCarDrive::MakeAbortable =
// CTaskSimpleCarSetPedOut) = keluar serta-merta ke kedudukan baru tanpa RPC 154, sama SA-MP SetPlayerPos (a_samp:
// "instantly remove them from the vehicle"; client lama RemoveFromVehicleAndPutAt; skrip WARP_CHAR_FROM_CAR_TO_COORD)
void move_to(CPlayerPed *p, const CVector &pos)
{
    load_collision(pos);
    if (p->m_nPedFlags.bInVehicle)
        mc_samp_log("move while in a vehicle: out of the vehicle to (%.2f, %.2f, %.2f)", pos.x, pos.y, pos.z);
    p->Teleport(pos, false);
}

// COMMAND_SET_PLAYER_MODEL GTA + client lama CPlayerPed::SetModelIndex (swap_ped_model: animasi + task kekal sah).
void apply_skin(CPlayerPed *p, int32 model)
{
    PendingSkin = -1;
    const int32 old = (int32)p->GetModelIndex();
    if (old == model)
        return;
    if (!mcsamp::game::require_model(model))
    {
        mc_samp_log("skin %d: model could not be loaded, keeping skin %d", (int)model, (int)old);
        return;
    }
    mcsamp::game::swap_ped_model(p, model);
    // UsePlayerPedAnims (InitGame "jalan CJ"): semua skin jalan macam CJ. Tanpa: gaya jalan skin sendiri (SA-MP asal).
    if (mcsamp::settings().cj_walk)
        p->m_motionAnimGroup = ANIM_PLAYER_PED;
    p->ReApplyMoveAnims();  // animasi gerak yang sedang main bertukar ke gaya jalan skin baru
    // skin lama tak diperlukan lagi (MARK_MODEL_AS_NO_LONGER_NEEDED); CJ (0) kekal
    if (old > 0 && is_ped_model(old))
        mcsamp::game::release_model(old);
    if (log_ok())
        mc_samp_log("player skin %d -> %d", (int)old, (int)model);
}

// client lama CPedGTA::GiveWeapon: model senjata dimuat dulu, CPed::GiveWeapon, senjata dipegang (pemain: pilihan
// senjata macam COMMAND_SET_CURRENT_CHAR_WEAPON)
void give_ped_weapon(CPlayerPed *p, int32 type, int32 ammo)
{
    if (type <= 0 || type > 46)  // 0 tangan kosong, -1 tiada; 47+ bukan senjata
        return;
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo((eWeaponType)type, 1);
    if (!wi)
        return;
    const int32 m1 = wi->GetModelId(), m2 = wi->GetModelId2();
    if ((m1 > 0 && !mcsamp::game::require_model(m1)) || (m2 > 0 && !mcsamp::game::require_model(m2)))
    {
        mc_samp_log("weapon %d: model could not be loaded, skipped", (int)type);
        return;
    }
    int32 slot = p->GetWeaponSlot((eWeaponType)type);
    const bool held = slot >= 0 && slot < PED_NUM_WEAPON_SLOTS && p->m_WeaponSlots[slot].m_eWeaponType == (eWeaponType)type;
    if (ammo < 0 && held)
        p->SetAmmo((eWeaponType)type, (UInt32)std::max(0, (int)p->m_WeaponSlots[slot].m_nAmmoTotal + (int)ammo));
    else  // GTA PC: peluru negatif pada senjata baru = tak habis (dibaca sebagai nombor tanpa tanda yang besar)
        slot = p->GiveWeapon((eWeaponType)type, ammo < 0 ? 99999u : (UInt32)ammo, false);
    p->SetCurrentWeapon((eWeaponType)type);
    if (p->GetPlayerData())
        p->GetPlayerData()->m_nChosenWeapon = (int8)slot;
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool ped_exists()
{
    return ped() != NULL;
}

bool ped_dead()
{
    CPlayerPed *p = ped();
    return p && (p->m_nHealth <= 0.0f || is_dying(p));
}

bool ped_dying()
{
    CPlayerPed *p = ped();
    if (!p)
        return false;
    // animasi mati, atau CGameLogic masih dalam aliran "wasted" (pudar, hospital) sebelum RestorePlayerStuff...
    return is_dying(p) || CWorld::Players[0].PlayerState == CPlayerInfo::PLAYERSTATE_HASDIED;
}

float ped_health()
{
    CPlayerPed *p = ped();
    return p ? p->m_nHealth : 0.0f;
}

uint8_t interior()
{
    return (uint8_t)CGame::currArea;
}

unsigned interior_orders()
{
    return InteriorOrders;
}

unsigned camera_orders()
{
    return CameraOrders;
}

void camera_ordered()
{
    ++CameraOrders;
}

// S9a: client lama FindDeathReasonAndResponsiblePlayer penuh: senjata (< 43, 50 bilah, 51 letupan) oleh ped pemain lain
// atau pemandu kenderaan server pemain lain; 49 dilanggar kenderaan server yang dipandu pemain lain; 54 jatuh /
// langgar (pemandu kalau ada); 53 lemas; lain 255. Pembunuh 0xFFFF = tiada.
uint8_t death_cause(uint16_t &killer)
{
    killer = 0xFFFF;
    CPlayerPed *p = ped();
    if (!p)
        return 255;
    const int type = p->LastDamagedWeaponType;
    if (type == 53)
        return 53;
    CEntity *src = p->pLastDamageEntity;
    if (!src)
        return 255;
    CVehicle *car = src->GetIsTypeVehicle() ? (CVehicle *)src : NULL;
    const int32_t driver = car && vehicle_id_of(car) != 0xFFFF && car->pDriver ? remote_id_of(car->pDriver) : -1;
    if (type < 43 || type == 50 || type == 51)
    {
        const int32_t shooter = src->GetIsTypePed() ? remote_id_of((CPed *)src) : -1;
        const int32_t who = shooter >= 0 ? shooter : driver;
        if (who < 0)
            return 255;
        killer = (uint16_t)who;
        return (uint8_t)type;
    }
    if (type == 49)
    {
        if (driver < 0)
            return 255;
        killer = (uint16_t)driver;
        return 49;
    }
    if (type == 54)
    {
        if (car && vehicle_id_of(car) != 0xFFFF && driver < 0)
            return 255;  // PC: jatuh atas kenderaan server tanpa pemandu
        if (driver >= 0)
            killer = (uint16_t)driver;
        return 54;
    }
    return 255;
}

bool loading_screen_begin()
{
    CPlayerPed *p = ped();
    if (!p)
        return false;
    hud(false);
    reset_weapon_skills();
    if (CGame::currArea != 0)
        interior(0);
    if (!p->m_nPedFlags.bInVehicle)
        p->Teleport(ParkPosition, false);
    set_controllable(false);
    mc_samp_log("loading screen: camera above Los Santos, ped parked + frozen, HUD hidden (old client ProcessLoadingScreen)");
    return true;
}

void loading_screen()
{
    // setiap frame macam client lama: kamera tetap (015F + 0160), HUD sorok
    hud(false);
    camera_position(LoadingCamera.x, LoadingCamera.y, LoadingCamera.z);
    camera_look_at(LoadingLookAt.x, LoadingLookAt.y, LoadingLookAt.z, CCamera::TRANS_JUMP_CUT);
    // main.scm SA-MP buka kawalan pemain sekali di awal (SET_PLAYER_CONTROL 1): kekal tak boleh kawal semasa skrin muat
    CPlayerPed *p = ped();
    if (p && !(CPad::GetPad(0)->DisablePlayerControls & 0x20))
        set_controllable(false);
}

// Aliran mati GTA (CGameLogic::Update): animasi mati, 3 saat, kemudian ped dihidupkan di titik spawn. Spawn atau pilih kelas
// yang datang sebelum itu (kill cam: berhenti menonton 3-5 saat lepas mati, SpawnPlayer) tamatkan aliran tu di sini dengan
// fungsi hidup semula GTA sendiri. Kalau tak: nyawa masih 0 = mati kali kedua, dan GTA alih dia sekali lagi beberapa saat
// kemudian. SA-MP PC: nyawa 100 ditulis setiap frame semasa menonton, tapi pindah kedua tu tetap jadi.
static void end_death_flow(CPlayerPed *p, const CVector &pos, float degrees)
{
    CPlayerInfo &player = CWorld::Players[0];
    if (!is_dying(p) && p->m_nHealth > 0.0f && player.PlayerState != CPlayerInfo::PLAYERSTATE_HASDIED)
        return;
    mc_samp_log("GTA death flow ended early: resurrected at (%.1f, %.1f, %.1f)", pos.x, pos.y, pos.z);
    player.PlayerState = CPlayerInfo::PLAYERSTATE_PLAYING;
    CGameLogic::GameState = CGameLogic::GAMESTATE_PLAYING;
    CGameLogic::RestorePlayerStuffDuringResurrection(p, pos, degrees);
}

void class_selection()
{
    CPlayerPed *p = ped();
    if (!p)
        return;
    end_death_flow(p, p->GetPosition(), p->GetHeading() * 180.0f / PI);
    p->SetInitialState(false);
    p->m_nHealth = 100.0f;
    set_controllable(false);
    hud(false);
}

// Skrin terang semula sekarang juga. Pudar keluar dihalang selepas spawn pertama (mc_samp_no_fade), jadi yang sudah bermula atau
// sudah gelap sebelum spawn mesti dibuka di sini.
static void clear_screen()
{
    if (TheCamera.GetScreenFadeStatus() == CLEAR_SCREEN && !CDraw::FadeValue)
        return;
    mc_samp_log("spawn: the screen was dark (cover %d of 255), opened again", (int)CDraw::FadeValue);
    TheCamera.Fade(0.0f, CCamera::FADE_IN);
    TheCamera.ProcessFade();
}

bool spawn(const SpawnInfo &s, bool first)
{
    CPlayerPed *p = ped();
    if (!p)
        return false;
    if (p->m_nPedFlags.bInVehicle)
    {
        // SpawnPlayer semasa dalam kenderaan (client lama, fixes.inc FIX_SpawnPlayer): keluarkan dulu. SetInitialState /
        // tukar skin pada ped yang masih dalam kenderaan = mati / tersangkut. Task kereta dibatal segera = ped di pintu.
        mc_samp_log("spawn: ped was in a vehicle, taken out first");
        p->GetPedIntelligence()->FlushImmediately(true);
    }
    end_death_flow(p, CVector(s.x, s.y, s.z), s.angle);
    clear_screen();
    hud(true);
    set_controllable(true);
    if (!first)
        p->SetInitialState(false);
    const CVector pos(s.x, s.y, s.z);
    CColStore::RequestCollision(pos, CGame::currArea);  // client lama RefreshStreamingAt (04E4)
    // mati seterusnya: CGameLogic hidupkan semula di tempat spawn. Client lama guna 016C (AddHospitalRestartPoint)
    // setiap spawn, tapi tatasusunan titik hospital GTA cuma 10 tanpa semakan had (limpah selepas 10 spawn).
    CRestart::OverrideNextRestart(pos, s.angle);
    skin(s.skin);
    p->ClearWeapons();
    TIDYREF(p->pLastDamageEntity, &p->pLastDamageEntity);
    p->pLastDamageEntity = NULL;  // client lama ResetDamageEntity
    p->LastDamagedWeaponType = -1;  // PC: kalau tak, lemas sekali = semua kematian lepas tu dilapor lemas (53)
    for (int i = 2; i >= 0; i--)  // client lama: senjata 3, 2, 1 (senjata pertama dipegang)
        if (s.weapons[i] != -1)
            give_ped_weapon(p, s.weapons[i], s.ammo[i]);
    CTrain::DisableRandomTrains(true);
    move_to(p, CVector(s.x, s.y, s.z + 0.5f));
    angle(s.angle);
    camera_behind();
    return true;
}

void set_position(float x, float y, float z)
{
    CPlayerPed *p = ped();
    if (p)
        move_to(p, CVector(x, y, z));
}

void set_position_find_z(float x, float y, float z)
{
    CPlayerPed *p = ped();
    if (!p)
        return;
    // client lama: GET_GROUND_Z_FOR_3D_COORD + 1.5. Kolisi dimuat dulu (tanah jauh belum ada = tak jumpa); tak jumpa:
    // kekal z dari server (client lama letak 1.5 = bawah peta)
    load_collision(CVector(x, y, z));
    bool found = false;
    const float ground = CWorld::FindGroundZFor3DCoord(x, y, z, &found, NULL);
    if (!found)
        mc_samp_log("SetPlayerPosFindZ: no ground found below (%.2f, %.2f, %.2f), using server z", x, y, z);
    move_to(p, CVector(x, y, found ? ground + 1.5f : z));
}

void angle(float degrees)
{
    CPlayerPed *p = ped();
    if (!p || p->m_nPedFlags.bInVehicle)
        return;
    // COMMAND_SET_CHAR_HEADING
    float d = fmodf(degrees, 360.0f);
    if (d < 0.0f)
        d += 360.0f;
    const float rad = d * PI / 180.0f;
    p->m_fCurrentHeading = rad;
    p->m_fDesiredHeading = rad;
    p->SetHeading(rad);
    p->UpdateRwMatrix();
}

void skin(int32_t model)
{
    CPlayerPed *p = ped();
    if (!p)
        return;
    if (!is_ped_model(model))
    {
        mc_samp_log("skin %d is not a ped model, ignored", (int)model);
        return;
    }
    // tukar skin dalam / naik / turun kenderaan atau masa mati = crash (client lama, open.mp CrashAddresses)
    if (p->m_nPedFlags.bInVehicle || is_dying(p) || p->m_nHealth <= 0.0f)
    {
        PendingSkin = model;
        return;
    }
    apply_skin(p, model);
}

void interior(uint8_t id)
{
    // client lama CPlayerPed::SetInterior: 04BB SET_AREA_VISIBLE + 0860 SET_CHAR_AREA_VISIBLE + 04E4 REQUEST_COLLISION
    ++InteriorOrders;
    CGame::currArea = (eVisibleArea)id;
    CStreaming::RemoveBuildingsNotInArea(id);
    CPlayerPed *p = ped();
    if (!p)
        return;
    p->SetAreaCode(id);
    if (id == 0)
    {
        p->m_pLastEntryExit = NULL;
        CEntryExitManager::ClearEntryExitStack();
        CTimeCycle::StopExtraColour(false);
    }
    CColStore::RequestCollision(p->GetPosition(), CGame::currArea);
}

void textdraw_select_frame(bool selecting)
{
    CPad *pad = CPad::GetPad(0);
    if (selecting)
        pad->DisablePlayerControls |= SelectControls;
    else if (pad->DisablePlayerControls & SelectControls)
        pad->DisablePlayerControls &= (UInt16)~SelectControls;
    keep_hud((pad->DisablePlayerControls & ScriptControls) && !selecting);
    if (selecting == SelectMode)
        return;
    SelectMode = selecting;
    apply_hud();
    if (selecting)
        mc_samp_log("TextDraw select mode: GTA HUD, radar and touch controls hidden (like SA-MP / the old client)");
    else
        mc_samp_log("TextDraw select mode ended: GTA touch controls back, HUD %s",
                    HudWanted ? "back" : "stays hidden (not spawned yet)");
}

void local_hud(bool show)
{
    hud(show);
}

void hud_again()
{
    apply_hud();
}

void drunk_hud(bool hidden)
{
    DrunkHud = hidden;
    apply_hud();
}

void hud_off(bool off)
{
    HudOff = off;
    apply_hud();
}

bool hud_shown()
{
    return hud_wanted_now();
}

void set_controllable(bool enabled)
{
    CPlayerPed *p = ped();
    if (!p || !CWorld::Players[0].pPed)
        return;
    // client lama TogglePlayerControllable: 01B4 SET_PLAYER_CONTROL (MakePlayerSafe) + 04D7 FREEZE_CHAR_POSITION
    CWorld::Players[0].MakePlayerSafe(!enabled, 10.0f);
    p->m_nPhysicalFlags.bCoorsFrozenByScript = !enabled;
    // SA-MP PC (0x100a0f90) + client lama: masa dibenarkan bergerak semula, ped berjalan kaki di-Teleport ke tempat
    // sendiri = task + animasi dibersihkan. Skrip server harap ni (skin / animasi tersangkut dibetulkan begini).
    if (enabled && !p->m_nPedFlags.bInVehicle && !is_dying(p) && p->m_nHealth > 0.0f)
        p->Teleport(p->GetPosition(), false);
}

void health(float h)
{
    CPlayerPed *p = ped();
    if (p)
        p->m_nHealth = h;  // SA-MP: nilai terus (boleh > 100); 0 = mati (pemain_saya kesan, bunuh())
}

void armour(float a)
{
    CPlayerPed *p = ped();
    if (p)
        p->m_nArmour = a;
}

void clear_weapons()
{
    CPlayerPed *p = ped();
    if (p)
        p->ClearWeapons();
}

void kill()
{
    CPlayerPed *p = ped();
    if (!p)
        return;
    p->m_nHealth = 0.0f;
    if (is_dying(p))
        return;
    // COMMAND_SET_CHAR_HEALTH 0: ped diarah mati lewat event skrip (animasi jatuh biasa). Client lama guna 0321
    // EXPLODE_CHAR_HEAD (tembakan kepala sniper 1000).
    CTask *t = new CTaskComplexDie(WEAPONTYPE_UNARMED, ANIM_STD_PED, ANIM_STD_KO_FRONT, 4.0f, 0.0f, false, false, 0,
                                   false);
    CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, t, false);
    p->GetPedIntelligence()->AddEvent(e, false);
}

void play_sound(int id)
{
    CPlayerPed *p = ped();
    CVector pos = p ? p->GetPosition() : TheCamera.GetPosition();
    AudioEngine.ReportMissionAudioEvent((UInt16)id, pos);  // 018C ADD_ONE_OFF_SOUND
}

void camera_position(float x, float y, float z)
{
    // client lama CCamera::SetPosition: 0925 (InitialiseScriptableComponents) + 015F
    camera_ordered();
    TheCamera.InitialiseScriptableComponents();
    TheCamera.SetCamPositionForFixedMode(CVector(x, y, z), CVector(0.0f, 0.0f, 0.0f));
}

void camera_look_at(float x, float y, float z, uint8_t type)
{
    // client lama CCamera::LookAtPoint: 0925 + 0160 (jenis 1 CAMERA_MOVE = TRANS_INTERPOLATION, 2 CAMERA_CUT = TRANS_JUMP_CUT)
    camera_ordered();
    TheCamera.InitialiseScriptableComponents();
    TheCamera.TakeControlNoEntity(CVector(x, y, z), (Int16)type, SCRIPT_CAM_CONTROL);
}

void camera_behind()
{
    // client lama CCamera::SetBehindPlayer: 0930 0, 0925, 0373, 02EB
    camera_ordered();
    TheCamera.PersistPosition(false);
    TheCamera.InitialiseScriptableComponents();
    TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
    TheCamera.RestoreWithJumpCut();
}

// ---- S5c senjata pemain sendiri (RPC 22 / 67 / 145) + aim untuk paket 203 / 204

// Server menukar senjata di tangan terus (beri, ambil semua, minuman, gari). Bila pemain sendiri menukarnya, GTA juga menamatkan
// bidikan senjata lama (CPlayerPed::MakeChangesForNewWeapon); di skrin sentuh bidik bebas melekat sampai diketuk lagi. Tanpa ni dia
// terus "membidik" dengan tangan kosong, dan server serta pemain lain nampak butang bidik ditekan sepanjang masa.
namespace
{
int32 WeaponInHand = -1;  // hujung frame GTA yang lepas
}

void own_weapon_remember()
{
    const CPlayerPed *p = ped();
    WeaponInHand = p ? (int32)p->m_WeaponSlots[p->m_nCurrentWeapon].m_eWeaponType : -1;
}

void own_aim_end(CPlayerPed *p)
{
    p->ClearWeaponTarget();  // sasaran, teropong dan silang
    p->GetPlayerData()->m_bFreeAiming = false;
}

void own_weapon_check()
{
    CPlayerPed *p = ped();
    if (!p || !p->GetPlayerData() || p->m_nPedFlags.bInVehicle || WeaponInHand < 0 ||
        WeaponInHand == (int32)p->GetWeapon()->m_eWeaponType || !TheCamera.IsTargetingActive(p))
        return;
    own_aim_end(p);
    if (log_ok())
        mc_samp_log("the server changed the weapon in hand (%d -> %d) while aiming: aiming ended", (int)WeaponInHand,
                    (int)p->GetWeapon()->m_eWeaponType);
}

void give_weapon(int32_t type, int32_t ammo)
{
    CPlayerPed *p = ped();
    if (p)
        give_ped_weapon(p, type, ammo);  // client lama CPedGTA::GiveWeapon: model dimuat, senjata dipegang
}

void armed_weapon(int32_t type)
{
    CPlayerPed *p = ped();
    if (!p || !p->GetPlayerData() || type < 0 || type > 46)
        return;
    // COMMAND_SET_CURRENT_CHAR_WEAPON pemain (SA-MP PC CPlayerPed::SetArmedWeapon): slot yang memang pegang senjata tu
    // jadi pilihan pemain, GTA tukar sendiri dengan animasi senjata lama dibuang (CPlayerPed::ProcessWeaponSwitch).
    // Senjata yang tiada: tiada perubahan. Dalam kenderaan ProcessWeaponSwitch tak jalan, jadi ditukar terus macam PC
    // (server guna ni untuk halang drive-by: SetPlayerArmedWeapon 0 masa naik).
    int8 slot = -1;
    if (type == WEAPONTYPE_UNARMED)
        slot = WEAPONSLOT_TYPE_UNARMED;
    else
        for (int i = 0; i < PED_NUM_WEAPON_SLOTS; ++i)
            if (p->m_WeaponSlots[i].m_eWeaponType == (eWeaponType)type)
                slot = (int8)i;
    if (slot < 0)
        return;
    p->GetPlayerData()->m_nChosenWeapon = slot;
    if (p->m_nPedFlags.bInVehicle)
        p->SetCurrentWeapon((eWeaponType)type);
}

void weapon_ammo(int32_t type, int32_t ammo)
{
    CPlayerPed *p = ped();
    if (!p || type <= 0 || type > 46)
        return;
    // client lama CPlayerPed::SetAmmo: slot yang memang pegang senjata tu sahaja; CPed::SetAmmo potong peluru klip
    const int32 slot = p->GetWeaponSlot((eWeaponType)type);
    if (slot < 0 || slot >= PED_NUM_WEAPON_SLOTS || p->m_WeaponSlots[slot].m_eWeaponType != (eWeaponType)type)
        return;
    p->SetAmmo((eWeaponType)type, (UInt32)(ammo > 0 ? ammo : 0));
}

bool local_aim(Aim &a)
{
    CPlayerPed *p = ped();
    if (!p)
        return false;
    a = Aim();
    // client lama GameGetLocalActiveAim: kamera aktif (bukan Cams[0] sahaja), zum dari FOV Cams[0]
    uint8 active = TheCamera.ActiveCam;
    if (active > 2)
        active = 0;
    const CCam &c = TheCamera.Cams[active];
    a.cam_mode = (uint8_t)c.Mode;
    a.fx = c.Front.x;
    a.fy = c.Front.y;
    a.fz = c.Front.z;
    a.px = c.Source.x;
    a.py = c.Source.y;
    a.pz = c.Source.z;
    a.aim_z = p->GetPlayerData() ? p->GetPlayerData()->m_fLookPitch : 0.0f;
    a.zoom = (TheCamera.Cams[0].FOV - 35.0f) / 35.0f;
    a.aspect = CDraw::GetAspectRatio();
    const CWeapon *w = p->GetWeapon();
    // client lama: isi semula = 3, peluru dalam klip > 1 = 2 (lebih), lain = bilangan dalam klip (0 / 1)
    if (w->m_eState == WEAPONSTATE_RELOADING)
        a.weapon_state = 3;
    else
        a.weapon_state = w->m_nAmmoInClip > 1 ? 2 : (uint8_t)(w->m_nAmmoInClip < 0 ? 0 : w->m_nAmmoInClip);
    return true;
}

bool local_aiming()
{
    CPlayerPed *p = ped();
    if (!p || p->m_nPedFlags.bInVehicle)
        return false;
    if (TheCamera.IsTargetingActive(p))
        return true;  // bidik bebas, kunci sasaran atau kamera senjata orang pertama
    const CTaskSimpleUseGun *gun = p->GetPedIntelligence() ? p->GetPedIntelligence()->GetTaskUseGun() : NULL;
    return (gun && gun->GetIsFiring()) || p->GetWeapon()->m_eState == WEAPONSTATE_FIRING;
}

bool local_weapons(WeaponSlots &w)
{
    CPlayerPed *p = ped();
    if (!p)
        return false;
    w = WeaponSlots();
    for (int i = 0; i < 13; ++i)
    {
        const CWeapon &s = p->m_WeaponSlots[i];
        w.type[i] = (uint8_t)(s.m_eWeaponType < 0 || s.m_eWeaponType > 46 ? 0 : s.m_eWeaponType);
        w.ammo[i] = s.m_nAmmoTotal < 0 ? 0 : (uint32_t)s.m_nAmmoTotal;
    }
    return true;
}

// Skrin sentuh dan gamepad: sasaran kunci (lock-on). Papan kekunci dan tetikus tak mengunci: orang di bawah penyasar, medan yang sama client
// R5 PC baca (CPlayerPed + 0x79C). GTA mengiranya semasa membidik sahaja dan mengingatnya 1 saat.
static const CPed *target_ped()
{
    CPlayerPed *p = ped();
    if (!p)
        return NULL;
    CEntity *t = p->GetWeaponLockOnTarget();
    if (!t)
        return p->m_pMouseLockOnRecruitPed;
    return t->GetIsTypePed() ? (const CPed *)t : NULL;
}

int32_t local_target()
{
    return remote_id_of(target_ped());
}

int32_t local_target_actor()
{
    return actor_id_of(target_ped());
}

void process()
{
    hold_stats();
    CHud::bScriptDontDisplayVehicleName = true;  // S14d: SA-MP PC tak papar nama kenderaan bila naik (CTheScripts::Init reset)
    CPlayerPed *p = ped();
    static bool rc_hidden = false;  // kita memandu kenderaan RC: badan sendiri tak dilukis (engine_gta.cpp)
    if (p && rc_driver(p) != rc_hidden)
    {
        rc_hidden = !rc_hidden;
        p->m_nFlags.bIsVisible = !rc_hidden;
    }
    if (PendingSkin < 0)
        return;
    if (p && !p->m_nPedFlags.bInVehicle && !is_dying(p) && p->m_nHealth > 0.0f)
        apply_skin(p, PendingSkin);
}
}  // namespace game
}  // namespace mcsamp

// Pintu CPlayerPed::ProcessAnimGroups (audit C19). GTA pilih gaya jalan pemain setiap frame: gaya CJ + senjata dua
// tangan, jadi semua skin jalan macam CJ. SA-MP PC (NOP panggilan ProcessAnimGroups) dan client lama: tanpa
// UsePlayerPedAnims (InitGame) gaya = gaya skin dalam peds.ide. Jetpack kekal gaya jetpack.
extern "C" void mc_samp_move_group(void *ped, void *group)
{
    if (!mc_samp_active() || !ped || !group || mcsamp::settings().cj_walk)
        return;
    CPed *p = (CPed *)ped;
    AssocGroupId &g = *(AssocGroupId *)group;
    if (g == ANIM_PLAYER_JETPACK_PED)
        return;
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(p->GetModelIndex());
    if (mi && mi->GetModelType() == MI_TYPE_PED)
        g = ((CPedModelInfo *)mi)->GetMotionAnimGroup();
}

// Pintu CCamera::Fade: SA-MP PC tampal Fade jadi RET masa spawn pertama. Sebelum tu (menu, main.scm) pudar GTA biasa. Pudar masuk
// (terang) tak pernah dihalang: skrin tak boleh kekal gelap.
extern "C" int mc_samp_no_fade(int direction)
{
    return direction == CCamera::FADE_OUT && mc_samp_active() && mcsamp::local_player_ever_spawned();
}
