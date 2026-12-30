// C++, source/samp/game_mobile/model_preview_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S11d model preview fon 5: model dilukis ke tekstur 256 x 256 macam R5 CModelPreview (game/model_preview.cpp) dan
// client Android lama CSnapShotHelper. Tiada hook: fungsi RenderWare + GTA dipanggil ikut nama.
//   Babak: kamera RW sendiri di (0, 0, 50) pandang ke -y (frame: anjak 50, pusing x 90 darjah), klip 0.01 .. 300,
//   tingkap pandang 0.5 x 0.5, perspektif, dalam Scene.world; cahaya ambien putih (1, 1, 1) ditambah ke dunia masa
//   melukis (cahaya GTA tetap ada, macam R5). Latar = RwCameraClear warna latar textdraw (alfa disimpan).
//   Ped (R5 RenderPed): ped GTA sementara (CCivilianPed, animasi berdiri), di (0, zum x -2.25, 50.05; 50.15 untuk 162),
//   pusing x / y / z (RwMatrixRotate PRECONCAT macam R5), animasi dikemas kini 100 s, CRenderer::RenderOneNonRoad.
//   Kenderaan (R5 RenderVehicle): kenderaan GTA sementara, y = (-1 - 2 x jejari kolisi) x zum (bot: -5.5 - 2.5 x jejari),
//   warna 1 / 2 kalau kedua-dua bukan -1, CRenderer::RenderOneNonRoad (lampu entiti, bahan warna, tingkap alfa).
//   Objek (R5 RenderObject): objek RW mentah (CreateInstance), frame dianjak (-pusat.x, (-0.1 - 2.25 x jejari) x zum,
//   50 - pusat.z), pusing x / y / z (18631: z 180), RpAtomicRender / RpClumpRender, keadaan render R5 (rujukan alfa 0,
//   tiada cull, tiada kabus).
// Beza GL mudah alih (tiada dalam PC):
// - RwRasterCreate camera texture = RQRenderTarget RGB565 (tiada alfa): diganti RGBA8888 berkongsi satu penimbal
//   kedalaman 24-bit (TDT_HighAcc, kalau tiada 16) supaya latar alfa 0 jadi telus macam SA-MP PC.
// - Tekstur sasaran render GL terbalik menegak (v 0 = bawah): dilukis dengan v terbalik (textdraw_gta.cpp), macam
//   client Android lama (uv_reflected untuk fon 5).
// - emu_SetCameraPosition (pantulan / kilat cat kenderaan) = kamera kita masa melukis, dipulihkan selepas.
// Dipanggil dari pintu #1 (awal CGame::Process): tiada kamera lain sedang dikemas kini (macam pantulan + bayang GTA
// sebelum kamera utama).
#include "../core/game.h"
#include "../core/textdraws.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Animation/RpAnimBlend.h"
#include "Code/Control/carctrl.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Renderer.h"
#include "Code/Core/World.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/VehicleModelInfo.h"
#include "Code/Peds/CivilianPed.h"
#include "Code/Peds/PedType.h"
#include "Code/Peds/copped.h"  // CPool<CPed, CCopPed>: saiz storan kolam ped
#include "Code/Renderer/Streaming.h"
#include "Code/RwStuff/VisibilityPlugins.h"
#include "Code/RwStuff/handy.h"
#include "Code/RwStuff/setup.h"
#include "Code/Vehicles/Boat.h"
#include "Code/Vehicles/Heli.h"    // kolam kenderaan: slot = CHeli pada 32-bit, CPlane pada 64-bit (Pools.h)
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"
#include "RWMBR/SDK/driver/mbr/baintogl.h"
#include "RWMBR/SDK/rq/RQRenderTarget.h"
#include "RWMBR/SDK/src/bacamera.h"
#include "RWMBR/SDK/src/baframe.h"
#include "RWMBR/SDK/src/baraster.h"
#include "RWMBR/SDK/src/batextur.h"
#include "RWMBR/SDK/src/plcore/bamatrix.h"
#include "RWMBR/SDK/world/baclump.h"
#include "RWMBR/SDK/world/balight.h"
#include "RWMBR/SDK/world/baworobj.h"

#include <cstring>

// GTA mudah alih: diisytihar sendiri dalam fail GTA yang memanggilnya (specialfx.cpp, WaterLevel.cpp)
void DefinedState();
void emu_SetCameraPosition(float *cameraPosition);  // gl2toes2/ImplEnvMap.cpp (GLfloat = float)
float *emu_GetCameraPosition();

namespace
{
using mcsamp::PreviewKind;
using mcsamp::PreviewPlan;
using mcsamp::TextDraw;

constexpr int Size = 256;  // R5: raster 256 x 256 (0x505 = camera texture 8888)
const RwV3d AxisX = {1.0f, 0.0f, 0.0f};
const RwV3d AxisY = {0.0f, 1.0f, 0.0f};
const RwV3d AxisZ = {0.0f, 0.0f, 1.0f};

RwCamera *Camera;
RwFrame *CameraFrame;
RpLight *Light;
RQRenderTarget *Depth;  // penimbal kedalaman dikongsi semua tekstur gambar model (tak pernah dibuang)
bool SetupDone, SetupOk;
unsigned Logs;

bool log_ok()
{
    return ++Logs <= 60 || Logs % 100 == 0;
}

// R5 CModelPreview::Reset
bool setup(bool &retry)
{
    if (SetupDone)
        return SetupOk;
    if (!Scene.world)
    {
        retry = true;  // dunia GTA belum dicipta: cuba lagi
        return false;
    }
    SetupDone = true;
    Light = RpLightCreate(rpLIGHTAMBIENT);  // putih (1, 1, 1, 1) lalai RpLightCreate, macam R5
    Camera = RwCameraCreate();
    CameraFrame = RwFrameCreate();
    Depth = RQRenderTarget::Create(Size, Size, TCT_RGB_565, TDT_HighAcc);
    if (!Light || !Camera || !CameraFrame || !Depth)
    {
        mc_samp_log("TextDraw model preview: scene not created (light %d, camera %d, frame %d, depth %d): previews off",
                    Light != NULL, Camera != NULL, CameraFrame != NULL, Depth != NULL);
        return false;
    }
    const RwV3d pos = {0.0f, 0.0f, 50.0f};
    RwFrameTranslate(CameraFrame, &pos, rwCOMBINEPRECONCAT);
    RwFrameRotate(CameraFrame, &AxisX, 90.0f, rwCOMBINEPRECONCAT);
    RwCameraSetFrame(Camera, CameraFrame);
    RwCameraSetFarClipPlane(Camera, 300.0f);
    RwCameraSetNearClipPlane(Camera, 0.01f);
    const RwV2d window = {0.5f, 0.5f};
    RwCameraSetViewWindow(Camera, &window);
    RwCameraSetProjection(Camera, rwPERSPECTIVE);
    RpWorldAddCamera(Scene.world, Camera);
    SetupOk = true;
    mc_samp_log("TextDraw model preview: scene ready (camera at (0, 0, 50) looking along -y, ambient light, %dx%d RGBA "
                "targets sharing one depth buffer)",
                Size, Size);
    return true;
}

// tekstur sasaran 256 x 256 RGBA (RwRasterCreate camera texture GL = RGB565 tanpa alfa: sasaran ditukar)
RwTexture *make_target()
{
    RwRaster *raster = RwRasterCreate(Size, Size, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888);
    if (!raster)
        return NULL;
    _rwGlRasterExt *ext = RASTEREXTFROMRASTER(raster);
    if (ext->rt)
    {
        RQRenderTarget *rgba = RQRenderTarget::Create(Size, Size, TCT_RGBA_8888, Depth);
        if (rgba)
        {
            RQRenderTarget::Delete(ext->rt);
            ext->rt = rgba;
            ext->tex = rgba->GetTexture();
        }
    }
    RwTexture *texture = RwTextureCreate(raster);
    if (!texture)
    {
        RwRasterDestroy(raster);
        return NULL;
    }
    RwTextureSetFilterMode(texture, rwFILTERLINEAR);
    RwTextureSetAddressing(texture, rwTEXTUREADDRESSCLAMP);
    return texture;
}

// model dimuat (REQUEST_MODEL + LOAD_ALL_MODELS_NOW macam R5 RequestModel + LoadRequestedModels); loaded_here = kita
// yang muat (dilepas selepas melukis, macam R5 ReleaseModel = MARK_MODEL_AS_NO_LONGER_NEEDED)
bool load(int model, bool &loaded_here)
{
    loaded_here = false;
    if (model < 0 || model >= NUM_MODEL_INFOS || !CModelInfo::GetModelInfo(model))
        return false;
    if (CStreaming::HasModelLoaded(model))
        return true;
    CStreaming::RequestModel(model, STRFLAG_MISSION_REQUIRED | STRFLAG_FORCE_LOAD);
    CStreaming::LoadAllRequestedModels(false);
    loaded_here = CStreaming::HasModelLoaded(model);
    return loaded_here;
}

void unload(int model, bool loaded_here)
{
    if (loaded_here)
        CStreaming::SetMissionDoesntRequireModel(model);
}

float radius_of(int model, CVector *centre)
{
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(model);
    if (centre)
        *centre = CVector(0.0f, 0.0f, 0.0f);
    if (!mi || !mi->HasColModel())
        return 1.0f;  // R5 anggap kolisi ada; tiada = jejari 1 (lukis juga)
    if (centre)
        *centre = mi->GetColModel().GetBoundOffset();
    return mi->GetColModel().GetBoundRadius();
}

// R5 GameRotateRwMatrixOnAxis x, y, z (RwMatrixRotate PRECONCAT, darjah); 0 = langkau
void rotate_entity(CEntity *e, float rx, float ry, float rz)
{
    RwMatrix m;
    memset(&m, 0, sizeof(m));
    CMatrix &cm = e->GetMatrix();
    cm.UpdateRwMatrix(&m);
    if (rx != 0.0f)
        RwMatrixRotate(&m, &AxisX, rx, rwCOMBINEPRECONCAT);
    if (ry != 0.0f)
        RwMatrixRotate(&m, &AxisY, ry, rwCOMBINEPRECONCAT);
    if (rz != 0.0f)
        RwMatrixRotate(&m, &AxisZ, rz, rwCOMBINEPRECONCAT);
    cm.UpdateMatrix(&m);
    e->UpdateRwMatrix();
    e->UpdateRwFrame();
}

float SavedCameraPos[3];

// R5: SetCameraRasters, SetVisibilityCamera, ClearCamera(latar, imej + z), BeginCameraUpdate, WorldAddLight, keadaan
// render 6 / 8 / 7 (+ 14 kabus mati)
bool begin(RwTexture *target, uint32_t background_abgr)
{
    RwCameraSetRaster(Camera, RwTextureGetRaster(target));
    CVisibilityPlugins::SetRenderWareCamera(Camera);
    RwRGBA colour;
    colour.red = (RwUInt8)(background_abgr & 0xFF);  // ABGR: bait memori R, G, B, A = RwRGBA
    colour.green = (RwUInt8)((background_abgr >> 8) & 0xFF);
    colour.blue = (RwUInt8)((background_abgr >> 16) & 0xFF);
    colour.alpha = (RwUInt8)(background_abgr >> 24);
    RwCameraClear(Camera, &colour, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    if (!RwCameraBeginUpdate(Camera))
    {
        RwCameraSetRaster(Camera, NULL);
        CVisibilityPlugins::SetRenderWareCamera(Scene.camera);
        return false;
    }
    memcpy(SavedCameraPos, emu_GetCameraPosition(), sizeof(SavedCameraPos));
    float pos[3] = {0.0f, 0.0f, 50.0f};
    emu_SetCameraPosition(pos);
    RpWorldAddLight(Scene.world, Light);
    DefinedState();
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *)rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    return true;
}

void end()
{
    RwCameraEndUpdate(Camera);
    RpWorldRemoveLight(Scene.world, Light);
    RwCameraSetRaster(Camera, NULL);
    emu_SetCameraPosition(SavedCameraPos);
    CVisibilityPlugins::SetRenderWareCamera(Scene.camera);
    DefinedState();
}

bool render_ped(const TextDraw &t, int model, RwTexture *target, const char **why, bool &retry)
{
    // kolam penuh: CPed::operator new = NULL lalu pembina jalan atas NULL (tiada semakan): jangan cipta
    if (CPools::GetPedPool().GetNoOfFreeSpaces() <= 0)
    {
        *why = "ped pool full (try again later)";
        retry = true;
        return false;
    }
    bool loaded_here = false;
    if (!load(model, loaded_here))
    {
        *why = "ped model could not be loaded";
        return false;
    }
    CCivilianPed *ped = new CCivilianPed(PEDTYPE_CIVMALE, (UInt32)model);  // SetModelIndex: clump + animasi berdiri
    if (!ped || !ped->GetRwObject())
    {
        delete ped;
        unload(model, loaded_here);
        *why = "ped has no RenderWare clump";
        return false;
    }
    ped->SetPosition(CVector(0.0f, t.zoom * -2.25f, model == 162 ? 50.15f : 50.05f));
    rotate_entity(ped, t.rx, t.ry, t.rz);
    RpAnimBlendClumpUpdateAnimations((RpClump *)ped->GetRwObject(), 100.0f, true);  // R5 UpdateClumpAnimations(100, 1)
    ped->UpdateRpHAnim();
    const bool ok = begin(target, t.background_abgr);
    if (ok)
    {
        CRenderer::RenderOneNonRoad(ped);
        end();
    }
    // tak pernah masuk dunia (~CPed: CWorld::Remove, senarai kosong); rujukan dibuang macam CTheScripts::RemoveThisPed
    CWorld::RemoveReferencesToDeletedObject(ped);
    delete ped;
    unload(model, loaded_here);
    if (!ok)
        *why = "camera update failed";
    return ok;
}

bool render_vehicle(const TextDraw &t, int model, RwTexture *target, const char **why, bool &retry)
{
    if (CPools::GetVehiclePool().GetNoOfFreeSpaces() <= 0)
    {
        *why = "vehicle pool full (try again later)";
        retry = true;
        return false;
    }
    bool loaded_here = false;
    if (!load(model, loaded_here))
    {
        *why = "vehicle model could not be loaded";
        return false;
    }
    CVehicle *v = CModelInfo::IsBoatModel(model) ? (CVehicle *)new CBoat(model, MISSION_VEHICLE)
                                                 : CCarCtrl::GetNewVehicleDependingOnCarModel(model, MISSION_VEHICLE);
    if (!v || !v->GetRwObject())
    {
        delete v;
        unload(model, loaded_here);
        *why = "vehicle could not be created";
        return false;
    }
    const float radius = radius_of(model, NULL);
    float y = (-1.0f - (radius + radius)) * t.zoom;
    if (v->GetVehicleType() == VEHICLE_TYPE_BOAT)
        y = -5.5f - radius * 2.5f;  // R5: bot tanpa zum
    v->SetPosition(CVector(0.0f, y, 50.0f));
    if (t.color1 != -1 && t.color2 != -1)
    {
        v->m_colour1 = (uint8)t.color1;  // R5 SetColor((BYTE)primary, (BYTE)secondary)
        v->m_colour2 = (uint8)t.color2;
    }
    rotate_entity(v, t.rx, t.ry, t.rz);
    const bool ok = begin(target, t.background_abgr);
    if (ok)
    {
        CRenderer::RenderOneNonRoad(v);
        end();
    }
    CWorld::Remove(v);  // tak pernah masuk dunia: senarai kosong (macam DELETE_CAR + vehicle_gta.cpp)
    CWorld::RemoveReferencesToDeletedObject(v);
    delete v;
    unload(model, loaded_here);
    if (!ok)
        *why = "camera update failed";
    return ok;
}

void destroy_instance(RwObject *object)
{
    if (RwObjectGetType(object) == rpATOMIC)
    {
        RpAtomic *atomic = (RpAtomic *)object;
        RwFrame *frame = RpAtomicGetFrame(atomic);
        RpAtomicDestroy(atomic);
        if (frame)
            RwFrameDestroy(frame);
    }
    else
    {
        RpClump *clump = (RpClump *)object;
        if (IsClumpSkinned(clump))
            RpClumpForAllAtomics(clump, AtomicRemoveAnimFromSkinCB, NULL);  // macam CEntity::DeleteRwObject
        RpClumpDestroy(clump);
    }
}

bool render_object(const TextDraw &t, int model, RwTexture *target, const char **why)
{
    bool loaded_here = false;
    if (!load(model, loaded_here))
    {
        *why = "object model could not be loaded";
        return false;
    }
    RwObject *object = CModelInfo::GetModelInfo(model)->CreateInstance();
    if (!object)
    {
        unload(model, loaded_here);
        *why = "object has no RenderWare instance";
        return false;
    }
    CVector centre;
    const float radius = radius_of(model, &centre);
    const float distance = (-0.1f - radius * 2.25f) * t.zoom;
    RwFrame *frame = (RwFrame *)rwObjectGetParent(object);
    if (frame)
    {
        const RwV3d pos = {-centre.x, distance, 50.0f - centre.z};
        RwFrameTranslate(frame, &pos, rwCOMBINEPRECONCAT);
        if (model == mcsamp::PreviewQuestionMark)
            RwFrameRotate(frame, &AxisZ, 180.0f, rwCOMBINEPRECONCAT);
        else
        {
            if (t.rx != 0.0f)
                RwFrameRotate(frame, &AxisX, t.rx, rwCOMBINEPRECONCAT);
            if (t.ry != 0.0f)
                RwFrameRotate(frame, &AxisY, t.ry, rwCOMBINEPRECONCAT);
            if (t.rz != 0.0f)
                RwFrameRotate(frame, &AxisZ, t.rz, rwCOMBINEPRECONCAT);
        }
        RwFrameUpdateObjects(frame);
    }
    const bool ok = begin(target, t.background_abgr);
    if (ok)
    {
        RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)0);  // R5 keadaan 30 = 0, 20 = 0, 14 = 0
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
        if (RwObjectGetType(object) == rpATOMIC)
            RpAtomicRender((RpAtomic *)object);
        else
            RpClumpRender((RpClump *)object);
        end();
    }
    destroy_instance(object);
    unload(model, loaded_here);
    if (!ok)
        *why = "camera update failed";
    return ok;
}
}  // namespace

namespace mcsamp
{
namespace game
{
RwTexture *model_preview_render(int index, const TextDraw &t, bool &retry)
{
    retry = false;
    const int asked = (int)(int16_t)t.model;
    const bool valid = asked >= 0 && asked < NUM_MODEL_INFOS;
    CBaseModelInfo *mi = valid ? CModelInfo::GetModelInfo(asked) : NULL;
    const bool question_mark = CModelInfo::GetModelInfo(PreviewQuestionMark) != NULL;
    const PreviewPlan plan = textdraw_preview_plan(asked, mi && mi->GetModelType() == MI_TYPE_PED, mi != NULL,
                                                   question_mark);
    const uint32_t b = t.background_abgr;
    const uint32_t background = ((b & 0xFFu) << 24) | (((b >> 8) & 0xFFu) << 16) | (((b >> 16) & 0xFFu) << 8) | (b >> 24);
    char asked_text[24] = "";
    if (plan.model != asked)
        snprintf(asked_text, sizeof(asked_text), " (asked %d)", asked);
    char what[200];
    snprintf(what, sizeof(what), "%s model %d%s (rotation %.1f, %.1f, %.1f, zoom %.2f, colours %d / %d, background "
             "%08X)", preview_kind_name(plan.kind), plan.model, asked_text, t.rx, t.ry, t.rz, t.zoom, (int)t.color1,
             (int)t.color2, background);
    if (plan.kind == PreviewKind::None)
    {
        if (log_ok())
            mc_samp_log("TextDraw %d model preview: model %d: %s", index, asked, plan.why);
        return NULL;
    }
    if (!setup(retry))
    {
        if (retry && log_ok())
            mc_samp_log("TextDraw %d model preview: %s: GTA world not ready yet (try again later)", index, what);
        return NULL;
    }
    RwTexture *target = make_target();
    if (!target)
    {
        retry = true;
        if (log_ok())
            mc_samp_log("TextDraw %d model preview: %s: no %dx%d target texture (graphics memory? try again later)",
                        index, what, Size, Size);
        return NULL;
    }
    const char *why = "";
    bool ok = false;
    switch (plan.kind)
    {
    case PreviewKind::Ped:
        ok = render_ped(t, plan.model, target, &why, retry);
        break;
    case PreviewKind::Vehicle:
        ok = render_vehicle(t, plan.model, target, &why, retry);
        break;
    default:
        ok = render_object(t, plan.model, target, &why);
        break;
    }
    if (!ok)
    {
        RwTextureDestroy(target);
        if (log_ok())
            mc_samp_log("TextDraw %d model preview: %s: %s, nothing drawn", index, what, why);
        return NULL;
    }
    if (log_ok())
        mc_samp_log("TextDraw %d model preview: %s rendered %dx%d%s%s", index, what, Size, Size,
                    plan.why[0] ? ", " : "", plan.why);
    return target;
}
}  // namespace game
}  // namespace mcsamp
