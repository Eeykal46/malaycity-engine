// C++, source/samp/game_mobile/doors.cpp, semua platform.
// Fungsi yang pintu GTA panggil (source/doors/mc_doors.h, senarai: source/doors/README.md). Jambatan SA-MP -> GTA: panggil
// fungsi dan pembolehubah GTA ikut nama dari source. Tiada hook, tiada alamat memori.
#include "mc_doors.h"

#include "mc_loading.h"
#include "mc_samp.h"
#include "remote_gta.h"
#include "script.h"
#include "../core/crash_trace.h"
#include "../core/local_player.h"
#include "../core/map_markers.h"
#include "../core/network.h"
#include "../core/pickups.h"
#include "../core/player_state.h"
#include "../core/samp_core.h"
#include "../core/surfing.h"
#include "../core/textdraws.h"
#include "../core/object_edit.h"
#include "../core/objects.h"
#include "../core/world.h"
#include "../core/world_bounds.h"

#include "Code/Collision/ColModel.h"
#include "Code/Core/Clock.h"
#include "Code/Core/Dummy.h"
#include "Code/Core/EntryInfoNode.h"
#include "Code/Core/Placeable.h"
#include "Code/Core/PtrList.h"
#include "Code/Core/Pools.h"
#include "Code/Core/player.h"
#include "Code/Core/zones.h"
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/Buildings/Building.h"
#include "Code/Event/Events.h"
#include "Code/Objects/CutsceneObject.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Peds/copped.h"
#include "Code/Task/Task.h"
#include "Code/Vehicles/Heli.h"
#include "Code/Vehicles/Planes.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Renderer/font.h"
#include "Code/skeleton/skeleton.h"
#include "OSWrapper/OS_BASE/OS/OSFile.h"
#include "RWMBR/SDK/src/texdb/batexdb.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{
const char *const SpNames[MC_SP_COUNT] = {
    "CPedGroupDefaultTaskAllocatorRandom::AllocateDefaultTasks",
    "CGlass::Init",
    "CGarages::Init_AfterRestart",
    "CGangs::Initialise",
    "CHeli::InitHelis",
    "CFileLoader::LoadPickup",
    "CSkidmarks::Update",
    "CSkidmarks::Render",
    "SurfaceInfos_c::CreatesWheelDust",
    "SurfaceInfos_c::CreatesWheelSpray",
    "Fx_c::AddWheelDust",
    "Fx_c::AddWheelSpray",
    "pickups of furnished interiors (Interior_c::AddPickups, Exit)",
    "traffic, random trains and planes, emergency vehicles (CCarCtrl::GenerateRandomCars)",
    "parked cars of the map (CTheCarGenerators::Process)",
    "people in shops (CEntryExit::GenerateAmbientPeds)",
    "people in furnished interiors (InteriorGroup_c::SetupPeds)",
    "pedestrians (CPopulation::AddToPopulation)",
    "people at benches and stalls (CPopulation::GeneratePedsAtAttractors)",
    "gifts from special vehicles (CVehicle::SetDriver, RemoveDriver)",
    "help box (CHud::SetHelpMessage)",
    "stat help box (CHud::SetHelpMessageStatUpdate)",
    "Wasted text (CPlayerInfo::KillPlayer)",
    "hunger (CPlayerInfo::WorkOutEnergyFromHunger)",
    "idle animations (CTaskSimplePlayerOnFoot::PlayIdleAnimations)",
    "distant gunfire sound (CAEGlobalWeaponAudioEntity)",
    "keyboard cheats (CCheat::DoCheats)",
    "map reload after death (CStreaming::DeleteRwObjectsAfterDeath)",
    "picking up furniture (CPlayerInfo::FindObjectToSteal)",
    "loading of traffic and street people models (CStreaming::Update)",
};
std::atomic<bool> SpLogged[MC_SP_COUNT];

bool StartRequested;    // menu utama dah minta game mula (mc_samp_start_direct)
bool FirstFrame = true;
bool ScriptTested;
const char *ScriptState = "ScriptCommand not tested yet";
int MenuBefore = -1;   // menu GTA terbuka pada frame lepas (-1 = belum disemak)
int MenuLogCount;       // bilangan baris log buka/tutup menu (dihadkan supaya log tak penuh)

// Menu GTA (jeda, peta, tetapan, ...) terbuka: lapisan mcui disorok supaya tak bertindih dengan menu, macam SA-MP PC
// yang tak lukis UI atas menu jeda. Ditunjuk semula bila menu ditutup. Uji 9 Dis 16:11: kad menyambung atas peta jeda.
// gMobileMenu.Update dipanggil dalam CGame::Process juga, jadi semakan ni jalan setiap frame walaupun menu terbuka.
void check_menu()
{
    const int menu = gMobileMenu.IsActive() ? 1 : 0;
    if (menu == MenuBefore)
        return;
    MenuBefore = menu;
    mc_ui_show(!menu);
    mcsamp::gta_menu(menu != 0);
    if (MenuLogCount < 20)
    {
        MenuLogCount++;
        mc_samp_log("GTA menu %s: mcui %s", menu ? "opened" : "closed", menu ? "hidden" : "shown");
    }
}

// Keadaan gambar GTA dalam log, setiap kali bertukar (skrin hitam 23 Dis 2026: log lama tak tunjuk sama ada GTA sendiri gelapkan
// skrin). GTA tak lukis dunia + HUD langsung bila gelap penuh atau menu terbuka (Idle), dan tak pudar bila dijeda.
int ScreenBefore = -1;
int ScreenLogCount;  // had baris, supaya log tak penuh

void log_screen_state()
{
    const int fade = TheCamera.GetScreenFadeStatus();
    const int state = fade | (gMobileMenu.IsActive() ? 4 : 0) | (CTimer::m_UserPause ? 8 : 0) | (CTimer::m_CodePause ? 16 : 0) |
                      (CDraw::FadeValue == 255 ? 32 : 0);
    if (state == ScreenBefore || ScreenLogCount >= 60)
        return;
    ScreenBefore = state;
    ScreenLogCount++;
    const CVector &c = TheCamera.GetPosition();
    mc_samp_log("GTA picture: fade %s (cover %d of 255), menu %s, pause user %d code %d, camera mode %d at (%.1f, %.1f, %.1f)",
                fade == CLEAR_SCREEN ? "none" : fade == DARK_SCREEN ? "DARK (world and HUD not drawn)" : "running",
                (int)CDraw::FadeValue, gMobileMenu.IsActive() ? "open" : "closed", (int)CTimer::m_UserPause, (int)CTimer::m_CodePause,
                (int)TheCamera.Cams[TheCamera.ActiveCam].Mode, c.x, c.y, c.z);
}

// Tempat pemain dalam log setiap 5 saat selagi dia bergerak, SA-MP ON dan OFF: laporan bug dan crash terus ada tempat kejadiannya
std::chrono::steady_clock::time_point WhereDue;
CVector WhereBefore;
int WhereVehicle = -1;

void log_where()
{
    const auto now = std::chrono::steady_clock::now();
    if (now < WhereDue)
        return;
    WhereDue = now + std::chrono::seconds(5);
    const CPlayerPed *ped = FindPlayerPed(-1);
    if (!ped)
        return;
    const CVehicle *vehicle = ped->m_nPedFlags.bInVehicle ? ped->m_pMyVehicle : NULL;
    const CVector &at = ped->GetPosition();
    const int model = vehicle ? vehicle->GetModelIndex() : 0;
    if (model == WhereVehicle && fabsf(at.x - WhereBefore.x) + fabsf(at.y - WhereBefore.y) + fabsf(at.z - WhereBefore.z) < 1.0f)
        return;
    WhereBefore = at;
    WhereVehicle = model;
    if (vehicle)
        mc_samp_log("you are at %.1f %.1f %.1f, interior %d, health %.0f, in vehicle model %d (health %.0f)", at.x, at.y, at.z,
                    (int)CGame::currArea, ped->m_nHealth, model, vehicle->m_nHealth);
    else
        mc_samp_log("you are at %.1f %.1f %.1f, interior %d, health %.0f, on foot", at.x, at.y, at.z, (int)CGame::currArea,
                    ped->m_nHealth);
}

// S0: uji ScriptCommand sekali bila pemain wujud. Opcode 00A0 (get_char_coordinates) atas ped pemain, banding
// dengan kedudukan terus dari GTA.
void test_script()
{
    CPlayerPed *ped = FindPlayerPed(-1);
    if (!ped)
        return;
    ScriptTested = true;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    mc_samp_script(&mc_script_get_char_coordinates, (int)CPools::GetPedRef(ped), &x, &y, &z);
    const CVector &pos = ped->GetPosition();
    const bool same = fabsf(x - pos.x) < 0.01f && fabsf(y - pos.y) < 0.01f && fabsf(z - pos.z) < 0.01f;
    ScriptState = same ? "ScriptCommand OK" : "ScriptCommand FAILED";
    mc_samp_log("ScriptCommand %04X %s: (%.2f, %.2f, %.2f), directly from GTA (%.2f, %.2f, %.2f) -> %s",
                mc_script_get_char_coordinates.opcode, mc_script_get_char_coordinates.name, x, y, z, pos.x, pos.y, pos.z,
                same ? "SAME" : "DIFFERENT");
}
// S1: dunia ikut server. Jam dunia ditahan pada jam server (SA-MP: jam tak bergerak; client lama SetWorldTime setiap
// frame bila byteHoldTime). S11a: cuaca (InitGame + SetPlayerWeather), SetPlayerTime, TogglePlayerClock dalam teras
// world.cpp + world_gta.cpp. Graviti, nametag, zon dll ikut fasa masing-masing (docs/SENARAI_SAMP.md).
void apply_server_world()
{
    const mcsamp::State k = mcsamp::state();
    if (k != mcsamp::State::Connected && k != mcsamp::State::Restarting)
        return;
    if (mcsamp::hold_time())
        CClock::SetGameClock(mcsamp::world_hour(), mcsamp::world_minute(), 0);
}
}  // namespace

extern "C" void mc_samp_every_frame(void)
{
    log_screen_state();
    log_where();
    if (!mc_samp_active())
        return;

    if (FirstFrame)
    {
        FirstFrame = false;
        // peta terbuka penuh, macam client lama (ApplySAMPPatchesInGame): semua zon dilawati
        memset(CTheZones::ZonesVisited, 1, sizeof(CTheZones::ZonesVisited));
        CTheZones::ZonesRevealed = 100;
        mcsamp::game::vehicle_model_limit();
        mc_samp_log("SA-MP world started (first frame of CGame::Process): full map unlocked, network %s (phase %s)",
                    mcsamp::state_name(mcsamp::state()), MC_SAMP_PHASE);
    }
    if (!ScriptTested)
        test_script();

    mcsamp::trace_frame();
    mcsamp::trace_stage("SA-MP frame: menu + UI");
    check_menu();
    mcsamp::process_ui();
    mcsamp::network_process();
    mcsamp::local_player_process();  // S2: skrin muat, pilih kelas, spawn, mati asas (player_gta.cpp buat kerja GTA)
    mcsamp::textdraws_process();     // S11c: mod pilih TextDraw = HUD + kawalan GTA disorok (textdraw_select_frame);
                                     // S11d: gambar model fon 5 dilukis ke tekstur (sebelum kamera utama)
    mcsamp::objects_process();       // S12a: MoveObject (matriks + laju sebelum fizik GTA frame ni)
    mcsamp::object_edit_process();   // S13: editor objek (kemas kini berkala, sasaran hilang) + mod pilih objek
    mcsamp::pickups_process();       // S14a: masa sentuhan pickup, jenis 14 (kenderaan)
    mcsamp::map_markers_process();   // S14b: silinder checkpoint (sebelum C3dMarkers::Update frame ni)
    mcsamp::world_bounds_process();  // S15c: pemain di luar sempadan ditolak balik (sebelum fizik GTA frame ni)
    mcsamp::game::own_weapon_check();  // selepas semua RPC frame ni
    mcsamp::trace_stage("SA-MP frame: server world (time, weather)");
    apply_server_world();
    // pengesan crash: crash lepas ni = dalam GTA (dunia, fizik, render), backtrace tunjuk fungsi GTA
    mcsamp::trace_stage("GTA game process (after the SA-MP frame)");
}

// Hujung fizik CWorld::Process (pintu #156), sebelum kamera: sesiapa yang berdiri atas kenderaan / objek yang bergerak
extern "C" void mc_samp_after_physics(void)
{
    if (!mc_samp_active())
        return;
    mcsamp::surf_after_physics();
    mcsamp::game::remote_surf_after_physics();
}

// S12f hujung CGame::Process (pintu #46): entiti peta RemoveBuilding baru disorok sebelum dunia dilukis frame ni
extern "C" void mc_samp_after_game_process(void)
{
    if (!mc_samp_active())
        return;
    mcsamp::trace_stage("SA-MP after game process: removed buildings, object camera, attached objects, spectator");
    mcsamp::game::buildings_process();
    mcsamp::game::objects_after_process();
    mcsamp::game::player_objects_after_process();  // S12c: objek tulang (buang dulu, baru GTA susun senarai lukisan)
    mcsamp::game::actors_after_process();       // S18a: aktor kebal yang ditolak
    mcsamp::game::spectate_after_process();     // S16b: badan penonton disorok, pad hidup semula
    mcsamp::game::own_weapon_remember();
    mcsamp::game::buttons_after_process();      // butang lari + tumbuk yang kita minta kekal nampak
    mcsamp::game::object_edit_after_process();  // S13: butang tindakan GTA disorok semasa edit / pilih objek
    mcsamp::trace_stage("GTA render (after the SA-MP after game process)");
}

extern "C" void mc_samp_draw_2d(void)
{
    if (!mc_samp_active())
        return;

    mcsamp::trace_stage("SA-MP 2D: 3D labels + nametags + textdraws + object editor + status text");
    if (!gMobileMenu.IsActive())
    {
        mcsamp::game::draw_labels();    // S15b: label 3D server, bawah nametag
        mcsamp::game::draw_nametags();  // S3: nametag gaya B, di bawah teks GTA (CFont dilukis lepas ni)
        mcsamp::game::draw_textdraws();  // S11b: textdraw server di atas nametag (R5: semua id, turutan id)
        mcsamp::game::draw_object_edit();  // S13: pemegang X / Y / Z editor objek, kurungan mod pilih objek
    }
    if (mcsamp::object_editing() || mcsamp::state() == mcsamp::State::Connected)
    {
        // teks status untuk masa menyambung sahaja: bila dah masuk server, pulau mcui + log.txt yang tunjuk keadaan (bar editor
        // objek dan bar rumah iPhone pun duduk di tempat ni)
        mcsamp::trace_stage("GTA render (after SA-MP 2D)");
        return;
    }

    char status[120], text[200];
    mcsamp::status_text(status, sizeof(status));
    snprintf(text, sizeof(text), "MALAYCITY SA-MP %s - %s - %s", MC_SAMP_PHASE, status, ScriptState);
    GxtChar text_gxt[200];
    AsciiToGxtChar(text, text_gxt);

    CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
    CFont::SetBackground(false, false);
    CFont::SetProportional(true);
    CFont::SetJustify(false);
    CFont::SetOrientation(FO_CENTRE);
    CFont::SetCentreSize(RsGlobal.screenWidth * 0.9f);
    CFont::SetScale(0.6f);
    CFont::SetColor(CRGBA(255, 255, 255, 230));
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    CFont::SetDropShadowPosition(0);
    CFont::SetEdge(1);
    // bawah skrin: atas tengah kini pulau notis mcui (gaya launcher, 10 Dis 2026), garis debug ni jangan bertindih; atas bar rumah
    CFont::PrintString(RsGlobal.screenWidth * 0.5f, RsGlobal.screenHeight * 0.91f, text_gxt);
    mcsamp::trace_stage("GTA render (after SA-MP 2D)");
}

extern "C" int mc_samp_start_direct(int pause_screen)
{
    if (!mc_samp_active())
        mc_loading_menu();  // GTA asal: menu utama dah terbuka, bukan memuat lagi
    if (!mc_samp_active() || pause_screen || StartRequested)
        return 0;
    StartRequested = true;
    mc_samp_log("main menu: start SA-MP game directly (StartGameScreen::OnNewGameCheck, like the old client)");
    return 1;
}

extern "C" int mc_samp_block_start_game(void)
{
    if (!mc_samp_active() || !StartRequested)
        return 0;
    mc_samp_log("Start Game blocked: the SA-MP world cannot be restarted as single player");
    return 1;
}

extern "C" int mc_samp_block_save(void)
{
    if (!mc_samp_active())
        return 0;
    mc_samp_log("pause save blocked: the SA-MP world is not saved as a single player save");
    return 1;
}

extern "C" void mc_samp_load_texdb(void)
{
    if (!mc_samp_active())
        return;
    TextureDatabaseRuntime *db = TextureDatabaseRuntime::Load("samp", false, DF_Default);
    mc_samp_log("samp texture database: %s", db ? "loaded" : "MISSING (texdb/samp), SA-MP objects have no textures");
}

extern "C" void mc_samp_add_img(void)
{
    if (!mc_samp_active())
        return;
    static const char *const Archives[] = {"TEXDB\\SAMP.IMG", "TEXDB\\SAMPCOL.IMG"};
    for (const char *name : Archives)
    {
        // CdStreamOpen pulang 0 bila fail tiada, sama dengan pemegang arkib pertama: semak dulu
        OSFile f = NULL;
        if (OS_FileOpen(OSFDA_Storage, &f, name, OSFAT_Read) != OSFE_NoError || !f)
        {
            mc_samp_log("archive %s MISSING, skipped (check files in the launcher)", name);
            continue;
        }
        OS_FileClose(f);
        int32 slot = CStreaming::AddImageToList(name, true);
        mc_samp_log("archive %s added (slot %d)", name, (int)slot);
    }
}

// senarai matriks CPlaceable: global GTA dalam Placeable.cpp, tiada dalam Placeable.h
extern CMatrixLinkList gMatrixList;

namespace
{
// Pool masih kosong (hujung CPools::Initialise): ganti dengan saiz lebih besar. Tak pernah kecilkan.
template <typename Pool> void enlarge(Pool *&pool, int32 size, const char *name, const char *why)
{
    const int32 original = pool->GetSize();
    if (original >= size)
        return;
    delete pool;
    pool = new Pool(size, name);
    mc_samp_log("pool %s %d -> %d (%s)", name, (int)original, (int)size, why);
}
}  // namespace

// Pintu #23. Kolisi objek SA-MP (TEXDB\SAMPCOL.IMG) + GTA lebih had pool ColModel asal 10150: CPool::New pulang NULL,
// `new CColModel` bina atas NULL dan CBoundingBox::CBoundingBox tulis alamat 0x0 (crash dari
// CFileLoader::LoadCollisionFileFirstTime, uji iPhone 9 Dis 23:15 + 23:16, SA-MP ON tanpa cache CINFO). Client lama
// (SAMP/mc_limits.ini "colmodels", lalai 50000) dan kuzia15 (50000) guna saiz yang sama. Pool masih kosong di sini;
// CColAccel::startCache (lepas CGame::Init1) ambil saiz baru untuk cache CINFO SA-MP. SA-MP OFF: saiz asal.
// S12a: had lain macam R5 game/patches.cpp ApplyGameLimitPatches (objek 3000 untuk objek server 0.3.7 / open.mp,
// nod senarai sektor dunia untuk objek tu, kenderaan 710 + ped 240 untuk server sesak; kolam penuh = CPool::New NULL
// dan pembina CPed / CVehicle jalan atas NULL). Matriks CPlaceable: pintu #43 (mc_samp_enlarge_matrices).
extern "C" void mc_samp_enlarge_pool(void)
{
    if (!mc_samp_active())
        return;
    enlarge(CPools::ms_pColModelPool, 50000, "ColModel", "SA-MP object collision");
    enlarge(CPools::ms_pObjectPool, 3000, "Objects", "server objects, like R5");
    enlarge(CPools::ms_pPtrNodeSingleLinkPool, 100000, "PtrNode SingleLink", "world sector lists, like R5");
    // R5: 8000 + 5000. Objek 180 x 180 m masuk 36 sektor, jadi 140 objek besar sahaja sudah penuh, dan GTA tulis pada nod NULL
    // (open.mp "Crash addresses" 0x00544BC8, antara crash paling kerap). 100000 = 2000 objek server yang semuanya sebesar tu;
    // bahagian kolam yang belum dipakai tak ambil ingatan telefon
    enlarge(CPools::ms_pPtrNodeDoubleLinkPool, 100000, "PtrNode DoubleLink", "world sector lists of server objects");
    enlarge(CPools::ms_pEntryInfoNodePool, 100000, "EntryInfoNode", "world sector entries of server objects");
    enlarge(CPools::ms_pBuildingPool, 20000, "Buildings", "like R5");
    enlarge(CPools::ms_pDummyPool, 4000, "Dummys", "like R5");
    enlarge(CPools::ms_pVehiclePool, 710, "Vehicles", "server vehicles, like R5");
    enlarge(CPools::ms_pPedPool, 240, "Peds", "server players, like R5");
    enlarge(CPools::ms_pPedIntelligencePool, 240, "PedIntelligence", "one for every ped, like R5");
    // ped pemain lain kita ped skrip dengan task GTA penuh (R5: CPlayerPed dengan pad), jadi lebih task dari R5;
    // client Android lama guna 6000 / 1000 juga
    enlarge(CPools::ms_pTaskPool, 6000, "Task", "like the old Android client");
    enlarge(CPools::ms_pEventPool, 1000, "Event", "like the old Android client");
}

// Pintu #43 (S12a). CGame::Init1 lepas CPlaceable::InitMatrixArray: matriks penuh 900 -> 6000 macam R5 (patch
// CPlaceable matrix array). Bila habis, CPlaceable::AllocateMatrix ambil matriks entiti paling lama (entiti tu tinggal
// arah sahaja, putaran X / Y hilang): objek server dengan putaran jadi rata. Senarai masih kosong di sini.
extern "C" void mc_samp_enlarge_matrices(void)
{
    if (!mc_samp_active())
        return;
    constexpr int32 Matrices = 6000;
    gMatrixList.Shutdown();
    gMatrixList.Init(Matrices);
    mc_samp_log("matrices 900 -> %d (rotated server objects, like R5)", (int)Matrices);
}

// Pintu #25 + #26 (pintu data, mc_gravity.h): GRAVITY GTA. Lalai = pemalar GTA asal; ditukar hanya oleh SA-MP
// (game_mobile/state_gta.cpp gravity: InitGame + RPC 146), jadi SA-MP OFF sama macam GTA asal.
extern "C" {
float mc_door_gravity = 0.008f;
}

// Pintu #24. Bintang wanted HUD ikut server (SetPlayerWantedLevel): SA-MP PC tampal bacaan tahap wanted dalam HUD,
// client lama hook CWidgetPlayerInfo::DrawWanted. Tahap wanted GTA sebenar tak disentuh (polis GTA tak dipanggil).
extern "C" void mc_samp_wanted_display(int *level, int *parole)
{
    if (!mc_samp_active() || !level || !parole)
        return;
    *level = mc_samp_hud_hidden(MC_HUD_WANTED) ? 0 : mcsamp::wanted_level();
    *parole = 0;
}

extern "C" int mc_samp_on(void)
{
    return mc_samp_active();
}

extern "C" int mc_samp_sp_disabled(int func_id)
{
    if (!mc_samp_active())
        return 0;
    if (func_id >= 0 && func_id < MC_SP_COUNT)
    {
        if (!SpLogged[func_id].exchange(true))
            mc_samp_log("single player disabled: %s", SpNames[func_id]);
    }
    return 1;
}
