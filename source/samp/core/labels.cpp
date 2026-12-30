// C++, source/samp/core/labels.cpp, semua platform (tiada kod GTA)
// S15b label 3D (labels.h). Rujukan (baca sahaja): open.mp NetCode textlabel.hpp, nota PC ghosty2004/sa-engine docs/re
// world-entities.md "3D text labels" + docs/phase3 trace-notes.md (peraturan titik, jarak, LOS, garis luar), client Android
// lama net/textlabelpool.cpp (LOS disimpan 150 ms, jarak -> titik skrin -> LOS supaya ujian garis mahal jarang dibuat).
#include "labels.h"

#include "debug_text.h"
#include "game.h"
#include "gta_text.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "numbers.h"
#include "text.h"

#include "StringCompressor.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>

namespace mcsamp
{
namespace
{
constexpr uint16_t LabelSlots = 2048;  // 1024 label dunia + 1024 label pemain
constexpr int MaxText = 2048;
constexpr uint16_t None = 0xFFFF;
constexpr uint32_t SightMs = 150;
constexpr unsigned MaxLogs = 40;

struct Entry
{
    Label3d label;
    uint32_t sight_at = 0;  // ujian garis pandang terakhir, 0 = belum
    bool in_sight = false;
    bool drawn = false;  // dah masuk log "drawn"
};
std::map<uint16_t, Entry> Labels;
std::vector<LabelSpot> Visible;
unsigned Logs, IgnoreLogs, DrawnLogs;

bool log_ok(unsigned &count, const char *what)
{
    if (count < MaxLogs)
    {
        count++;
        return true;
    }
    if (count == MaxLogs)
    {
        count++;
        mc_samp_log("%s: more than %u messages this session, not logged any more", what, MaxLogs);
    }
    return false;
}

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Teks label dalam log: baris dipisah "|"
std::string log_text(const Label3d &l, size_t max_length)
{
    std::string s = l.text;
    std::replace(s.begin(), s.end(), '\n', '|');
    return utf8_cp1252(s.c_str(), max_length);
}

float distance(const float a[3], const float b[3])
{
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}

// Titik label sekarang. SA-MP PC: lekatan pemain disemak dulu (label pada diri sendiri tak dilukis), lepas tu kenderaan.
bool place(const Label3d &l, const float camera[3], float at[3])
{
    if (l.player != None)
    {
        if (l.player == settings().my_id || !game::remote_head(l.player, at))
            return false;
        for (int i = 0; i < 3; ++i)
            at[i] += l.pos[i];
        at[2] += 0.05f * distance(at, camera);  // naik ikut jarak supaya tak menutup kepala / nametag
        return true;
    }
    if (l.vehicle != None)
        return game::vehicle_point(l.vehicle, l.pos, at);
    std::copy(l.pos, l.pos + 3, at);
    return true;
}

bool in_sight(Entry &e, const float at[3], const float camera[3], uint32_t now)
{
    if (e.sight_at == 0 || now - e.sight_at > SightMs)
    {
        e.in_sight = game::sight_clear(at, camera);
        e.sight_at = now ? now : 1;
    }
    return e.in_sight;
}

// ---- RPC server -> client

void rpc_show(RPCParameters *r)  // 36
{
    READ_RPC(r);
    uint16_t id = None;
    uint8_t los = 0;
    Label3d l;
    static char text[MaxText];
    if (!bs.Read(id) || !bs.Read(l.color) || !bs.Read(l.pos[0]) || !bs.Read(l.pos[1]) || !bs.Read(l.pos[2]) ||
        !bs.Read(l.distance) || !bs.Read(los) || !bs.Read(l.player) || !bs.Read(l.vehicle) || id >= LabelSlots ||
        !world_position(l.pos) || std::isnan(l.distance))
    {
        if (log_ok(IgnoreLogs, "3D text label ignored"))
            mc_samp_log("Create3DTextLabel ignored: label %u (0-2047), short packet or not a number", (unsigned)id);
        return;
    }
    if (!stringCompressor->DecodeString(text, MaxText, &bs))
        text[0] = 0;
    l.los = los != 0;
    l.text = label_text(text);
    const bool replaced = Labels.count(id) != 0;
    Entry &e = Labels[id];
    if (log_ok(Logs, "3D text labels"))
    {
        char where[64] = "";
        if (l.player != None)
            snprintf(where, sizeof(where), " on player %u%s", (unsigned)l.player, l.player == settings().my_id ? " (me)" : "");
        else if (l.vehicle != None)
            snprintf(where, sizeof(where), " on vehicle %u", (unsigned)l.vehicle);
        mc_samp_log("Create3DTextLabel: label %u%s at (%.2f, %.2f, %.2f) color %08X distance %.1f%s: \"%s\"%s", (unsigned)id,
                    where, l.pos[0], l.pos[1], l.pos[2], (unsigned)l.color, l.distance, l.los ? " LOS" : "",
                    log_text(l, 80).c_str(), replaced ? " (replaces the old one)" : "");
    }
    e = Entry();
    e.label = std::move(l);
}

void rpc_hide(RPCParameters *r)  // 58
{
    READ_RPC(r);
    uint16_t id = None;
    if (!bs.Read(id) || Labels.erase(id) == 0)
        return;
    if (log_ok(Logs, "3D text labels"))
        mc_samp_log("Delete3DTextLabel: label %u, %u left", (unsigned)id, (unsigned)Labels.size());
}
}  // namespace

void register_label_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrCreate3DTextLabel, rpc_show);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrUpdate3DTextLabel, rpc_hide);
}

void labels_reset()
{
    if (!Labels.empty())
        mc_samp_log("3D text labels: %u removed (disconnected or server restarting)", (unsigned)Labels.size());
    Visible.clear();
    Labels.clear();
    Logs = IgnoreLogs = DrawnLogs = 0;
}

size_t labels_count()
{
    return Labels.size();
}

const std::vector<LabelSpot> &labels_visible()
{
    Visible.clear();
    const std::vector<Label3d> &debug = debug_texts();
    if (Labels.empty() && debug.empty())
        return Visible;
    game::CameraPose camera;
    game::camera_pose(camera);
    float sw = 0.0f, sh = 0.0f;
    game::screen_size(sw, sh);
    const uint32_t now = now_ms();
    // titik boleh di luar skrin sedikit: teks lebar / berbaris masih nampak sebahagian
    auto on_screen = [&](LabelSpot &s, const float at[3]) {
        return s.distance <= s.label->distance && game::world_to_screen(at, s.x, s.y) && s.x >= -0.5f * sw &&
               s.x <= 1.5f * sw && s.y >= -0.5f * sh && s.y <= sh;
    };
    for (const Label3d &l : debug)
    {
        LabelSpot s = {None, &l, distance(l.pos, camera.pos), 0.0f, 0.0f};
        if (on_screen(s, l.pos))
            Visible.push_back(s);
    }
    for (auto &it : Labels)
    {
        Entry &e = it.second;
        float at[3];
        if (e.label.text.empty() || !place(e.label, camera.pos, at))
            continue;
        LabelSpot s = {it.first, &e.label, distance(at, camera.pos), 0.0f, 0.0f};
        if (!on_screen(s, at))
            continue;
        if (e.label.los && !in_sight(e, at, camera.pos, now))
            continue;
        if (!e.drawn)
        {
            e.drawn = true;
            if (log_ok(DrawnLogs, "3D text label drawn"))
                mc_samp_log("3D text label %u \"%s\" drawn: %.1f m away, screen %.0f, %.0f", (unsigned)it.first,
                            log_text(e.label, 30).c_str(), s.distance, s.x, s.y);
        }
        Visible.push_back(s);
    }
    std::sort(Visible.begin(), Visible.end(), [](const LabelSpot &a, const LabelSpot &b) {
        return a.distance != b.distance ? a.distance > b.distance : a.id < b.id;
    });
    return Visible;
}
}  // namespace mcsamp
