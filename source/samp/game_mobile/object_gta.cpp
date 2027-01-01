// C++, source/samp/game_mobile/object_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S12a jambatan objek server (game.h bahagian S12a); S12b objek dilekat + cari objek untuk surfing. Ikut client Android lama (game/object.cpp CObject: create_object
// + put_object_at, InstantRotate = CPlaceable::SetOrientation, MoveTo / Process: matriks + laju ditetapkan setiap
// frame, ~CObject = destroy_object) tetapi GTA dipanggil terus ikut nama macam badan arahan skrip GTA:
// CREATE_OBJECT (script.cpp case 263: SetAlpha 255, CObject::Create, MISSION_OBJECT, SetupBigBuilding untuk model
// LOD, CWorld::Add), SET_OBJECT_COORDINATES (CObject::Teleport), SET_OBJECT_ROTATION (CWorld::Remove, matriks,
// CWorld::Add), DELETE_OBJECT. Bukan macam skrip: tiada jarak tengah jisim ke tapak (SA-MP letak titik asal model
// tepat di kedudukan server) dan tiada ClearSpaceForMissionEntity (kenderaan / pemain server berdekatan tak boleh
// dibuang). Model tak dimuat terus: objek masuk dunia, streaming GTA muat model bila dekat (CStreaming::
// ProcessEntitiesInSectorList) macam client lama; R5 PC tunggu model dimuat (tersentak bila banyak objek).
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Core/Pools.h"
#include "Code/Core/player.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Vehicles/Vehicle.h"

#include <algorithm>
#include <cmath>
#include <strings.h>
#include <unordered_map>
#include "Code/Core/World.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Objects/CutsceneObject.h"  // kolam objek GTA: CPool<CObject, CCutsceneObject>
#include "Code/Objects/Object.h"
#include "Code/Objects/ObjectData.h"  // S12f CObjectInfo (kamera tembus)

namespace
{
constexpr int Slots = 2000;  // id SA-MP 0..1999 (teras objects.cpp)
int32 Handles[Slots];        // handle kolam objek GTA (CPools::GetObjectPool().GetIndex), -1 = tiada
bool Ready;

// S12f kamera tembus (client lama CObject::SetNoCameraCol UJI43): salinan CObjectInfo objek ni sahaja dengan
// m_CamAvoidThis = CAMERA_DISALLOW_COLLISION (CWorld::CameraToIgnoreThisObject = kamera tembus). Maklumat asal
// CObjectData::ms_aObjectInfo dikongsi model, jadi tak diubah.
struct NoCamera
{
    CObjectInfo info;
    CObjectInfo *original;  // CObjectData::ms_aObjectInfo[...] (dipasang balik sebelum objek dibuang)
};
std::unordered_map<uint16_t, NoCamera> NoCameras;

// S12f jarak lukis objek server (client lama UJI42): entiti -> jarak; pintu #47 / #48 tukar jarak model sementara
std::unordered_map<const CEntity *, float> DrawDistances;

// AttachObjectToObject dengan SyncRotation 0 (SA-MP PC: PositionAttachedEntity GTA, lepas tu putaran sendiri ditulis balik)
std::unordered_map<uint16_t, mcsamp::game::ObjectPose> OwnRotations;

void init()
{
    if (Ready)
        return;
    Ready = true;
    for (int32 &h : Handles)
        h = -1;
}

CObject *object_of(uint16_t id)
{
    init();
    if (id >= Slots || Handles[id] < 0)
        return NULL;
    CObject *o = CPools::GetObjectPool().GetAt(Handles[id]);
    if (!o)
        Handles[id] = -1;  // GTA dah buang (tak patut berlaku untuk MISSION_OBJECT)
    return o;
}

void set_matrix(CObject *o, const mcsamp::game::ObjectPose &p)
{
    CMatrix &m = o->GetMatrix();
    m.GetRight() = CVector(p.right[0], p.right[1], p.right[2]);
    m.GetForward() = CVector(p.forward[0], p.forward[1], p.forward[2]);
    m.GetUp() = CVector(p.up[0], p.up[1], p.up[2]);
    m.GetTranslate() = CVector(p.pos[0], p.pos[1], p.pos[2]);
    o->UpdateRwMatrix();
    o->UpdateRwFrame();
}
}  // namespace

namespace mcsamp
{
namespace game
{
int object_model_kind(int32_t model)
{
    if (model < 0 || model >= NUM_MODEL_INFOS)
        return 0;
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(model);
    if (!mi)
        return 0;
    const uint8 type = mi->GetModelType();
    if (type == MI_TYPE_VEHICLE || type == MI_TYPE_PED)
        return 2;
    return mi->HasColModel() ? 1 : 0;  // tanpa kolisi: CEntity::GetBoundRect baca NULL bila objek / pickup masuk dunia
}

bool object_create(uint16_t id, int32_t model, const ObjectPose &pose)
{
    init();
    if (id >= Slots || object_model_kind(model) != 1)
        return false;
    object_destroy(id);
    // CPool::New pulang NULL bila penuh: semak dulu (CObject::Create cuba sekali lagi tanpa semakan)
    if (CPools::GetObjectPool().GetNoOfFreeSpaces() <= 0)
        return false;
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(model);
    mi->SetAlpha(255);
    CObject *o = CObject::Create(model, false);
    if (!o)
        return false;
    o->ObjectCreatedBy = MISSION_OBJECT;  // GTA tak buang (objek sementara / rawak sahaja)
    set_matrix(o, pose);
    if (mi->AsLodAtomicModelInfoPtr())
        o->SetupBigBuilding();
    CWorld::Add(o);
    Handles[id] = CPools::GetObjectPool().GetIndex(o);
    return true;
}

void object_destroy(uint16_t id)
{
    CObject *o = object_of(id);
    if (!o)
        return;
    materials_clear(o);  // S12d
    OwnRotations.erase(id);
    // S12f: maklumat kamera asal dipasang balik dulu (CWorld::Remove / ~CObject boleh baca m_pObjectInfo), jarak lukis
    // dilupakan
    const auto nc = NoCameras.find(id);
    if (nc != NoCameras.end())
    {
        if (o->m_pObjectInfo == &nc->second.info)
            o->m_pObjectInfo = nc->second.original;
        NoCameras.erase(nc);
    }
    if (DrawDistances.erase(o))
        mc_samp_draw_distance_objects = (int)DrawDistances.size();
    // arahan skrip DELETE_OBJECT
    CWorld::Remove(o);
    CWorld::RemoveReferencesToDeletedObject(o);
    delete o;
    Handles[id] = -1;
}

CObject *object_entity(uint16_t id)
{
    return object_of(id);
}

void object_draw_distance(uint16_t id, float distance)
{
    CObject *o = object_of(id);
    if (!o || !(distance > 0.0f))
        return;
    DrawDistances[o] = distance;
    mc_samp_draw_distance_objects = (int)DrawDistances.size();
}

void object_no_camera_collision(uint16_t id)
{
    CObject *o = object_of(id);
    if (!o || !o->m_pObjectInfo)
        return;
    NoCamera &n = NoCameras[id];
    if (o->m_pObjectInfo != &n.info)
    {
        n.original = o->m_pObjectInfo;
        n.info = *o->m_pObjectInfo;  // jisim, anjal, uproot, kesan pecah kekal sama
    }
    n.info.m_CamAvoidThis = CAMERA_DISALLOW_COLLISION;
    o->m_pObjectInfo = &n.info;
}

// Pintu #46 (hujung CGame::Process): GTA set semula m_pObjectInfo (CObjectData::SetObjectData) = salinan dipasang semula
void objects_after_process()
{
    for (auto &it : NoCameras)
    {
        CObject *o = object_of(it.first);
        if (o && o->m_pObjectInfo && o->m_pObjectInfo != &it.second.info)
        {
            it.second.original = o->m_pObjectInfo;
            it.second.info = *o->m_pObjectInfo;
            it.second.info.m_CamAvoidThis = CAMERA_DISALLOW_COLLISION;
            o->m_pObjectInfo = &it.second.info;
        }
    }
    for (auto &it : OwnRotations)
    {
        CObject *o = object_of(it.first);
        if (!o || !o->m_pAttachToEntity)
            continue;
        const CVector at = o->GetMatrix().GetTranslate();  // GTA dah letak ikut induk (CWorld::ProcessAttachedEntities)
        it.second.pos[0] = at.x;
        it.second.pos[1] = at.y;
        it.second.pos[2] = at.z;
        set_matrix(o, it.second);
    }
}

void object_own_rotation(uint16_t id, const ObjectPose &pose)
{
    if (object_of(id))
        OwnRotations[id] = pose;
}

uint16_t object_id_of(const CEntity *e)
{
    init();
    if (!e || !e->GetIsTypeObject())
        return 0xFFFF;
    const int32 handle = CPools::GetObjectPool().GetIndex((CObject *)e);
    for (int i = 0; i < Slots; i++)
        if (Handles[i] == handle)
            return (uint16_t)i;
    return 0xFFFF;
}

// S12b: arahan skrip ATTACH_OBJECT_TO_CAR / ATTACH_OBJECT_TO_OBJECT / ATTACH_OBJECT_TO_CHAR (script9.cpp):
// CPhysical::AttachEntityToEntity(sasaran, offset, darjah x PI / 180). CWorld::ProcessAttachedEntities letak objek
// setiap frame; sasaran dibuang = GTA kosongkan m_pAttachToEntity (rujukan berdaftar), teras lekat semula bila ada.
bool object_attach(uint16_t id, int kind, uint16_t target, bool local_player, const float offset[3], const float rot[3])
{
    CObject *o = object_of(id);
    if (!o)
        return false;
    CEntity *to = NULL;
    if (kind == AttachVehicle)
        to = vehicle_of(target);
    else if (kind == AttachObject && target != id)
        to = object_of(target);
    else if (kind == AttachPlayer)
        to = local_player ? (CEntity *)FindPlayerPed(-1) : (CEntity *)remote_ped_of(target);
    if (!to)
        return false;
    if (o->m_pAttachToEntity == to)
        return true;
    const float k = 3.14159265f / 180.0f;
    o->AttachEntityToEntity(to, CVector(offset[0], offset[1], offset[2]), CVector(rot[0] * k, rot[1] * k, rot[2] * k));
    return true;
}

// S12d: tekstur bahan dicari sekali (bila server tetapkan), dipakai setiap kali objek dilukis (material_gta.cpp)
void object_material(uint16_t id, int index, int32_t model, const char *txd, const char *texture, uint32_t color)
{
    CObject *o = object_of(id);
    if (!o)
        return;
    // SA-MP PC: model 0 = telus (nama tekstur diabaikan), -1 = tekstur asal kekal, warna sahaja; client lama UJI42:
    // "none" / kosong pun kekal
    if (model == 0)
    {
        materials_set(o, index, blank_texture(), color);
        return;
    }
    const bool keep = model < 0 || !texture || !texture[0] || !strcasecmp(texture, "none");
    const char *from = "";
    RwTexture *t = keep ? NULL : find_texture(model, txd ? txd : "", texture, &from);
    static unsigned logs;
    if (!keep && ++logs <= 40)
    {
        if (t)
            mc_samp_log("object %u material %d: texture \"%s\" (txd \"%s\", model %d) from texture database %s",
                        (unsigned)id, index, texture, txd, (int)model, from);
        else
            mc_samp_log("object %u material %d: texture \"%s\" (txd \"%s\") not in the phone texture databases, "
                        "original texture kept",
                        (unsigned)id, index, texture, txd);
    }
    materials_set(o, index, t, color);
}

// S12e teks bahan: tekstur teks sama dah ada (cache material_gta.cpp) = pasang terus, teras tak perlu lukis
bool object_material_text_reuse(uint16_t id, int index, uint64_t key)
{
    CObject *o = object_of(id);
    RwTexture *t = o ? text_texture_find(key) : NULL;
    if (!t)
        return false;
    materials_set(o, index, t, 0);
    return true;
}

// S12e: gambar teks dari teras jadi tekstur bahan index (warna bahan 0 = asal, macam client lama SetMaterialText)
bool object_material_image(uint16_t id, int index, uint64_t key, int width, int height, const uint8_t *rgba)
{
    CObject *o = object_of(id);
    if (!o)
        return false;
    RwTexture *t = text_texture_create(key, width, height, rgba);
    if (!t)
        return false;
    materials_set(o, index, t, 0);
    return true;
}

void object_place(uint16_t id, const ObjectPose &pose, bool moving)
{
    CObject *o = object_of(id);
    if (!o)
        return;
    // laju GTA = meter setiap 1/50 s (client lama: m/s x 0.02); pemain berdiri atas objek bergerak dibawa sekali
    o->SetMoveSpeed(pose.speed[0] * 0.02f, pose.speed[1] * 0.02f, pose.speed[2] * 0.02f);
    if (moving)
    {
        // setiap frame semasa MoveObject: sektor dunia dikemas kini macam fizik GTA (CPhysical::RemoveAndAdd)
        set_matrix(o, pose);
        o->RemoveAndAdd();
        return;
    }
    // SET_OBJECT_ROTATION / Teleport: keluar dunia, matriks baru, masuk semula
    CWorld::Remove(o);
    set_matrix(o, pose);
    CWorld::Add(o);
}
}  // namespace game
}  // namespace mcsamp

// S12f pintu #47 (CRenderer::SetupEntityVisibility) + #48 (CVisibilityPlugins::RenderEntity), baris pertama lewat
// MC_SAMP_DRAW_DISTANCE: objek server dengan jarak lukis = jarak model ditukar sementara (client lama UJI42
// McObjDDSwap), dipulihkan bila fungsi habis. Laluan pantas: tiada objek berjarak = pintu tak panggil sini.
extern "C" int mc_samp_draw_distance_objects;
int mc_samp_draw_distance_objects;

extern "C" void *mc_samp_draw_distance_begin(void *entity, float *saved)
{
    const CEntity *e = (const CEntity *)entity;
    if (!e || !e->GetIsTypeObject())
        return NULL;
    const auto it = DrawDistances.find(e);
    if (it == DrawDistances.end())
        return NULL;
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(e->GetModelIndex());
    if (!mi)
        return NULL;
    *saved = mi->GetLodDistanceUnscaled();
    mi->SetLodDistance(it->second);
    return mi;
}

extern "C" void mc_samp_draw_distance_end(void *model, float saved)
{
    ((CBaseModelInfo *)model)->SetLodDistance(saved);
}

// Pintu CObject::PreRender. GTA kira kecerahan setiap objek dari permukaan di bawahnya, dan CObject::SetupLighting darab
// cahaya objek dengan nilai tu. Peta server = banyak objek bertindih: setiap satu dapat nilai lain, jadi nampak tompok gelap
// bersegi (client Android lama, video user 29 Okt). Objek server guna kecerahan tempat pemain berdiri: seragam, gelap dalam
// bangunan, cerah di luar. Objek yang dilekat pada ped (payung terjun, barang di tangan) turut sama.
extern "C" void mc_samp_object_light(const void *object, float *light)
{
    if (!mc_samp_active() || !object || !light || ((const CObject *)object)->ObjectCreatedBy != MISSION_OBJECT)
        return;
    const CPlayerPed *me = FindPlayerPed(-1);
    const float ground = me ? me->m_lightingFromCollision : 0.0f;
    *light = std::isfinite(ground) && ground > 0.01f ? std::min(std::max(ground, 0.25f), 0.5f) : 0.27f;
}
