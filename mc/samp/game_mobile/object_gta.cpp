// C++, mc/samp/game_mobile/object_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S12a jambatan objek server (game.h bahagian S12a). Ikut client Android lama (game/object.cpp CObject: create_object
// + put_object_at, InstantRotate = CPlaceable::SetOrientation, MoveTo / Process: matriks + laju ditetapkan setiap
// frame, ~CObject = destroy_object) tetapi GTA dipanggil terus ikut nama macam badan arahan skrip GTA:
// CREATE_OBJECT (script.cpp case 263: SetAlpha 255, CObject::Create, MISSION_OBJECT, SetupBigBuilding untuk model
// LOD, CWorld::Add), SET_OBJECT_COORDINATES (CObject::Teleport), SET_OBJECT_ROTATION (CWorld::Remove, matriks,
// CWorld::Add), DELETE_OBJECT. Bukan macam skrip: tiada jarak tengah jisim ke tapak (SA-MP letak titik asal model
// tepat di kedudukan server) dan tiada ClearSpaceForMissionEntity (kenderaan / pemain server berdekatan tak boleh
// dibuang). Model tak dimuat terus: objek masuk dunia, streaming GTA muat model bila dekat (CStreaming::
// ProcessEntitiesInSectorList) macam client lama; R5 PC tunggu model dimuat (tersentak bila banyak objek).
#include "../core/game.h"

#include "Code/Core/Pools.h"
#include "Code/Core/World.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Objects/CutsceneObject.h"  // kolam objek GTA: CPool<CObject, CCutsceneObject>
#include "Code/Objects/Object.h"

namespace
{
constexpr int Slots = 2000;  // id SA-MP 0..1999 (teras objects.cpp)
int32 Handles[Slots];        // handle kolam objek GTA (CPools::GetObjectPool().GetIndex), -1 = tiada
bool Ready;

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
    return type == MI_TYPE_VEHICLE || type == MI_TYPE_PED ? 2 : 1;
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
    // arahan skrip DELETE_OBJECT
    CWorld::Remove(o);
    CWorld::RemoveReferencesToDeletedObject(o);
    delete o;
    Handles[id] = -1;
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
