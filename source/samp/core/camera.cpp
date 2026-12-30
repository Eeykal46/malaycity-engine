// C++, source/samp/core/camera.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S16a gerakan kamera (camera.h). Format disemak dengan open.mp (Shared/NetCode/core.hpp PlayerInterpolateCamera +
// PlayerAttachCameraToObject), tingkah laku ikut client SA-MP PC 0.3.7:
// - 82 kedudukan: gerakan skrip GTA dikosongkan dulu, kemudian kamera bergerak dari -> ke dan kekal di hujung; pandangan:
//   titik pandang bergerak dari -> ke, tanpa kosongkan gerakan kedudukan (skrip hantar kedudukan dulu). Masa 0 = diabaikan.
//   Bait potong (CAMERA_CUT / CAMERA_MOVE) tak mengubah apa-apa dalam 0.3.7: gerakan sentiasa licin di hujung.
// - 81: setiap frame kamera digerakkan ke kedudukan objek (juga objek yang bergerak / dilekat). Arah pandang tetap ikut
//   pemain. Tamat bila fungsi kamera lain dipanggil atau spawn; objek dibuang = kamera tinggal di tempat terakhir.
#include "camera.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "numbers.h"
#include "objects.h"
#include "spectate.h"

namespace mcsamp
{
namespace
{
constexpr uint16_t NoObject = 0xFFFF;
constexpr uint32_t FollowTime = 100;  // ms: PC gerakkan kamera pos -> pos selama 100 ms setiap frame
constexpr unsigned MaxLogs = 60;      // skrip kamera sinematik hantar berpuluh gerakan

uint16_t Followed = NoObject;
unsigned MoveLogs;

bool log_ok()
{
    if (++MoveLogs == MaxLogs + 1)
        mc_samp_log("camera moves: more than %u, not logged from now on", MaxLogs);
    return MoveLogs <= MaxLogs;
}

bool read3(RakNet::BitStream &bs, float v[3])
{
    return bs.Read(v[0]) && bs.Read(v[1]) && bs.Read(v[2]);
}

void rpc_interpolate(RPCParameters *r)  // 82: bit (1 kedudukan, 0 pandangan), vec3 dari, vec3 ke, i32 ms, u8 potong
{
    READ_RPC(r);
    bool position = false;
    float from[3], to[3];
    int32_t ms = 0;
    if (!bs.Read(position) || !read3(bs, from) || !read3(bs, to) || !bs.Read(ms))
        return;
    const char *const what = position ? "InterpolateCameraPos" : "InterpolateCameraLookAt";
    if (ms <= 0 || !world_position(from) || !world_position(to))
    {
        if (log_ok())
            mc_samp_log("%s ignored: %s", what, ms <= 0 ? "time 0" : "position is not a number");
        return;
    }
    if (position)
        game::camera_move(from, to, (uint32_t)ms);
    else
        game::camera_track(from, to, (uint32_t)ms);
    spectate_view_taken();
    if (log_ok())
        mc_samp_log("%s: (%.1f, %.1f, %.1f) -> (%.1f, %.1f, %.1f) in %d ms", what, from[0], from[1], from[2], to[0], to[1],
                    to[2], (int)ms);
}

void rpc_attach_to_object(RPCParameters *r)  // 81: u16 objek
{
    READ_RPC(r);
    uint16_t id = NoObject;
    ObjectState s;
    if (!bs.Read(id))
        return;
    const bool known = object_state(id, s);
    if (known)
    {
        Followed = id;
        spectate_view_attached();
    }
    if (log_ok())
        mc_samp_log("AttachCameraToObject %u%s", (unsigned)id, known ? "" : ": no such object, ignored");
}
}  // namespace

void register_camera_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrInterpolateCamera, rpc_interpolate);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrAttachCameraToObject, rpc_attach_to_object);
}

void camera_detach(const char *why)
{
    if (Followed == NoObject)
        return;
    mc_samp_log("camera no longer follows object %u: %s", (unsigned)Followed, why);
    Followed = NoObject;
}

void camera_follow()
{
    game::ObjectPose pose;
    if (Followed == NoObject || state() != State::Connected || !game::object_pose(Followed, pose) ||
        !world_position(pose.pos))
        return;
    game::camera_move(pose.pos, pose.pos, FollowTime);
}

void camera_reset()
{
    Followed = NoObject;
    MoveLogs = 0;
}
}  // namespace mcsamp
