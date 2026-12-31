// C++, source/samp/core/object_edit.cpp, semua platform.
// S13 pilih + edit objek (object_edit.h). Rujukan (baca sahaja):
// - open.mp NetCode object.hpp (PlayerBeginObjectSelect 27, OnPlayerSelectObject 27, PlayerCancelObjectEdit 28,
//   PlayerBeginObjectEdit 117, OnPlayerEditObject 117, PlayerBeginAttachedObjectEdit 116, OnPlayerEditAttachedObject
//   116) + Server Components/Objects objects_impl.hpp: respons 0 / 1 = endEditing (server balas RPC 28); mana-mana
//   respons 116 tamatkan edit objek dilekat (jadi 2 tak dihantar); pilih objek disahkan id + model server;
// - R5 dashr9230/sa-mp net/netrpc.cpp + catatan PC 0.3.7 world-entities.md: EditObject / EditAttachedObject tutup mod
//   pilih, SelectObject + EditObject tutup mod pilih TextDraw (65535 dihantar), SelectObject / RPC 28 / RPC 83 semasa
//   editor dibuka = editor tamat dengan respons 0 (batal) dihantar, MoveObject untuk objek dalam editor diabaikan;
// - client Android lama java/editobject.cpp (UJI37 / UIA10b-d: seretan ikut garis paksi, putaran 400 darjah + skala 2.5
//   setiap tinggi skrin, had 5 m / 2 m setiap frame, respons 2 paling kerap 4 kali sesaat + sekali bila jari diangkat,
//   sasaran hilang = tutup senyap) + malaycity/mc_ui.cpp SelectTap (jenis 1, id, model, kedudukan; ESC tiada RPC).
#include "object_edit.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "objects.h"
#include "player_objects.h"
#include "textdraws.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>

namespace mcsamp
{
namespace
{
constexpr uint16_t NoObject = 0xFFFF;
constexpr unsigned MaxLogs = 60;
constexpr uint32_t UpdateMs = 250;     // EDIT_RESPONSE_UPDATE paling kerap (client lama)
constexpr uint32_t ValueMs = 50;       // nilai bar atas mcui semasa seret
constexpr uint32_t LayoutMs = 300;     // pemegang tak dilukis lebih lama dari ni = tak boleh disentuh
constexpr uint32_t TapMs = 500;        // GTA: tahan > 0.5 s = pandang belakang, jadi bukan ketikan
constexpr uint32_t PickedMs = 700;     // kurungan merah kekal lepas objek dipilih
constexpr uint32_t EchoMs = 5000;      // gema kemas kini kita dari server
constexpr float TapSlop = 12.0f;       // px demo: lebih = seret kamera
constexpr float PickPad = 14.0f;       // px demo: objek kecil masih senang diketik
constexpr float PickRange = 300.0f;    // m
constexpr float RotatePerScreen = 400.0f, ScalePerScreen = 2.5f;  // setiap tinggi skrin diseret
constexpr float AxisStep = 0.1f;       // m, unjuran arah paksi
constexpr float DegToRad = 3.14159265f / 180.0f;

enum Response : uint32_t
{
    ResponseCancel = 0,
    ResponseFinal = 1,
    ResponseUpdate = 2,
};
const char *const ResponseNames[] = {"cancel", "final (save)", "update"};
const char *const ModeNames[] = {"move", "rotate", "scale"};
const char AxisNames[] = "XYZ";

enum class Target : uint8_t
{
    None,
    Object,    // EditObject / EditPlayerObject
    Attached,  // EditAttachedObject (slot pemain sendiri)
};

Target Editing = Target::None;
bool PlayerFlag;           // EditPlayerObject: dihantar balik macam diterima
uint16_t EditId = NoObject;
int EditSlot = -1;
EditMode Mode = EditMode::Move;
float Rot[3];              // putaran objek dunia (darjah), dijejak editor
bool Dirty;                // perubahan belum dihantar (respons 2)
uint32_t LastSend, LastValue;

struct Drag
{
    int finger = -1, axis = -1;
    float x = 0.0f, y = 0.0f;
    float total = 0.0f;  // meter sejak jari ditekan (paparan)
} Held;

struct Finger
{
    bool down = false, taken = false, tap = false;
    bool mouse = false;  // tetikus: klik ikut tempat ia dilepaskan, berapa lama pun
    float x = 0.0f, y = 0.0f, start_x = 0.0f, start_y = 0.0f;
    uint32_t since = 0;
} Fingers[EditFingers];
constexpr int MouseFinger = EditFingers - 1;  // slot yang sama dengan lapisan pilih TextDraw: satu tetikus
struct
{
    bool there;
    float x, y;
} Mouse;
int HoverAxis = -1;
bool Hovering;  // Picked ikut penunjuk tetikus

bool Selecting;
uint16_t Picked = NoObject;
uint32_t PickedUntil;  // 0 = selagi jari di atasnya

GizmoAtlas Atlas;
GizmoLayout Layout;
uint32_t LayoutAt;
bool HandlesLogged;  // sekali setiap kali editor dibuka

// kemas kini yang kita hantar, untuk kenal gema server (RPC 45 / 46)
struct Sent
{
    float v[4];
    uint32_t at;
};
std::deque<Sent> SentPositions, SentRotations;
uint16_t SentId = NoObject;

unsigned EditLogs, SelectLogs, EchoLogs;

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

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

PlayerObject *edited_slot()
{
    return Editing == Target::Attached ? player_object_slot(settings().my_id, EditSlot) : nullptr;
}

void rotate_pair(float a[3], float b[3], float degrees)  // a' = cos a + sin b, b' = -sin a + cos b
{
    const float c = std::cos(degrees * DegToRad), s = std::sin(degrees * DegToRad);
    for (int i = 0; i < 3; i++)
    {
        const float x = a[i], y = b[i];
        a[i] = c * x + s * y;
        b[i] = -s * x + c * y;
    }
}

void send_ui()
{
    if (Editing == Target::None)
    {
        mc_ui_send("oe", "0");
        return;
    }
    char json[40];
    snprintf(json, sizeof(json), "{\"m\":%d,\"a\":%d}", (int)Mode, Editing == Target::Attached ? 1 : 0);
    mc_ui_send("oe", json);
}

// "MOVE X|+0.85 m" atas skrin semasa jari menyeret; "" = sorok
void send_value(uint32_t now)
{
    char json[64] = "\"\"";
    if (Held.axis >= 0)
    {
        const char axis = AxisNames[Held.axis];
        const PlayerObject *o = edited_slot();
        if (Mode == EditMode::Move)
            snprintf(json, sizeof(json), "\"MOVE %c|%+.2f m\"", axis, (double)Held.total);
        else if (Mode == EditMode::Rotate)
            snprintf(json, sizeof(json), "\"ROTATE %c|%.1f\\u00b0\"", axis, (double)(o ? o->rot : Rot)[Held.axis]);
        else
            snprintf(json, sizeof(json), "\"SCALE %c|%.2f\"", axis, o ? (double)o->scale[Held.axis] : 1.0);
    }
    LastValue = now;
    mc_ui_send("oev", json);
}

// ABGR (susunan paket 113 open.mp) -> ARGB (open.mp baca warna 116 dengan Colour::FromARGB)
uint32_t swap_red_blue(uint32_t c)
{
    return (c & 0xFF00FF00u) | (c & 0xFFu) << 16 | (c >> 16 & 0xFFu);
}

void remember_sent(const float pos[3], const float rot[3], uint32_t now)
{
    if (SentId != EditId)
    {
        SentPositions.clear();
        SentRotations.clear();
        SentId = EditId;
    }
    Sent p = {{pos[0], pos[1], pos[2], 0.0f}, now}, r = {{0.0f, 0.0f, 0.0f, 0.0f}, now};
    object_quat_from_axes(object_axes_from_degrees(rot[0], rot[1], rot[2]), r.v);
    SentPositions.push_back(p);
    SentRotations.push_back(r);
    if (SentPositions.size() > 64)
    {
        SentPositions.pop_front();
        SentRotations.pop_front();
    }
}

void send_object(Response response)
{
    ObjectState s;
    if (!object_state(EditId, s))
        return;
    game::ObjectPose pose;
    const bool live = s.attached && game::object_pose(EditId, pose);  // dilekat: kedudukan sebenar dari GTA
    const float *pos = live ? pose.pos : s.pos;
    RakNet::BitStream bs;
    bs.Write(PlayerFlag);
    bs.Write(EditId);
    bs.Write((uint32_t)response);
    for (int i = 0; i < 3; i++)
        bs.Write(pos[i]);
    for (int i = 0; i < 3; i++)
        bs.Write(Rot[i]);
    const bool sent = send_rpc(&RPC_EditObject, bs, RELIABLE_ORDERED);
    const uint32_t now = now_ms();
    remember_sent(pos, Rot, now);
    LastSend = now;
    Dirty = false;
    if (response != ResponseUpdate || log_ok(EditLogs, "EditObject"))
        mc_samp_log("EditObject: %s, object %u at (%.2f, %.2f, %.2f), rot (%.1f, %.1f, %.1f): RPC 117 %s",
                    ResponseNames[response], (unsigned)EditId, (double)pos[0], (double)pos[1], (double)pos[2],
                    (double)Rot[0], (double)Rot[1], (double)Rot[2], sent ? "sent" : "NOT sent");
}

void send_attached(Response response)
{
    const PlayerObject *o = edited_slot();
    if (!o)
        return;
    RakNet::BitStream bs;
    bs.Write((uint32_t)response);
    bs.Write((uint32_t)EditSlot);
    bs.Write((uint32_t)o->server_model);  // open.mp tolak kalau model / tulang lain dari slot dia
    bs.Write((uint32_t)o->bone);
    for (float v : o->offset)
        bs.Write(v);
    for (float v : o->rot)
        bs.Write(v);
    for (float v : o->scale)
        bs.Write(v);
    bs.Write(swap_red_blue(o->color[0]));
    bs.Write(swap_red_blue(o->color[1]));
    const bool sent = send_rpc(&RPC_EditAttachedObject, bs, RELIABLE_ORDERED);
    mc_samp_log("EditAttachedObject: %s, slot %d (model %d, bone %d), offset (%.2f, %.2f, %.2f), rot (%.1f, %.1f, %.1f), "
                "scale (%.2f, %.2f, %.2f): RPC 116 %s",
                ResponseNames[response], EditSlot, (int)o->server_model, o->bone, (double)o->offset[0],
                (double)o->offset[1], (double)o->offset[2], (double)o->rot[0], (double)o->rot[1], (double)o->rot[2],
                (double)o->scale[0], (double)o->scale[1], (double)o->scale[2], sent ? "sent" : "NOT sent");
}

void end_drag()
{
    if (Held.axis < 0)
        return;
    Held = Drag();
    send_value(now_ms());
}

// Editor ditutup tanpa balasan. Jari yang masih memegang pemegang kekal ditelan sampai diangkat (Fingers[].taken).
void close_editor()
{
    if (Editing == Target::None)
        return;
    end_drag();
    Editing = Target::None;
    EditId = NoObject;
    EditSlot = -1;
    Dirty = false;
    Layout.valid = false;
    send_ui();
}

// Editor ditutup oleh server (RPC 28, atau mod lain dibuka): SA-MP PC hantar respons 0, skrip pulangkan kedudukan asal
bool cancel_editor()
{
    if (Editing == Target::None)
        return false;
    if (Editing == Target::Object)
        send_object(ResponseCancel);
    else
        send_attached(ResponseCancel);
    close_editor();
    return true;
}

void stop_selecting()
{
    if (!Selecting)
        return;
    Selecting = false;
    Picked = NoObject;
    mc_ui_send("so", "0");
}

void open_editor(Target t)
{
    end_drag();
    Editing = t;
    Mode = EditMode::Move;
    Dirty = false;
    LastSend = 0;
    Layout.valid = false;
    HandlesLogged = false;
    send_ui();
}

// ---- RPC server -> client

void rpc_edit_object(RPCParameters *r)  // 117 EditObject / EditPlayerObject
{
    READ_RPC(r);
    bool player_object = false;
    uint16_t id = NoObject;
    if (!bs.Read(player_object) || !bs.Read(id))
        return;
    stop_selecting();
    close_editor();
    textdraws_leave_select();
    const char *const what = player_object ? "EditPlayerObject" : "EditObject";
    ObjectState s;
    if (!object_state(id, s))
    {
        if (log_ok(EditLogs, "EditObject"))
            mc_samp_log("%s ignored: object %u does not exist", what, (unsigned)id);
        return;
    }
    PlayerFlag = player_object;
    EditId = id;
    for (int i = 0; i < 3; i++)
        Rot[i] = wrap_degrees(s.rot[i]);
    open_editor(Target::Object);
    if (log_ok(EditLogs, "EditObject"))
        mc_samp_log("%s: object %u (model %d) at (%.2f, %.2f, %.2f), rot (%.1f, %.1f, %.1f): editor open%s", what,
                    (unsigned)id, (int)s.server_model, (double)s.pos[0], (double)s.pos[1], (double)s.pos[2],
                    (double)Rot[0], (double)Rot[1], (double)Rot[2],
                    s.attached ? " (attached object: it follows its target, the handles cannot move it)" : "");
}

void rpc_edit_attached(RPCParameters *r)  // 116 EditAttachedObject
{
    READ_RPC(r);
    uint32_t slot = 0xFFFFFFFF;
    if (!bs.Read(slot))
        return;
    stop_selecting();
    close_editor();
    const PlayerObject *o =
        slot < (uint32_t)PlayerObjectSlots ? player_object_slot(settings().my_id, (int)slot) : nullptr;
    if (!o)
    {
        if (log_ok(EditLogs, "EditObject"))
            mc_samp_log("EditAttachedObject ignored: slot %u is empty", (unsigned)slot);
        return;
    }
    EditSlot = (int)slot;
    open_editor(Target::Attached);
    if (log_ok(EditLogs, "EditObject"))
        mc_samp_log("EditAttachedObject: slot %u (model %d on bone %d %s), offset (%.2f, %.2f, %.2f): editor open with scale",
                    (unsigned)slot, (int)o->server_model, o->bone, samp_bone_name(o->bone), (double)o->offset[0],
                    (double)o->offset[1], (double)o->offset[2]);
}

void rpc_select_object(RPCParameters *)  // 27 SelectObject
{
    textdraws_leave_select();
    cancel_editor();
    const bool was = Selecting;
    Selecting = true;
    Picked = NoObject;
    if (!was)
        mc_ui_send("so", "1");
    if (log_ok(SelectLogs, "SelectObject"))
        mc_samp_log("SelectObject: select mode %s: tap an object, ESC in the key panel leaves", was ? "already on" : "on");
}

void rpc_cancel_edit(RPCParameters *)  // 28 CancelEdit; open.mp hantar juga selepas setiap simpan / batal
{
    const bool select = Selecting, edit = cancel_editor();
    stop_selecting();
    if (log_ok(EditLogs, "EditObject"))
        mc_samp_log("CancelEdit: %s", edit     ? "editor closed by the server (cancel sent like SA-MP)"
                                      : select ? "select mode closed by the server (nothing sent back)"
                                               : "nothing was open (nothing sent back)");
}

// ---- susun atur

bool screen_point(const float pos[3], const float axis[3], float k, float out[2])
{
    const float p[3] = {pos[0] + axis[0] * k, pos[1] + axis[1] * k, pos[2] + axis[2] * k};
    return game::world_to_screen(p, out[0], out[1]);
}

// Tengah + paksi + jejari sasaran edit sekarang. false = tiada dalam GTA frame ni.
bool edit_frame(float centre[3], float axis[3][3], float &radius)
{
    if (Editing == Target::Object)
    {
        ObjectState s;
        game::ObjectPose pose;
        if (!object_state(EditId, s) || !game::object_pose(EditId, pose))
            return false;
        memcpy(centre, pose.pos, sizeof(float) * 3);
        world_axes(Rot, Mode, axis);
        radius = game::model_radius(s.model);
        return true;
    }
    const PlayerObject *o = edited_slot();
    game::BonePose bone;
    if (!o || !game::local_bone(o->gta_bone, bone))
        return false;
    for (int c = 0; c < 3; c++)
        centre[c] = bone.pos[c] + bone.axis[0][c] * o->offset[0] + bone.axis[1][c] * o->offset[1] +
                    bone.axis[2][c] * o->offset[2];
    attached_axes(bone.axis, o->rot, Mode, axis);
    const float scale = std::fmax(std::fabs(o->scale[0]), std::fmax(std::fabs(o->scale[1]), std::fabs(o->scale[2])));
    radius = game::model_radius(o->model) * scale;
    return true;
}

void update_layout(float screen_h)
{
    Layout.valid = false;
    float centre[3], axis[3][3], radius = 0.0f, middle[2], tip[3][2] = {};
    bool ok[3];
    if (Editing == Target::None || !edit_frame(centre, axis, radius) || !screen_point(centre, axis[0], 0.0f, middle))
        return;
    for (int i = 0; i < 3; i++)
        ok[i] = screen_point(centre, axis[i], AxisStep, tip[i]);
    Layout = gizmo_layout(middle, tip, ok, AxisStep, radius, screen_h);
    LayoutAt = now_ms();
    if (HandlesLogged || !Layout.valid)
        return;
    HandlesLogged = true;
    if (log_ok(EditLogs, "EditObject"))
        mc_samp_log("object editor: centre (%.0f, %.0f), handles X (%.0f, %.0f) Y (%.0f, %.0f) Z (%.0f, %.0f) on the screen", (double)middle[0],
                    (double)middle[1], (double)Layout.handle[0][0], (double)Layout.handle[0][1], (double)Layout.handle[1][0],
                    (double)Layout.handle[1][1], (double)Layout.handle[2][0], (double)Layout.handle[2][1]);
}

// Kotak objek di skrin (kiri, atas, kanan, bawah), dihad pada skrin. false = tak nampak.
bool screen_rect(uint16_t id, float sw, float sh, float rect[4])
{
    float corner[8][3];
    if (!game::object_corners(id, corner))
        return false;
    rect[0] = rect[1] = 1.0e9f;
    rect[2] = rect[3] = -1.0e9f;
    for (const float(&p)[3] : corner)
    {
        float x = 0.0f, y = 0.0f;
        if (!game::world_to_screen(p, x, y) || !std::isfinite(x) || !std::isfinite(y))
            continue;
        rect[0] = std::fmin(rect[0], x);
        rect[1] = std::fmin(rect[1], y);
        rect[2] = std::fmax(rect[2], x);
        rect[3] = std::fmax(rect[3], y);
    }
    const float pad = 4.0f * sh / GizmoDemoHeight;
    rect[0] = std::fmax(rect[0] - pad, pad);
    rect[1] = std::fmax(rect[1] - pad, pad);
    rect[2] = std::fmin(rect[2] + pad, sw - pad);
    rect[3] = std::fmin(rect[3] + pad, sh - pad);
    return rect[2] > rect[0] && rect[3] > rect[1];
}

// Garis dari kamera lalu titik skrin (x, y): titik atas satah 10 m depan kamera dicari dengan beberapa pembetulan
// (Newton) lewat unjuran game sendiri, jadi tak bergantung pada FOV / arah paksi kamera.
bool screen_line(float x, float y, float from[3], float to[3])
{
    game::CameraPose c;
    game::camera_pose(c);
    float a = 0.0f, b = 0.0f, p[3];
    for (int step = 0; step < 6; step++)
    {
        float s[2], right[2], up[2];
        for (int i = 0; i < 3; i++)
            p[i] = c.pos[i] + c.forward[i] * 10.0f + c.right[i] * a + c.up[i] * b;
        if (!screen_point(p, c.right, 0.0f, s) || !screen_point(p, c.right, 0.1f, right) ||
            !screen_point(p, c.up, 0.1f, up))
            return false;
        const float ex = x - s[0], ey = y - s[1];
        if (std::fabs(ex) + std::fabs(ey) < 0.05f)
            break;
        const float rx = (right[0] - s[0]) * 10.0f, ry = (right[1] - s[1]) * 10.0f;
        const float ux = (up[0] - s[0]) * 10.0f, uy = (up[1] - s[1]) * 10.0f, det = rx * uy - ux * ry;
        if (!std::isfinite(det) || std::fabs(det) < 1.0e-6f)
            return false;
        a += (ex * uy - ux * ey) / det;
        b += (rx * ey - ex * ry) / det;
    }
    float n = 0.0f;
    for (int i = 0; i < 3; i++)
        n += (p[i] - c.pos[i]) * (p[i] - c.pos[i]);
    n = std::sqrt(n);
    if (!(n > 0.01f))
        return false;
    for (int i = 0; i < 3; i++)
    {
        from[i] = c.pos[i];
        to[i] = c.pos[i] + (p[i] - c.pos[i]) / n * PickRange;
    }
    return true;
}

// Objek di bawah jari: kolisi GTA dulu (macam SA-MP PC), kemudian objek tanpa kolisi / kecil yang kotaknya di skrin
// mengandungi titik tu (paling kecil menang, tak terlindung bangunan).
uint16_t object_at(float x, float y)
{
    float from[3], to[3], sw = 0.0f, sh = 0.0f;
    if (!screen_line(x, y, from, to))
        return NoObject;
    ObjectState s;
    const uint16_t hit = game::object_on_line(from, to);
    if (hit != NoObject && object_state(hit, s))
        return hit;
    game::screen_size(sw, sh);
    const float pad = PickPad * sh / GizmoDemoHeight;
    uint16_t best = NoObject;
    float best_area = 0.0f;
    for (uint16_t id = 0; id < ObjectIds; id++)
    {
        float rect[4], corner[8][3];
        if (!object_state(id, s) || !s.created || !screen_rect(id, sw, sh, rect) || x < rect[0] - pad ||
            x > rect[2] + pad || y < rect[1] - pad || y > rect[3] + pad)
            continue;
        const float w = rect[2] - rect[0], h = rect[3] - rect[1], area = w * h;
        if ((w > sw * 0.6f && h > sh * 0.6f) || (best != NoObject && area >= best_area) ||
            !game::object_corners(id, corner))
            continue;
        float middle[3] = {}, away = 0.0f;
        for (int i = 0; i < 3; i++)
        {
            for (const float(&p)[3] : corner)
                middle[i] += p[i] / 8.0f;
            away += (middle[i] - from[i]) * (middle[i] - from[i]);
        }
        if (away > PickRange * PickRange || !game::line_clear(from, middle))
            continue;
        best = id;
        best_area = area;
    }
    return best;
}

void select_object(uint16_t id)
{
    ObjectState s;
    if (id == NoObject || !object_state(id, s))
    {
        if (log_ok(SelectLogs, "SelectObject"))
            mc_samp_log("SelectObject: no object under the finger, nothing sent");
        return;
    }
    game::ObjectPose pose;
    const float *pos = game::object_pose(id, pose) ? pose.pos : s.pos;
    // jenis sentiasa 0 macam SA-MP PC: client tak tahu objek global / objek pemain, server cari ikut id + model
    RakNet::BitStream bs;
    bs.Write((uint32_t)0);
    bs.Write(id);
    bs.Write((uint32_t)s.server_model);
    for (int i = 0; i < 3; i++)
        bs.Write(pos[i]);
    const bool sent = send_rpc(&RPC_EnterEditObject, bs, RELIABLE_ORDERED);
    if (log_ok(SelectLogs, "SelectObject"))
        mc_samp_log("SelectObject: object %u (model %d) tapped at (%.2f, %.2f, %.2f): RPC 27 %s (server "
                    "OnPlayerSelectObject)",
                    (unsigned)id, (int)s.server_model, (double)pos[0], (double)pos[1], (double)pos[2],
                    sent ? "sent" : "NOT sent");
}

// ---- seretan

float limit(float v, float most)
{
    return v < -most ? -most : v > most ? most : v;
}

void drag(float dx, float dy)
{
    const int a = Held.axis;
    const float turn = gizmo_along(Layout, a, dx, dy) / (Layout.scale * GizmoDemoHeight);
    if (Editing == Target::Object)
    {
        ObjectState s;
        if (!object_state(EditId, s) || s.attached)
            return;
        if (Mode == EditMode::Move)
        {
            const float m = limit(gizmo_move_units(Layout, a, dx, dy), 5.0f);
            if (m == 0.0f || !std::isfinite(s.pos[a] + m))
                return;
            s.pos[a] += m;
            Held.total += m;
        }
        else
        {
            if (turn == 0.0f)
                return;
            Rot[a] = wrap_degrees(Rot[a] + turn * RotatePerScreen);
        }
        object_edit_place(EditId, s.pos, Rot);
        Dirty = true;
        return;
    }
    PlayerObject *o = edited_slot();
    if (!o)
        return;
    if (Mode == EditMode::Move)
    {
        const float m = limit(gizmo_move_units(Layout, a, dx, dy), 2.0f);
        o->offset[a] += m;
        Held.total += m;
    }
    else if (Mode == EditMode::Rotate)
        o->rot[a] = wrap_degrees(o->rot[a] + turn * RotatePerScreen);
    else
    {
        const float v = o->scale[a] + turn * ScalePerScreen;
        o->scale[a] = v < 0.01f ? 0.01f : v > 50.0f ? 50.0f : v;
    }
}

void finger_down(int index, Finger &f, uint32_t now)
{
    if (Editing != Target::None && Held.finger < 0 && Layout.valid && now - LayoutAt < LayoutMs)
    {
        const int axis = gizmo_handle_at(Layout, f.x, f.y);
        if (axis >= 0)
        {
            f.taken = true;
            Held = Drag();
            Held.finger = index;
            Held.axis = axis;
            Held.x = f.x;
            Held.y = f.y;
            send_value(now);
            if (log_ok(EditLogs, "EditObject"))
                mc_samp_log("object editor: %s handle %c held", ModeNames[(int)Mode], AxisNames[axis]);
        }
    }
    else if (Selecting)
    {
        f.tap = true;
        Picked = object_at(f.x, f.y);
        PickedUntil = 0;
    }
}

void finger_move(int index, Finger &f, uint32_t now)
{
    if (f.taken)
    {
        if (Held.finger != index || !Layout.valid)
            return;
        const float dx = f.x - Held.x, dy = f.y - Held.y;
        if (dx == 0.0f && dy == 0.0f)
            return;
        Held.x = f.x;
        Held.y = f.y;
        drag(dx, dy);
        if (now - LastValue >= ValueMs)
            send_value(now);
        return;
    }
    if (!f.tap)
        return;
    if (f.mouse)
    {
        Picked = object_at(f.x, f.y);
        return;
    }
    float sw = 0.0f, sh = 0.0f;
    game::screen_size(sw, sh);
    const float slop = TapSlop * sh / GizmoDemoHeight;
    if (!Selecting || now - f.since > TapMs || std::fabs(f.x - f.start_x) > slop || std::fabs(f.y - f.start_y) > slop)
    {
        f.tap = false;  // seret = pusing kamera
        if (PickedUntil == 0)
            Picked = NoObject;
    }
}

// Tetikus tanpa butang ditekan: apa di bawah penunjuk
void mouse_over()
{
    HoverAxis = -1;
    if (Fingers[MouseFinger].down)
        return;
    if (Mouse.there && Editing != Target::None && Held.finger < 0 && Layout.valid)
        HoverAxis = gizmo_handle_at(Layout, Mouse.x, Mouse.y);
    const uint16_t before = Picked;
    if (Mouse.there && Selecting)
    {
        Picked = object_at(Mouse.x, Mouse.y);
        if (Picked != before && Picked != NoObject && log_ok(SelectLogs, "SelectObject"))
            mc_samp_log("SelectObject: object %u under the pointer", (unsigned)Picked);
    }
    else if (Hovering)
        Picked = NoObject;
    else
        return;
    Hovering = Mouse.there && Selecting;
    PickedUntil = 0;
}

void finger_up(int index, Finger &f, uint32_t now)
{
    if (f.taken && Held.finger == index)
    {
        if (Dirty)
            send_object(ResponseUpdate);  // kedudukan akhir seretan ni (client lama)
        end_drag();
    }
    if (f.tap && Selecting)
    {
        select_object(Picked);
        PickedUntil = now + PickedMs;
    }
}
}  // namespace

void attached_axes(const float bone[3][3], const float rot[3], EditMode mode, float out[3][3])
{
    memcpy(out, bone, sizeof(float) * 9);
    if (mode == EditMode::Move)
        return;
    float right[3], up[3], at[3];
    memcpy(right, bone[0], sizeof(right));
    memcpy(up, bone[1], sizeof(up));
    memcpy(at, bone[2], sizeof(at));
    rotate_pair(up, at, rot[0]);  // X
    if (mode == EditMode::Rotate)
        memcpy(out[1], up, sizeof(up));  // paksi Y: up selepas X
    rotate_pair(at, right, rot[1]);  // Y
    if (mode == EditMode::Rotate)
        memcpy(out[2], at, sizeof(at));  // paksi Z: at selepas X + Y (tak berubah oleh Z)
    if (mode != EditMode::Scale)
        return;
    rotate_pair(right, up, rot[2]);  // Z
    memcpy(out[0], right, sizeof(right));
    memcpy(out[1], up, sizeof(up));
    memcpy(out[2], at, sizeof(at));
}

void world_axes(const float rot[3], EditMode mode, float out[3][3])
{
    static const float World[3][3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    memcpy(out, World, sizeof(World));
    if (mode != EditMode::Rotate)
        return;
    // object_axes_from_degrees = Rz x Rx x Ry: X berputar dengan Z, Y = hadapan objek, Z = dunia
    out[0][0] = std::cos(rot[2] * DegToRad);
    out[0][1] = std::sin(rot[2] * DegToRad);
    const ObjectAxes a = object_axes_from_degrees(rot[0], rot[1], rot[2]);
    memcpy(out[1], a.forward, sizeof(a.forward));
}

void register_object_edit_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_EnterEditObject, rpc_select_object);
    k->RegisterAsRemoteProcedureCall(&RPC_EditObject, rpc_edit_object);
    k->RegisterAsRemoteProcedureCall(&RPC_EditAttachedObject, rpc_edit_attached);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrCancelEdit, rpc_cancel_edit);
}

void object_edit_process()
{
    const uint32_t now = now_ms();
    ObjectState s;
    if (Editing == Target::Object && !object_state(EditId, s))
    {
        mc_samp_log("EditObject: object %u was destroyed, editor closed, nothing sent", (unsigned)EditId);
        close_editor();
    }
    else if (Editing == Target::Attached && !edited_slot())
    {
        mc_samp_log("EditAttachedObject: slot %d was removed, editor closed, nothing sent", EditSlot);
        close_editor();
    }
    if (Editing == Target::Object && Dirty && now - LastSend >= UpdateMs)
        send_object(ResponseUpdate);
    if (Picked != NoObject && PickedUntil != 0 && (int32_t)(now - PickedUntil) >= 0)
        Picked = NoObject;
    mouse_over();
    game::object_edit_controls(object_editing() || Selecting);
}

void object_edit_reset()
{
    if (Editing != Target::None || Selecting)
        mc_samp_log("object editor: closed (disconnected or server restarting), nothing sent");
    close_editor();
    stop_selecting();
    SentPositions.clear();
    SentRotations.clear();
    SentId = NoObject;
    EditLogs = SelectLogs = EchoLogs = 0;
}

void object_edit_resend_ui()
{
    send_ui();
    mc_ui_send("so", Selecting ? "1" : "0");
}

bool object_editing()
{
    return Editing != Target::None;
}

bool object_selecting()
{
    return Selecting;
}

bool object_edit_wants_touch()
{
    return Editing != Target::None || Selecting;
}

bool object_edit_has(uint16_t id)
{
    return Editing == Target::Object && EditId == id;
}

void object_edit_leave()
{
    if (cancel_editor() && log_ok(EditLogs, "EditObject"))
        mc_samp_log("object editor: closed by TextDraw select (cancel sent like SA-MP)");
    stop_selecting();
}

bool object_edit_touch(int finger, bool down, float x, float y)
{
    if (finger < 0 || finger >= EditFingers)
        return false;
    Finger &f = Fingers[finger];
    const uint32_t now = now_ms();
    if (!down)
    {
        if (f.down)
            finger_up(finger, f, now);
        f = Finger();
        return false;
    }
    f.x = x;
    f.y = y;
    if (!f.down)
    {
        f.down = true;
        f.start_x = x;
        f.start_y = y;
        f.since = now;
        finger_down(finger, f, now);
    }
    else
        finger_move(finger, f, now);
    return f.taken;
}

void object_edit_pointer(float x, float y, bool held)
{
    Mouse = {x >= 0.0f, x, y};
    Finger &f = Fingers[MouseFinger];
    if (!Mouse.there)
        f.tap = false;  // SPACE ditekan di tengah klik: bukan pilihan
    if (!held && !f.down)
        return;
    const bool pressed = !f.down;
    object_edit_touch(MouseFinger, held, x, y);
    f.mouse = held && (f.mouse || pressed);
}

bool object_edit_draw(GizmoDraw &out)
{
    if (Editing == Target::None && Picked == NoObject)
        return false;
    float sw = 0.0f, sh = 0.0f;
    game::screen_size(sw, sh);
    if (!Atlas.bake(sh))
        return false;
    const size_t before = out.size();
    update_layout(sh);
    gizmo_draw(Atlas, Layout, Mode, Held.axis >= 0 ? Held.axis : HoverAxis, out);
    float rect[4];
    if (Selecting && Picked != NoObject && screen_rect(Picked, sw, sh, rect))
        gizmo_brackets(Atlas, rect, out);
    return out.size() > before;
}

const GizmoAtlas &object_edit_atlas()
{
    return Atlas;
}

const GizmoLayout &object_edit_layout()
{
    return Layout;
}

void object_edit_ui_button(const char *args)
{
    const char *const at = args ? strchr(args, '[') : nullptr;
    char *end = nullptr;
    const long button = at ? strtol(at + 1, &end, 10) : -1;
    if (Editing == Target::None || !at || end == at + 1 || button < 0 || button > 4 ||
        (button == 3 && Editing != Target::Attached))
    {
        mc_samp_log("object editor: button %s ignored (editor %s)", args ? args : "(none)",
                    Editing == Target::None ? "closed" : "open");
        return;
    }
    if (button == 0 || button == 4)
    {
        const Response response = button == 4 ? ResponseFinal : ResponseCancel;
        if (Editing == Target::Object)
            send_object(response);
        else
            send_attached(response);
        close_editor();
        return;
    }
    end_drag();
    Mode = (EditMode)(button - 1);
    send_ui();
    if (log_ok(EditLogs, "EditObject"))
        mc_samp_log("object editor: %s mode", ModeNames[(int)Mode]);
}

void object_select_ui_cancel()
{
    // R5: ESC tutup mod pilih tanpa RPC (SA-MP tiada panggilan batal untuk SelectObject)
    mc_samp_log("SelectObject: %s", Selecting ? "left with ESC (key panel), nothing sent like SA-MP"
                                              : "ESC ignored (select mode is off)");
    stop_selecting();
}

namespace
{
// Gema = nilai sama dengan salah satu kemas kini yang belum dibalas. Yang lebih lama turut dibuang (server balas ikut
// turutan), jadi kedudukan lama yang server pulihkan dengan sengaja (contoh keluar kawasan) tetap dipakai.
bool take_echo(std::deque<Sent> &list, uint32_t now, bool (*same)(const Sent &, const float *), const float *v)
{
    while (!list.empty() && now - list.front().at > EchoMs)
        list.pop_front();
    for (size_t i = 0; i < list.size(); i++)
        if (same(list[i], v))
        {
            list.erase(list.begin(), list.begin() + (long)i + 1);
            return true;
        }
    return false;
}
}  // namespace

bool object_edit_echo_position(uint16_t id, const float pos[3])
{
    if (id != SentId)
        return false;
    const bool echo = take_echo(
        SentPositions, now_ms(),
        [](const Sent &s, const float *v) {
            return std::fabs(s.v[0] - v[0]) + std::fabs(s.v[1] - v[1]) + std::fabs(s.v[2] - v[2]) < 0.005f;
        },
        pos);
    if (echo && log_ok(EchoLogs, "object editor echo"))
        mc_samp_log("SetObjectPosition: object %u, our own edit sent back by the server, newer position kept", (unsigned)id);
    return echo;
}

bool object_edit_echo_rotation(uint16_t id, const float rot[3])
{
    if (id != SentId)
        return false;
    float q[4];
    object_quat_from_axes(object_axes_from_degrees(rot[0], rot[1], rot[2]), q);
    const bool echo = take_echo(
        SentRotations, now_ms(),
        [](const Sent &s, const float *v) {
            return std::fabs(s.v[0] * v[0] + s.v[1] * v[1] + s.v[2] * v[2] + s.v[3] * v[3]) > 0.999999f;
        },
        q);
    if (echo && log_ok(EchoLogs, "object editor echo"))
        mc_samp_log("SetObjectRotation: object %u, our own edit sent back by the server, newer rotation kept", (unsigned)id);
    return echo;
}
}  // namespace mcsamp
