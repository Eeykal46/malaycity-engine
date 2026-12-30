// C++, tools/gta_harness/entity_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Crash + skrin hitam uji telefon 1 (23 Dis 2026, server UIF), atas kod GTA SEBENAR:
//  - model_gta.cpp: model yang jambatan perlukan kekal dalam memori sampai entiti siap dibina (keretapi dibina atas lokomotif yang
//    GTA baru buang = crash CVehicleModelInfo::CreateInstance);
//  - player_object_gta.cpp: objek tulang tak dicipta atau dipadam semasa GTA melukis (pintu #44), cuma hujung CGame::Process (#46);
//  - pintu CCamera::Fade (#79): skrin tak boleh kekal gelap.
// Bacaan arkib diganti: setiap model yang diminta "siap dibaca", dengan semakan had kenderaan yang sama macam ProcessLoadingChannel.
#define protected public
#define private public
#include "tools/gta_harness/harness.h"
#include "tools/gta_harness/streaming_start.h"

#include "source/samp/core/game.h"
#include "source/samp/core/network.h"
#include "source/samp/core/player_objects.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Collision/ColModel.h"
#include "Code/Collision/TempColModels.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Game.h"
#include "Code/Core/Placeable.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/ModelInfo/AtomicModelInfo.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Core/ModelIds.h"
#include "Code/ModelInfo/PedModelInfo.h"
#include "Code/ModelInfo/VehicleModelInfo.h"
#include "Code/Objects/CutsceneObject.h"
#include "Code/Objects/Object.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Draw.h"
#include "Code/RwStuff/handy.h"
#include "Code/RwStuff/setup.h"
#include "Code/Vehicles/train.h"
#include "RWMBR/SDK/plugin/hanim/rphanim.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <vector>

namespace game = mcsamp::game;
extern Int32 NumTrackNodes[];

static int Failed;
static bool EverSpawned;
static CPed *Remote;
static mcsamp::PlayerObject Slot;  // satu slot aksesori pemain 1
static bool SlotUsed;

namespace mcsamp
{
const ServerSettings &settings()
{
    static ServerSettings s;
    return s;
}
bool local_player_ever_spawned()
{
    return EverSpawned;
}
size_t player_objects_count()
{
    return SlotUsed ? 1 : 0;
}
size_t player_objects_list(PlayerObjectRef *out, size_t max)
{
    if (!SlotUsed || !max)
        return 0;
    out[0].player = 1;
    out[0].slot = 0;
    out[0].object = &Slot;
    return 1;
}
PlayerObject *player_object_slot(uint16_t player, int slot)
{
    return SlotUsed && player == 1 && slot == 0 ? &Slot : nullptr;
}
namespace game
{
CPed *remote_ped_of(uint16_t id)
{
    return id == 1 ? Remote : nullptr;
}
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return 1;
}

static void check(bool ok, const char *format, ...)
{
    va_list a;
    va_start(a, format);
    printf("%s ", ok ? "PASS" : "FAIL");
    vprintf(format, a);
    printf("\n");
    va_end(a);
    Failed += !ok;
}

// ---- pembacaan model
static std::vector<int> ReadOrder;
static int Unreadable = -1;  // model yang tiada dalam arkib

static void read_model(int index)
{
    // CStreaming::ProcessLoadingChannel, semakan had model kenderaan
    if (CModelInfo::GetModelInfo(index)->GetModelType() == MI_TYPE_VEHICLE &&
        CStreaming::ms_vehiclesLoaded.CountMembers() >= CStreaming::desiredNumVehiclesLoaded && !CStreaming::RemoveLoadedVehicle() &&
        !CStreaming::ms_aInfoForModel[index].IsFlagSet(STRFLAG_DONTDELETE | STRFLAG_MISSION_REQUIRED))
    {
        CStreaming::RemoveModel(index);
        return;
    }
    // CStreaming::ConvertBufferToObject, tanpa isi model
    CStreaming::ms_aInfoForModel[index].RemoveFromList();
    CStreaming::ms_numModelsRequested--;
    if (CModelInfo::GetModelInfo(index)->GetModelType() == MI_TYPE_VEHICLE)
        CStreaming::AddToLoadedVehiclesList(index);
    CStreaming::ms_aInfoForModel[index].SetStatus(STRINFO_LOADED);
    ReadOrder.push_back(index);
}

void CStreaming::LoadAllRequestedModels(bool)
{
    std::vector<int> wanted;
    for (CStreamingInfo *i = ms_pStartRequestedList->GetNext(); i != ms_pEndRequestedList; i = i->GetNext())
        wanted.push_back((int)(i - ms_aInfoForModel));
    for (int index : wanted)
        if (index != Unreadable && ms_aInfoForModel[index].GetStatus() == STRINFO_LOADREQUESTED)
            read_model(index);
}

// ---- keretapi: GTA sebenar bina lokomotif + 3 gerabak + pemandu di sini, tanpa semak model
static int TrainsBuilt;
static bool TrainModelsReady;
static const char *TrainMissing = "";

void CTrain::CreateMissionTrain(CVector, bool, UInt32 config, CTrain **engine, CTrain **, Int32, Int32, bool)
{
    ++TrainsBuilt;
    static const int Needs[3][3] = {{538, 570, MODEL_MALE01}, {537, 569, MODEL_MALE01}, {449, 449, 449}};
    TrainModelsReady = true;
    for (int model : Needs[config == 5 ? 0 : config == 3 ? 1 : 2])
        TrainModelsReady = TrainModelsReady && CStreaming::HasModelLoaded(model);
    *engine = NULL;
}

static CColModel *box_model()
{
    CColModel *m = new CColModel();
    m->SetBoundBoxMin(CVector(-0.2f, -0.2f, -0.2f));
    m->SetBoundBoxMax(CVector(0.2f, 0.2f, 0.2f));
    m->SetBoundOffset(CVector(0.0f, 0.0f, 0.0f));
    m->SetBoundRadius(0.4f);
    return m;
}

static bool loaded(int model)
{
    return CStreaming::HasModelLoaded(model);
}
static bool locked(int model)
{
    return CStreaming::ms_aInfoForModel[model].IsFlagSet(STRFLAG_MISSION_REQUIRED) != 0;
}

static void start_game()
{
    static RwMatrix work[2];
    static RwCamera rw_camera;
    static RwFrame rw_frame;
    CPools::Initialise();
    CPlaceable::InitMatrixArray();
    CModelInfo::Initialise();
    CTempColModels::Initialise();
    CModelInfo::AddPedModel(0)->SetColModel(&CTempColModels::ms_colModelPed1, false);
    CModelInfo::AddPedModel(MODEL_MALE01)->SetColModel(&CTempColModels::ms_colModelPed1, false);
    for (int model = 400; model <= 611; ++model)
        CModelInfo::AddVehicleModel(model);
    for (int model : {18631, 18632, 18633})
        CModelInfo::AddAtomicModel(model)->SetColModel(box_model(), false);
    for (int i = 0; i < NUM_MODEL_INFOS; ++i)
        if (CBaseModelInfo *mi = CModelInfo::GetModelInfo(i))
            mi->m_txdIndex = 0;  // IDE game tiada di sini: satu kamus tekstur kosong untuk semua
    start_streaming();
    CGame::m_pWorkingMatrix1 = &work[0];
    CGame::m_pWorkingMatrix2 = &work[1];
    CTimer::m_snTimeInMilliseconds = 100000;
    CTimer::ms_fTimeStep = 50.0f / 60.0f;
    rw_camera.object.object.parent = &rw_frame;
    Scene.camera = &rw_camera;
    TheCamera.m_pRwCamera = &rw_camera;
    TheCamera.Init();
    TheCamera.m_pRwCamera = &rw_camera;
}

static void models()
{
    printf("---- models: 22 vehicle models at most, like the game without SA-MP\n");
    CStreaming::desiredNumVehiclesLoaded = 22;
    for (int model = 400; model < 422; ++model)
        CStreaming::RequestModel(model, STRFLAG_FORCE_LOAD);
    CStreaming::LoadAllRequestedModels(false);
    check(CStreaming::ms_vehiclesLoaded.CountMembers() == 22, "22 vehicle models loaded, nobody drives them");

    // cara lama (build 154): semua model keretapi diminta satu-satu, tanpa kunci
    static const int Train[] = {538, 570, 537, 569, 449};
    CStreaming::desiredNumVehiclesLoaded = 3;
    for (int model : Train)
    {
        CStreaming::RequestModel(model, STRFLAG_FORCE_LOAD);
        CStreaming::LoadAllRequestedModels(false);
    }
    bool all = true;
    for (int model : Train)
        all = all && loaded(model);
    check(!all, "this test can see the crash: without the lock GTA throws train models out again");

    for (int model : Train)
        CStreaming::RemoveModel(model);
    CStreaming::desiredNumVehiclesLoaded = 3;
    bool kept = true;
    for (int model : Train)
        kept = game::require_model(model) && kept;
    for (int model : Train)
        kept = kept && loaded(model) && locked(model);
    check(kept, "require_model: all five stay, even with room for three vehicle models only");
    for (int model : Train)
        game::release_model(model);
    check(!locked(538) && loaded(538), "release_model: unlocked, still there until the space is needed");
    check(game::require_model(538) && locked(538), "a model that is already loaded is locked too");
    game::release_model(538);

    Unreadable = 611;
    check(!game::require_model(611) && CStreaming::ms_aInfoForModel[611].GetStatus() == STRINFO_NOTLOADED &&
              CStreaming::ms_pStartRequestedList->GetNext() == CStreaming::ms_pEndRequestedList,
          "a file that cannot be read: refused, nothing left in the request list");
    Unreadable = -1;
    check(!game::require_model(-1) && !game::require_model(20000) && !game::require_model(19999), "numbers without a model: refused");
}

static bool train(int model)
{
    game::VehicleSpawn s;
    s.id = 10;
    s.model = model;
    s.x = 100.0f;
    s.y = 100.0f;
    s.z = 10.0f;
    TrainsBuilt = 0;
    TrainModelsReady = false;
    game::vehicle_create(s);
    return TrainsBuilt == 1 && TrainModelsReady;
}

static void trains()
{
    printf("---- trains: every model is there when GTA builds the carriages\n");
    NumTrackNodes[0] = 100;
    for (int limit : {22, 1})
    {
        CStreaming::desiredNumVehiclesLoaded = limit;
        for (int model : {538, 537, 449})
        {
            for (int m : {538, 570, 537, 569, 449})
                CStreaming::RemoveModel(m);
            check(train(model), "train %d, room for %d vehicle models", model, limit);
        }
    }
    check(!locked(538) && !locked(570) && !locked(MODEL_MALE01), "no lock left behind");
    CStreaming::RemoveModel(570);
    Unreadable = 570;
    TrainsBuilt = 0;
    train(538);
    check(TrainsBuilt == 0, "carriage model cannot be read: no train, no crash");
    Unreadable = -1;
    game::vehicle_model_limit();
    check(CStreaming::desiredNumVehiclesLoaded > 212, "SA-MP switches the vehicle model limit off");
}

// ---- objek tulang
static CObject *accessory()
{
    CObject *found = NULL;
    for (int i = 0; i < CPools::GetObjectPool().GetSize(); ++i)
        if (CObject *o = CPools::GetObjectPool().GetSlot(i))
            found = o;
    return found;
}
static int accessories()
{
    return CPools::GetObjectPool().GetNoOfUsedSpaces();
}

static void attached_objects()
{
    printf("---- attached objects: nothing is created or deleted while GTA draws\n");
    static CPedStats stats;
    Remote = new CPed(PEDTYPE_CIVMALE);
    Remote->m_pPedStats = &stats;
    Remote->SetModelIndexNoCreate(0);
    Remote->SetPosition(CVector(10.0f, 10.0f, 10.0f));
    CWorld::Add(Remote);
    for (int model : {18631, 18632, 18633})
        CStreaming::ms_aInfoForModel[model].SetStatus(STRINFO_LOADED);

    Slot.model = 18632;
    Slot.bone = 2;
    Slot.version = 1;
    SlotUsed = true;
    mc_samp_peds_after_prerender();
    check(accessories() == 0, "new accessory: not during the drawing");
    game::player_objects_after_process();
    CObject *first = accessory();
    check(first && first->GetModelIndex() == 18632, "created after the game process");
    mc_samp_peds_after_prerender();
    check(accessories() == 1 && accessory() == first, "drawing: the same object");

    // pemain dalam pandangan tukar aksesori sejurus sebelum GTA melukis
    Slot.model = 18633;
    Slot.version = 2;
    mc_samp_peds_after_prerender();
    check(accessories() == 1 && accessory() == first, "accessory replaced: the old object lives until the frame is drawn");
    game::player_objects_after_process();
    check(accessories() == 1 && accessory()->GetModelIndex() == 18633, "then the new one takes its place");

    CObject *second = accessory();
    SlotUsed = false;
    mc_samp_peds_after_prerender();
    check(accessories() == 1 && accessory() == second, "accessory removed: still there while the frame is drawn");
    game::player_objects_after_process();
    check(accessories() == 0, "deleted after it");

    SlotUsed = true;
    Slot.version = 3;
    game::player_objects_after_process();
    CWorld::Remove(Remote);
    delete Remote;
    Remote = NULL;
    mc_samp_peds_after_prerender();
    check(accessories() == 1, "player leaves the stream: still there while the frame is drawn");
    game::player_objects_after_process();
    check(accessories() == 0, "deleted after it");
    SlotUsed = false;
    game::player_objects_after_process();
}

// ---- skrin gelap
static void frames(int n)
{
    while (n-- > 0)
        TheCamera.ProcessFade();
}

static void fade()
{
    printf("---- the screen never stays dark\n");
    EverSpawned = false;
    TheCamera.Fade(0.0f, CCamera::FADE_OUT);  // main.scm SA-MP: gelap, 0.5 saat, terang dalam 1 saat
    frames(30);
    check(TheCamera.GetScreenFadeStatus() == DARK_SCREEN, "start of the game: dark");
    TheCamera.Fade(1.0f, CCamera::FADE_IN);
    frames(70);
    check(TheCamera.GetScreenFadeStatus() == CLEAR_SCREEN && CDraw::FadeValue == 0, "one second later: clear");

    TheCamera.Fade(0.0f, CCamera::FADE_OUT);
    frames(2);
    EverSpawned = true;  // server spawn pemain semasa skrin masih gelap
    TheCamera.Fade(1.0f, CCamera::FADE_IN);
    frames(70);
    check(TheCamera.GetScreenFadeStatus() == CLEAR_SCREEN && CDraw::FadeValue == 0, "spawned while it was dark: it still clears");
    TheCamera.Fade(2.0f, CCamera::FADE_OUT);  // mati, pintu masuk, skrip
    frames(200);
    check(TheCamera.GetScreenFadeStatus() == CLEAR_SCREEN, "after the first spawn nothing makes it dark");
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    start_game();
    models();
    trains();
    attached_objects();
    fade();
    printf("entity_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
