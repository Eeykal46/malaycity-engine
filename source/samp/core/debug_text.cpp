// C++, source/samp/core/debug_text.cpp, semua platform (tiada kod GTA)
// Teks, warna dan jarak ikut client PC 0.3.7 (dashr9230/sa-mp IDirect3DDevice9Hook.cpp; nota sa-engine phase3
// featb-notes.md "/dl", feata-notes.md "/ctd").
#include "debug_text.h"

#include "camera_target.h"
#include "game.h"
#include "network.h"
#include "spectate.h"
#include "vehicles.h"

#include <cmath>
#include <cstdio>

namespace mcsamp
{
namespace
{
constexpr float VehicleRange = 20.0f;
constexpr float AlwaysDrawn = 1000.0f;  // m: jarak dah ditapis di sini
constexpr uint32_t VehicleColor = 0x358BD4FF, TargetColor = 0xD47B75FF, AxisColor = 0xCC9999FF;
constexpr int ModelCount = 212, PreloadedModels = 80;

bool VehiclesOn, TargetsOn;
std::vector<Label3d> Texts;
std::vector<DebugLine> Lines;

void add(const char *text, uint32_t color, const float pos[3])
{
    Label3d l;
    l.text = text;
    l.color = color;
    l.distance = AlwaysDrawn;
    for (int i = 0; i < 3; ++i)
        l.pos[i] = pos[i];
    Texts.push_back(std::move(l));
}

// PC muat awal 80 model yang paling banyak dipakai server (kiraan setiap model dalam InitGame)
bool preloaded(int32_t model)
{
    const uint8_t *used = settings().vehicle_models;
    const int m = model - 400;
    if (m < 0 || m >= ModelCount || !used[m])
        return false;
    int before = 0;
    for (int i = 0; i < ModelCount; ++i)
        before += used[i] > used[m] || (used[i] == used[m] && i < m);
    return before < PreloadedModels;
}

void vehicles()
{
    float me[3];
    if (spectating())
    {
        game::CameraPose camera;
        game::camera_pose(camera);
        for (int i = 0; i < 3; ++i)
            me[i] = camera.pos[i];
    }
    else if (!game::ped_position(me))
        return;
    for (int i = 1; i < MaxVehicles; ++i)
    {
        const uint16_t id = (uint16_t)i;
        game::VehicleInfo v;
        if (!vehicle_created(id) || !game::vehicle_info(id, v))
            continue;
        const float d[3] = {v.pos[0] - me[0], v.pos[1] - me[1], v.pos[2] - me[2]};
        const float away = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (!(away <= VehicleRange))
            continue;
        float in[3];
        vehicle_stream_position(id, in);
        char text[320];
        snprintf(text, sizeof(text),
                 "[id: %d, type: %d subtype: %d Health: %.1f preloaded: %u]\nDistance: %.2fm\nPassengerSeats: %u\n"
                 "cPos: %.3f,%.3f,%.3f\nsPos: %.3f,%.3f,%.3f",
                 i, (int)vehicle_model(id), v.subtype, v.health, preloaded(vehicle_model(id)) ? 1u : 0u, away, v.passenger_seats,
                 v.pos[0], v.pos[1], v.pos[2], in[0], in[1], in[2]);
        add(text, VehicleColor, v.pos);
    }
}

void targets()
{
    static const char *const Names[] = {"OBJECT", "VEHICLE", "PLAYER", "ACTOR"};
    static const game::CameraBody Kinds[] = {game::CameraBody::Object, game::CameraBody::Vehicle, game::CameraBody::Player,
                                             game::CameraBody::Actor};
    uint16_t ids[4];
    camera_target_ids(ids);
    for (int k = 0; k < 4; ++k)
    {
        game::ObjectPose pose;
        if (ids[k] == 0xFFFF || !game::camera_body_pose(Kinds[k], ids[k], pose))
            continue;
        char text[64];
        snprintf(text, sizeof(text), "CAMERA_TARGET_TYPE_%s: ID(%u)", Names[k], (unsigned)ids[k]);
        add(text, TargetColor, pose.pos);
        for (const float *axis : {pose.right, pose.forward, pose.up})
        {
            DebugLine l;
            l.color = AxisColor;
            for (int i = 0; i < 3; ++i)
            {
                l.from[i] = pose.pos[i] - axis[i];
                l.to[i] = pose.pos[i] + axis[i];
            }
            Lines.push_back(l);
        }
    }
}
}  // namespace

bool debug_vehicles_toggle()
{
    return VehiclesOn = !VehiclesOn;
}

bool debug_targets_toggle()
{
    return TargetsOn = !TargetsOn;
}

const std::vector<Label3d> &debug_texts()
{
    Texts.clear();
    Lines.clear();
    if (VehiclesOn)
        vehicles();
    if (TargetsOn)
        targets();
    return Texts;
}

const std::vector<DebugLine> &debug_lines()
{
    return Lines;
}
}  // namespace mcsamp
