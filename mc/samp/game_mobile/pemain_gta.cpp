// C++, mc/samp/game_mobile/pemain_gta.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Jambatan pemain sendiri SA-MP -> GTA (mc/samp/core/game.h), fasa S2. Panggil fungsi dan pembolehubah GTA ikut nama
// dari source (game/gtasa-android-matching), tiada hook, tiada alamat. Rujukan: client Android lama
// (game/playerped.cpp, game/Camera.cpp, game/game.cpp, net/localplayer.cpp Spawn, net/netgame.cpp
// ProcessLoadingScreen). Client lama guna ScriptCommand untuk banyak benda; di sini badan pengendali opcode yang sama
// (Control/script*.cpp) dipanggil terus: 01B4 SET_PLAYER_CONTROL, 04D7 FREEZE_CHAR_POSITION, 0173 SET_CHAR_HEADING,
// 04BB SET_AREA_VISIBLE, 0860 SET_CHAR_AREA_VISIBLE, 04E4 REQUEST_COLLISION, 015F/0160 kamera tetap, 0373 + 02EB
// kamera belakang pemain, 018C bunyi, 06D7 keretapi, SET_PLAYER_MODEL (skin), SET_CHAR_HEALTH 0 (mati).
#include "../core/game.h"

#include "mc_samp.h"
#include "../core/rangkaian.h"

#include "Code/Animation/AnimManagerData.h"
#include "Code/Audio/AudioEngine.h"
#include "Code/Collision/ColStore.h"
#include "Code/Control/entryexits.h"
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
#include "Code/FrontEnd/hud.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Task/TaskBasic.h"
#include "Code/Task/TaskManager.h"
#include "Code/Vehicles/train.h"
#include "Code/Weapons/WeaponInfo.h"

#include <cmath>

namespace
{
// client lama ProcessLoadingScreen: ped disimpan di bukit Verdant Bluffs (tak nampak), kamera atas Los Santos
const CVector TempatSimpan(1133.0504f, -2038.4034f, 69.1f);
const CVector KameraMuat(1093.0f, -2036.0f, 90.0f);
const CVector PandangMuat(384.0f, -1557.0f, 20.0f);

int32 SkinTertangguh = -1;  // skin diminta masa ped dalam kenderaan / mati: dipakai bila ped berjalan kaki
unsigned BilLog;

bool log_ok()
{
    ++BilLog;
    return BilLog <= 80 || BilLog % 100 == 0;
}

CPlayerPed *ped()
{
    return FindPlayerPed(-1);
}

bool sedang_mati(CPlayerPed *p)
{
    return p->GetPedState() == PED_DIE || p->GetPedState() == PED_DEAD;
}

// client lama CGame::DisplayHUD (dua bait = CTheScripts::bDisplayHud + CHud::bScriptDontDisplayRadar, sama dengan
// opcode DISPLAY_HUD + DISPLAY_RADAR)
void hud(bool tunjuk)
{
    CTheScripts::bDisplayHud = tunjuk;
    CHud::bScriptDontDisplayRadar = !tunjuk;
}

bool model_ped_sah(int32 model)
{
    if (model < 0 || model >= NUM_MODEL_INFOS)
        return false;
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(model);
    return mi && mi->GetModelType() == MI_TYPE_PED;
}

// REQUEST_MODEL + LOAD_ALL_MODELS_NOW skrip GTA (client lama TryLoadModel / SA-MP PC RequestModel + LoadRequestedModels)
bool muat_model(int32 model)
{
    if (model < 0 || model >= NUM_MODEL_INFOS)
        return false;
    if (CStreaming::HasModelLoaded(model))
        return true;
    CStreaming::RequestModel(model, STRFLAG_MISSION_REQUIRED | STRFLAG_FORCE_LOAD);
    CTimer::Suspend();
    CStreaming::LoadAllRequestedModels(false);
    CTimer::Resume();
    return CStreaming::HasModelLoaded(model);
}

// Kolisi kawasan tujuan dimuat dulu (CStreaming::LoadSceneCollision) supaya ped tak jatuh tembus tanah selepas pindah
// jauh. Client lama tahan ped sekejap selepas teleport jauh (MC_SpawnHoldStart); di sini kolisi dimuat terus.
void muat_kolisi(const CVector &pos)
{
    if (CColStore::HasCollisionLoaded(pos, CGame::currArea))
        return;
    CTimer::Suspend();
    CStreaming::LoadSceneCollision(pos);
    CTimer::Resume();
}

// CPed::Teleport (client lama McTeleportLocalPlayer): pindah + bersihkan task, laju sifar
void pindah(CPlayerPed *p, const CVector &pos)
{
    if (p->m_nPedFlags.bInVehicle)
    {
        // SA-MP: keluarkan dari kenderaan dulu (RemoveFromVehicleAndPutAt). Kenderaan SA-MP masuk fasa S6.
        if (log_ok())
            mc_samp_log("pindah (%.2f, %.2f, %.2f) diabaikan: ped dalam kenderaan (fasa S6)", pos.x, pos.y, pos.z);
        return;
    }
    muat_kolisi(pos);
    p->Teleport(pos, false);
}

// COMMAND_SET_PLAYER_MODEL GTA + client lama CPlayerPed::SetModelIndex: buang task IK sekunder (pandang kepala) dulu
// sebab rantai IK pegang tulang klump lama (penunjuk berjuntai = crash, client lama R5), klump lama dibuang, model baru.
void pasang_skin(CPlayerPed *p, int32 model)
{
    SkinTertangguh = -1;
    const int32 lama = (int32)p->GetModelIndex();
    if (lama == model)
        return;
    if (!muat_model(model))
    {
        mc_samp_log("skin %d: model tak dapat dimuat, kekal skin %d", (int)model, (int)lama);
        return;
    }
    p->GetPedIntelligence()->GetTaskManager()->SetTaskSecondary(NULL, CTaskManager::TASK_SECONDARY_IK);
    p->DeleteRwObject();
    p->m_nModelIndex = -1;
    p->SetModelIndex(model);
    // UsePlayerPedAnims (InitGame "jalan CJ"): semua skin jalan macam CJ. Tanpa: gaya jalan skin sendiri (SA-MP asal).
    if (mcsamp::tetapan().jalan_cj)
        p->m_motionAnimGroup = ANIM_PLAYER_PED;
    // skin lama tak diperlukan lagi (MARK_MODEL_AS_NO_LONGER_NEEDED); CJ (0) kekal
    if (lama > 0 && model_ped_sah(lama))
        CStreaming::SetMissionDoesntRequireModel(lama);
    if (log_ok())
        mc_samp_log("skin pemain %d -> %d", (int)lama, (int)model);
}

// client lama CPedGTA::GiveWeapon: model senjata dimuat dulu, CPed::GiveWeapon, senjata dipegang (pemain: pilihan
// senjata macam COMMAND_SET_CURRENT_CHAR_WEAPON)
void beri_senjata(CPlayerPed *p, int32 jenis, int32 peluru)
{
    if (jenis <= 0 || jenis > 46)  // 0 tangan kosong, -1 tiada; 47+ bukan senjata
        return;
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo((eWeaponType)jenis, 1);
    if (!wi)
        return;
    const int32 m1 = wi->GetModelId(), m2 = wi->GetModelId2();
    if ((m1 > 0 && !muat_model(m1)) || (m2 > 0 && !muat_model(m2)))
    {
        mc_samp_log("senjata %d: model tak dapat dimuat, dilangkau", (int)jenis);
        return;
    }
    const int32 slot = p->GiveWeapon((eWeaponType)jenis, (UInt32)(peluru > 0 ? peluru : 0), false);
    p->SetCurrentWeapon((eWeaponType)jenis);
    if (p->GetPlayerData())
        p->GetPlayerData()->m_nChosenWeapon = (int8)slot;
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool ped_ada()
{
    return ped() != NULL;
}

bool ped_mati()
{
    CPlayerPed *p = ped();
    return p && (p->m_nHealth <= 0.0f || sedang_mati(p));
}

bool ped_sedang_mati()
{
    CPlayerPed *p = ped();
    if (!p)
        return false;
    // animasi mati, atau CGameLogic masih dalam aliran "wasted" (pudar, hospital) sebelum RestorePlayerStuff...
    return sedang_mati(p) || CWorld::Players[0].PlayerState == CPlayerInfo::PLAYERSTATE_HASDIED;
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

uint8_t sebab_mati()
{
    // client lama FindDeathReasonAndResponsiblePlayer tanpa pemain lain (S9): lemas 53, jatuh / langgar 54, lain 255
    CPlayerPed *p = ped();
    if (!p)
        return 255;
    const int jenis = p->LastDamagedWeaponType;
    if (jenis == 53)
        return 53;
    if (jenis == 54 && p->pLastDamageEntity)
        return 54;
    return 255;
}

bool skrin_muat_mula()
{
    CPlayerPed *p = ped();
    if (!p)
        return false;
    hud(false);
    if (CGame::currArea != 0)
        interior(0);
    if (!p->m_nPedFlags.bInVehicle)
        p->Teleport(TempatSimpan, false);
    kawal(false);
    mc_samp_log("skrin muat: kamera atas Los Santos, ped disimpan + dibekukan, HUD sorok (client lama ProcessLoadingScreen)");
    return true;
}

void skrin_muat()
{
    // setiap frame macam client lama: kamera tetap (015F + 0160), HUD sorok
    hud(false);
    kamera_kedudukan(KameraMuat.x, KameraMuat.y, KameraMuat.z);
    kamera_pandang(PandangMuat.x, PandangMuat.y, PandangMuat.z, CCamera::TRANS_JUMP_CUT);
    // main.scm SA-MP buka kawalan pemain sekali di awal (SET_PLAYER_CONTROL 1): kekal tak boleh kawal semasa skrin muat
    CPlayerPed *p = ped();
    if (p && !(CPad::GetPad(0)->DisablePlayerControls & 0x20))
        kawal(false);
}

void pilih_kelas()
{
    CPlayerPed *p = ped();
    if (!p)
        return;
    p->SetInitialState(false);
    p->m_nHealth = 100.0f;
    kawal(false);
    hud(false);
}

bool spawn(const InfoSpawn &s, bool pertama)
{
    CPlayerPed *p = ped();
    if (!p)
        return false;
    if (p->m_nPedFlags.bInVehicle)
        mc_samp_log("spawn: ped dalam kenderaan (keluar kenderaan: fasa S6)");
    hud(true);
    kawal(true);
    if (!pertama)
        p->SetInitialState(false);
    const CVector pos(s.x, s.y, s.z);
    CColStore::RequestCollision(pos, CGame::currArea);  // client lama RefreshStreamingAt (04E4)
    // mati seterusnya: CGameLogic hidupkan semula di tempat spawn. Client lama guna 016C (AddHospitalRestartPoint)
    // setiap spawn, tapi tatasusunan titik hospital GTA cuma 10 tanpa semakan had (limpah selepas 10 spawn).
    CRestart::OverrideNextRestart(pos, s.sudut);
    skin(s.skin);
    p->ClearWeapons();
    TIDYREF(p->pLastDamageEntity, &p->pLastDamageEntity);
    p->pLastDamageEntity = NULL;  // client lama ResetDamageEntity
    for (int i = 2; i >= 0; i--)  // client lama: senjata 3, 2, 1 (senjata pertama dipegang)
        if (s.senjata[i] != -1)
            beri_senjata(p, s.senjata[i], s.peluru[i]);
    CTrain::DisableRandomTrains(true);
    pindah(p, CVector(s.x, s.y, s.z + 0.5f));
    sudut(s.sudut);
    kamera_belakang();
    return true;
}

void kedudukan(float x, float y, float z)
{
    CPlayerPed *p = ped();
    if (p)
        pindah(p, CVector(x, y, z));
}

void kedudukan_cari_z(float x, float y, float z)
{
    CPlayerPed *p = ped();
    if (!p)
        return;
    // client lama: GET_GROUND_Z_FOR_3D_COORD + 1.5. Kolisi dimuat dulu (tanah jauh belum ada = tak jumpa); tak jumpa:
    // kekal z dari server (client lama letak 1.5 = bawah peta)
    muat_kolisi(CVector(x, y, z));
    bool jumpa = false;
    const float tanah = CWorld::FindGroundZFor3DCoord(x, y, z, &jumpa, NULL);
    if (!jumpa)
        mc_samp_log("SetPlayerPosFindZ: tanah tak dijumpa di bawah (%.2f, %.2f, %.2f), guna z server", x, y, z);
    pindah(p, CVector(x, y, jumpa ? tanah + 1.5f : z));
}

void sudut(float darjah)
{
    CPlayerPed *p = ped();
    if (!p || p->m_nPedFlags.bInVehicle)
        return;
    // COMMAND_SET_CHAR_HEADING
    float d = fmodf(darjah, 360.0f);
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
    if (!model_ped_sah(model))
    {
        mc_samp_log("skin %d bukan model ped, diabaikan", (int)model);
        return;
    }
    // tukar skin dalam / naik / turun kenderaan atau masa mati = crash (client lama, open.mp CrashAddresses)
    if (p->m_nPedFlags.bInVehicle || sedang_mati(p) || p->m_nHealth <= 0.0f)
    {
        SkinTertangguh = model;
        return;
    }
    pasang_skin(p, model);
}

void interior(uint8_t id)
{
    // client lama CPlayerPed::SetInterior: 04BB SET_AREA_VISIBLE + 0860 SET_CHAR_AREA_VISIBLE + 04E4 REQUEST_COLLISION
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

void kawal(bool boleh)
{
    CPlayerPed *p = ped();
    if (!p || !CWorld::Players[0].pPed)
        return;
    // client lama TogglePlayerControllable: 01B4 SET_PLAYER_CONTROL (MakePlayerSafe) + 04D7 FREEZE_CHAR_POSITION
    CWorld::Players[0].MakePlayerSafe(!boleh, 10.0f);
    p->m_nPhysicalFlags.bCoorsFrozenByScript = !boleh;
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

void kosong_senjata()
{
    CPlayerPed *p = ped();
    if (p)
        p->ClearWeapons();
}

void bunuh()
{
    CPlayerPed *p = ped();
    if (!p)
        return;
    p->m_nHealth = 0.0f;
    if (sedang_mati(p))
        return;
    // COMMAND_SET_CHAR_HEALTH 0: ped diarah mati lewat event skrip (animasi jatuh biasa). Client lama guna 0321
    // EXPLODE_CHAR_HEAD (tembakan kepala sniper 1000).
    CTask *t = new CTaskComplexDie(WEAPONTYPE_UNARMED, ANIM_STD_PED, ANIM_STD_KO_FRONT, 4.0f, 0.0f, false, false, 0,
                                   false);
    CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, t, false);
    p->GetPedIntelligence()->AddEvent(e, false);
}

void bunyi(int id)
{
    CPlayerPed *p = ped();
    CVector pos = p ? p->GetPosition() : TheCamera.GetPosition();
    AudioEngine.ReportMissionAudioEvent((UInt16)id, pos);  // 018C ADD_ONE_OFF_SOUND
}

void kamera_kedudukan(float x, float y, float z)
{
    // client lama CCamera::SetPosition: 0925 (InitialiseScriptableComponents) + 015F
    TheCamera.InitialiseScriptableComponents();
    TheCamera.SetCamPositionForFixedMode(CVector(x, y, z), CVector(0.0f, 0.0f, 0.0f));
}

void kamera_pandang(float x, float y, float z, uint8_t jenis)
{
    // client lama CCamera::LookAtPoint: 0925 + 0160 (jenis 1 CAMERA_MOVE = TRANS_INTERPOLATION, 2 CAMERA_CUT = TRANS_JUMP_CUT)
    TheCamera.InitialiseScriptableComponents();
    TheCamera.TakeControlNoEntity(CVector(x, y, z), (Int16)jenis, SCRIPT_CAM_CONTROL);
}

void kamera_belakang()
{
    // client lama CCamera::SetBehindPlayer: 0930 0, 0925, 0373, 02EB
    TheCamera.PersistPosition(false);
    TheCamera.InitialiseScriptableComponents();
    TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
    TheCamera.RestoreWithJumpCut();
}

void proses()
{
    if (SkinTertangguh < 0)
        return;
    CPlayerPed *p = ped();
    if (p && !p->m_nPedFlags.bInVehicle && !sedang_mati(p) && p->m_nHealth > 0.0f)
        pasang_skin(p, SkinTertangguh);
}
}  // namespace game
}  // namespace mcsamp
