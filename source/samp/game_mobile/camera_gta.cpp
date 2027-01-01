// C++, source/samp/game_mobile/camera_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S16a + S16c jambatan kamera (game.h; teras camera.cpp + camera_target.cpp):
// - gerakan skrip GTA macam arahan yang SA-MP PC panggil: 0925 CAMERA_RESET_NEW_SCRIPTABLES, 0930 CAMERA_PERSIST_POS,
//   0936 CAMERA_SET_VECTOR_MOVE, 092F CAMERA_PERSIST_TRACK, 0920 CAMERA_SET_VECTOR_TRACK;
// - ujian garis pandang untuk sasaran kamera: potongan garis (CWorld::ProcessLineOfSight), sfera sempadan entiti dan
//   kolisi model objek (CCollision::SphereCastVsEntity, ujian kamera GTA sendiri).
#include "../core/game.h"
#include "remote_gta.h"

#include "Code/Collision/ColModel.h"
#include "Code/Collision/ColPoint.h"
#include "Code/Collision/Collision.h"
#include "Code/Core/Camera.h"
#include "Code/Core/World.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Objects/Object.h"
#include "Code/Peds/Ped.h"
#include "Code/Vehicles/Vehicle.h"

// Collision.cpp: senarai kerja SphereCastVsEntity (CameraConeCastVsWorldCollision tunjuk ke tatasusunan sendiri setiap
// kali), tiada dalam Collision.h
extern CColCacheEntry *gpColCache;
extern int32 gNumColCacheEntries;

namespace
{
// ms. CCamera simpan masa sebagai float: lebih 4.6 jam selepas game dibuka, 1 ms boleh hilang dalam pembundaran dan
// gerakan jadi 0 / 0
constexpr uint32_t ShortestMove = 16;

float move_time(uint32_t ms)
{
    return (float)(ms < ShortestMove ? ShortestMove : ms);
}

CVector vec(const float v[3])
{
    return CVector(v[0], v[1], v[2]);
}

void copy(float out[3], const CVector &v)
{
    out[0] = v.x;
    out[1] = v.y;
    out[2] = v.z;
}
}  // namespace

namespace mcsamp
{
namespace game
{
void camera_move(const float from[3], const float to[3], uint32_t ms)
{
    CVector a = vec(from), b = vec(to);
    camera_ordered();
    TheCamera.InitialiseScriptableComponents();
    TheCamera.PersistPosition(true);
    TheCamera.VectorMoveLinear(&b, &a, move_time(ms), true);
}

void camera_track(const float from[3], const float to[3], uint32_t ms)
{
    CVector a = vec(from), b = vec(to);
    camera_ordered();
    TheCamera.PersistLookAt(true);
    TheCamera.VectorTrackLinear(&b, &a, move_time(ms), true);
}

bool camera_ray(CameraRay &r)
{
    const CCam &c = TheCamera.Cams[TheCamera.ActiveCam];
    copy(r.source, c.Source);
    copy(r.front, c.Front);
    copy(r.pos, TheCamera.GetPosition());
    return true;
}

void line_end(const float from[3], const float to[3], bool vehicles, bool objects, float end[3])
{
    CColPoint point;
    CEntity *hit = NULL;
    const bool blocked = CWorld::ProcessLineOfSight(vec(from), vec(to), point, hit, true, vehicles, false, objects, false,
                                                    false, false, false);
    copy(end, blocked ? point.GetPosition() : vec(to));
}

static CEntity *body_entity(CameraBody kind, uint16_t id)
{
    if (kind == CameraBody::Object)
        return object_entity(id);
    if (kind == CameraBody::Vehicle)
        return vehicle_of(id);
    if (kind == CameraBody::Actor)
        return actor_ped_of(id);
    return remote_ped_of(id);
}

bool camera_body_pose(CameraBody kind, uint16_t id, ObjectPose &pose)
{
    CEntity *e = body_entity(kind, id);
    if (!e)
        return false;
    CMatrix &m = e->GetMatrix();
    copy(pose.pos, m.GetTranslate());
    copy(pose.right, m.GetRight());
    copy(pose.forward, m.GetForward());
    copy(pose.up, m.GetUp());
    copy(pose.speed, CVector(0.0f, 0.0f, 0.0f));
    return true;
}

bool camera_body(CameraBody kind, uint16_t id, BodyBounds &b)
{
    CEntity *e = body_entity(kind, id);
    if (!e || !e->GetRwObject() || !CModelInfo::GetModelInfo(e->GetModelIndex())->HasColModel())
        return false;
    const CVector centre = e->GetBoundCentre();
    copy(b.pos, e->GetPosition());
    copy(b.centre, centre);
    b.radius = e->GetBoundRadius();
    b.visible = TheCamera.IsSphereVisible(centre, b.radius);
    return true;
}

int object_line_cast(uint16_t id, const float from[3], const float to[3], float radius)
{
    CObject *o = object_entity(id);
    if (!o || !o->GetUsesCollision() || !o->GetColModel().GetCollisionData())
        return -1;
    CColSphere a, b;
    a.Set(radius, vec(from), 0, 0, 255);
    b.Set(radius, vec(to), 0, 0, 255);
    CColCacheEntry entries[NUM_COL_CACHE_ENTRIES];
    CColCacheEntry *const old = gpColCache;
    gpColCache = entries;
    gNumColCacheEntries = 0;
    const bool hit = CCollision::SphereCastVsEntity(&a, &b, o);
    gpColCache = old;
    gNumColCacheEntries = 0;
    return hit ? 1 : 0;
}
}  // namespace game
}  // namespace mcsamp
