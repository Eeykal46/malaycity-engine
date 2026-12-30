// C++, source/samp/core/camera_target.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S16c sasaran kamera (camera_target.h), ikut client SA-MP PC 0.3.7. Setiap lebih 100 ms, garis dari 1 m di depan kamera
// sampai 70 m dipotong dulu oleh benda pertama yang menghalang, kemudian yang paling dekat dengan pangkal garis dipilih:
// - objek: dalam 40 m, garis setebal 0.25 m menyentuh kolisi modelnya (tiada kolisi = sfera sempadan); dihalang bangunan;
// - kenderaan (bukan yang kita naiki): dalam 40 m dari kamera, sfera sempadan; dihalang bangunan + objek;
// - pemain, aktor (S18a): dalam 20 m, sfera sempadan x 1.5; dihalang bangunan + objek + kenderaan.
// RPC 168 hanya dihantar bila salah satu id berubah. Server yang matikan (170 0) = ingatan dikosongkan.
#include "camera_target.h"

#include "actors.h"
#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "objects.h"
#include "remote_players.h"
#include "vehicles.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace mcsamp
{
namespace
{
constexpr uint16_t None = 0xFFFF;
constexpr uint32_t Interval = 100;  // ms, mesti lebih (PC)
constexpr float RayLength = 70.0f, ObjectRange = 40.0f, VehicleRange = 40.0f, PedRange = 20.0f;
constexpr float RayThickness = 0.25f, PedScale = 1.5f;
constexpr int32_t RemovedBuilding = 19300;  // objek kosong pengganti RemoveBuilding
constexpr unsigned MaxLogs = 60;

int RpcEnable = 170, RpcTarget = 168;  // tiada nama dalam SAMPRPC.h

struct Targets
{
    uint16_t object = None, vehicle = None, player = None, actor = None;
    bool operator==(const Targets &o) const
    {
        return object == o.object && vehicle == o.vehicle && player == o.player && actor == o.actor;
    }
};

bool Enabled;
Targets Sent;
uint32_t LastTime;
unsigned Logs;

float distance(const float a[3], const float b[3])
{
    const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return std::sqrt(x * x + y * y + z * z);
}

bool bounds_hit(const float from[3], const float to[3], const game::BodyBounds &b, float scale)
{
    return b.visible && camera_target_hit(from, to, b.centre, camera_target_radius(b.radius) * scale);
}

uint16_t find_object(const float start[3], const float end[3])
{
    uint16_t best = None;
    float nearest = ObjectRange;
    for (int i = 0; i < ObjectIds; ++i)
    {
        const uint16_t id = (uint16_t)i;
        ObjectState s;
        game::BodyBounds b;
        if (!object_state(id, s) || !s.created || s.model == RemovedBuilding ||
            !game::camera_body(game::CameraBody::Object, id, b))
            continue;
        const float d = distance(b.pos, start);
        if (d >= nearest)
            continue;
        const int cast = game::object_line_cast(id, start, end, RayThickness);
        if (cast > 0 || (cast < 0 && bounds_hit(start, end, b, 1.0f)))
        {
            nearest = d;
            best = id;
        }
    }
    return best;
}

uint16_t find_vehicle(const game::CameraRay &ray, const float start[3], const float end[3])
{
    uint16_t best = None;
    float nearest = 100000.0f;
    game::LocalVehicle own;
    const uint16_t mine = game::local_vehicle(own) && own.in_vehicle ? own.id : NoVehicle;
    for (int i = 1; i < MaxVehicles; ++i)
    {
        const uint16_t id = (uint16_t)i;
        game::BodyBounds b;
        if (id == mine || !vehicle_created(id) || !game::camera_body(game::CameraBody::Vehicle, id, b) ||
            distance(b.pos, ray.pos) >= VehicleRange || !bounds_hit(start, end, b, 1.0f))
            continue;
        const float d = distance(b.pos, start);
        if (d < nearest)
        {
            nearest = d;
            best = id;
        }
    }
    return best;
}

uint16_t find_ped(game::CameraBody kind, int ids, bool (*there)(uint16_t), const game::CameraRay &ray, const float start[3],
                  const float end[3])
{
    uint16_t best = None;
    float nearest = 100000.0f;
    for (int i = 0; i < ids; ++i)
    {
        const uint16_t id = (uint16_t)i;
        game::BodyBounds b;
        if (!there(id) || !game::camera_body(kind, id, b) || distance(b.pos, ray.pos) >= PedRange ||
            !bounds_hit(start, end, b, PedScale))
            continue;
        const float d = distance(b.pos, start);
        if (d < nearest)
        {
            nearest = d;
            best = id;
        }
    }
    return best;
}

bool find(Targets &t)
{
    game::CameraRay ray;
    if (!game::camera_ray(ray))
        return false;
    float start[3], far_end[3], end[3];
    for (int i = 0; i < 3; ++i)
    {
        start[i] = ray.source[i] + ray.front[i];
        far_end[i] = ray.source[i] + ray.front[i] * RayLength;
        if (!std::isfinite(start[i]) || !std::isfinite(far_end[i]))
            return false;
    }
    game::line_end(start, far_end, false, false, end);
    t.object = find_object(start, end);
    game::line_end(start, far_end, false, true, end);
    t.vehicle = find_vehicle(ray, start, end);
    game::line_end(start, far_end, true, true, end);
    t.player = find_ped(game::CameraBody::Player, MaxPlayers, remote_streamed, ray, start, end);
    t.actor = find_ped(game::CameraBody::Actor, ActorIds, actor_created, ray, start, end);
    return true;
}

void rpc_enable(RPCParameters *r)  // 170: bit
{
    READ_RPC(r);
    bool on = false;
    if (!bs.Read(on))
        return;
    if (on != Enabled)
        mc_samp_log("camera target reports: %s (EnablePlayerCameraTarget)", on ? "on" : "off");
    Enabled = on;
}

int shown(uint16_t id)
{
    return id == None ? -1 : (int)id;
}
}  // namespace

float camera_target_radius(float bound)
{
    return bound < 0.5f ? 0.75f : bound < 1.0f ? bound * 1.5f : bound;
}

bool camera_target_hit(const float from[3], const float to[3], const float centre[3], float radius)
{
    float along = 0.0f, length = 0.0f, d[3], c[3];
    for (int i = 0; i < 3; ++i)
    {
        d[i] = to[i] - from[i];
        c[i] = centre[i] - from[i];
        along += c[i] * d[i];
        length += d[i] * d[i];
    }
    const float t = length > 0.0f ? std::fmin(std::fmax(along / length, 0.0f), 1.0f) : 0.0f;
    float away = 0.0f;
    for (int i = 0; i < 3; ++i)
        away += (c[i] - d[i] * t) * (c[i] - d[i] * t);
    return away <= radius * radius;
}

void register_camera_target_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RpcEnable, rpc_enable);
}

void camera_target_process(uint32_t now)
{
    if (!Enabled)
    {
        Sent = Targets();
        return;
    }
    if (now - LastTime <= Interval)
        return;
    LastTime = now;
    Targets t;
    if (!find(t) || t == Sent)
        return;
    Sent = t;
    RakNet::BitStream bs;
    bs.Write(t.object);
    bs.Write(t.vehicle);
    bs.Write(t.player);
    bs.Write(t.actor);
    send_rpc(&RpcTarget, bs, RELIABLE_ORDERED);
    if (++Logs > MaxLogs && Logs % 100 != 0)
        return;
    char name[64] = "none";
    if (t.player != None)
        remote_name(t.player, name, sizeof(name));
    char actor[24] = "";
    if (t.actor != None)
        snprintf(actor, sizeof(actor), ", actor %u", (unsigned)t.actor);
    mc_samp_log("camera target: object %d, vehicle %d, player %s%s, RPC 168 sent", shown(t.object), shown(t.vehicle), name,
                actor);
}

void camera_target_ids(uint16_t ids[4])
{
    ids[0] = Sent.object;
    ids[1] = Sent.vehicle;
    ids[2] = Sent.player;
    ids[3] = Sent.actor;
}

void camera_target_reset()
{
    Enabled = false;
    Sent = Targets();
    LastTime = 0;
    Logs = 0;
}
}  // namespace mcsamp
