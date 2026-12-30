// C++, source/samp/core/surfing.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S8c surfing kenderaan (surfing.h). Ditulis semula dari client Android lama (net/localplayer.cpp ProcessSurfing +
// UpdateSurfing, MC_SurfEntity: id disimpan dan dicari semula setiap frame, kekunci tak dipadam) dan client SA-MP
// 0.3.DL R5 (CLocalPlayer::ProcessSurfing: kenderaan ada pemandu atau gerabak 569 / 570; ApplySurfingPhysics; ScrSetPlayer
// Position / ScrSetPlayerPositionFindZ / buang kenderaan = ClearSurfingState) tanpa kod GTA. Format disemak dengan open.mp
// (Server/Source/player_pool.hpp PlayerFootSyncHandler: kenderaan mesti wujud, offset < 50 m).
// S12b objek: objek server yang bergerak / dilekat ke kenderaan (client lama MC_SurfEntity + AttachedToMovingEntity),
// id sync = 2000 + id objek; objek berhenti = surfing henti.
#include "surfing.h"

#include "game.h"
#include "mc_samp.h"
#include "objects.h"

#include <cmath>

namespace mcsamp
{
namespace
{
constexpr uint16_t KeyJump = 32;           // ONFOOT kekunci lompat (jambatan: task lompat aktif)
constexpr float MaxDistance = 30.0f;       // client lama: kenderaan dalam 30 m dari ped
constexpr float MaxOffset = 50.0f;         // open.mp buang surfing bila offset >= 50 m
constexpr int32_t CarriageModels[] = {569, 570};  // gerabak keretapi: tiada pemandu tapi boleh ditumpang (R5)
constexpr unsigned LogLimit = 40;          // log mula / henti: 40 baris pertama, lepas tu setiap ke-50
constexpr uint16_t ObjectBase = 2000;      // S12b: id surf objek = MAX_VEHICLES + id objek (0.3.7, open.mp)

struct Surf
{
    bool active = false;
    bool held = false;     // frame ni dikunci (kayu bedik dilepas): surf_after_physics letak semula
    uint16_t vehicle = 0;  // id surf sync: kenderaan 1..1999, objek ObjectBase + id
    int32_t model = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
Surf S;
unsigned Logs;

// Benda yang dipijak pada hujung frame lepas, bergerak atau tidak. Bila ia mula bergerak, offset dari sini dipakai: masa teras
// melihatnya, benda tu sudah bergerak satu frame dan ped belum
struct Step
{
    uint16_t surface = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
Step Last;

bool log_ok()
{
    ++Logs;
    return Logs <= LogLimit || Logs % 50 == 0;
}

bool carriage(int32_t model)
{
    for (int32_t m : CarriageModels)
        if (m == model)
            return true;
    return false;
}

bool offset_ok(float x, float y, float z)
{
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(z) && x * x + y * y + z * z < MaxOffset * MaxOffset;
}
}  // namespace

void surf_local_reset(const char *why)
{
    if (S.active && log_ok())
        mc_samp_log("surfing: stopped on %s %u (%s)", S.vehicle >= ObjectBase ? "object" : "vehicle",
                    (unsigned)(S.vehicle >= ObjectBase ? S.vehicle - ObjectBase : S.vehicle), why);
    S = Surf();
}

uint16_t surf_local_surface()
{
    return S.active ? S.vehicle : 0;
}

void surf_vehicle_destroyed(uint16_t id)
{
    if (S.active && S.vehicle == id)
        surf_local_reset("vehicle removed");
}

void surf_object_destroyed(uint16_t id)
{
    if (S.active && S.vehicle == (uint16_t)(ObjectBase + id))
        surf_local_reset("object removed");
}

bool surf_local_lock(const OnFoot &d)
{
    S.held = false;
    if (!S.active || (d.keys & KeyJump))
        return false;
    if (S.vehicle >= ObjectBase && !object_surfable((uint16_t)(S.vehicle - ObjectBase)))
    {
        surf_local_reset("object stopped moving");  // client lama: objek diam = berdiri biasa
        return false;
    }
    if (d.lr || d.ud)
    {
        // berjalan atas kenderaan: offset ikut kedudukan baru (client lama UpdateSurfing, kekunci tak dipadam)
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!game::local_surf_offset(S.vehicle, x, y, z) || !offset_ok(x, y, z))
        {
            surf_local_reset("vehicle gone");
            return false;
        }
        S.x = x;
        S.y = y;
        S.z = z;
        return false;
    }
    if (!game::local_surf_lock(S.vehicle, S.x, S.y, S.z))
    {
        surf_local_reset("vehicle gone or vehicle task");
        return false;
    }
    S.held = true;
    return true;
}

void surf_after_physics()
{
    if (S.active && S.held)
    {
        game::local_surf_lock(S.vehicle, S.x, S.y, S.z);
        return;
    }
    uint16_t surface = S.active ? S.vehicle : 0;
    game::SurfProbe p;
    if (!surface && game::local_surf_probe(p) && p.standing)
        surface = p.vehicle ? p.vehicle : p.object < ObjectBase ? (uint16_t)(ObjectBase + p.object) : 0;
    Step step;
    if (surface && game::local_surf_offset(surface, step.x, step.y, step.z) && offset_ok(step.x, step.y, step.z))
        step.surface = surface;
    Last = step;
    if (S.active && step.surface)  // berjalan atas benda yang bergerak
    {
        S.x = step.x;
        S.y = step.y;
        S.z = step.z;
    }
}

void surf_local_fill(OnFoot &d)
{
    const bool jump = (d.keys & KeyJump) != 0;
    game::SurfProbe p;
    uint16_t found = 0;
    const bool probed = !jump && game::local_surf_probe(p);
    if (probed && p.vehicle != 0 && (p.has_driver || carriage(p.model)) && p.distance < MaxDistance)
        found = p.vehicle;
    else if (probed && p.vehicle == 0 && p.object < ObjectBase && object_surfable(p.object))
        found = (uint16_t)(ObjectBase + p.object);  // S12b: objek bergerak di bawah ped
    if (found != S.vehicle && !p.standing)
        found = 0;  // masih di udara: dikunci sekarang = tergantung di atas bumbung
    if (!found)
    {
        if (S.active)
            surf_local_reset(jump ? "jump" : "no driven vehicle or moving object under the player");
    }
    else if (!S.active || found != S.vehicle)
    {
        // kenderaan baru di bawah: offset dikira sekali (kenderaan sama = offset dikekal, dikemas kini oleh kunci)
        float x = Last.x, y = Last.y, z = Last.z;
        if (Last.surface == found || (game::local_surf_offset(found, x, y, z) && offset_ok(x, y, z)))
        {
            S.active = true;
            S.held = !d.lr && !d.ud;
            S.vehicle = found;
            S.model = p.model;
            S.x = x;
            S.y = y;
            S.z = z;
            if (log_ok() && found >= ObjectBase)
                mc_samp_log("surfing: on object %u (moving), offset (%.2f, %.2f, %.2f) in on-foot sync (id %u)",
                            (unsigned)(found - ObjectBase), x, y, z, (unsigned)found);
            else if (log_ok())
                mc_samp_log("surfing: on vehicle %u (model %d, %s), offset (%.2f, %.2f, %.2f) in on-foot sync",
                            (unsigned)found, (int)p.model, p.has_driver ? "has a driver" : "train carriage", x, y, z);
        }
    }
    if (S.active)
    {
        d.surf_id = S.vehicle;
        d.sx = S.x;
        d.sy = S.y;
        d.sz = S.z;
    }
    else
    {
        d.surf_id = 0;
        d.sx = d.sy = d.sz = 0.0f;
    }
}
}  // namespace mcsamp
