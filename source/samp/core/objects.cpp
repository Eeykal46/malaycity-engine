// C++, source/samp/core/objects.cpp, semua platform.
// S12a objek server. Rujukan (baca sahaja):
// - open.mp NetCode object.hpp: CreateObject 44 (u16 id, i32 model, vec3 kedudukan, vec3 putaran, float jarak lukis,
//   u8 tanpa kolisi kamera, u16 kenderaan dilekat, u16 objek dilekat, [vec3 ofset, vec3 putaran, u8 ikut putaran],
//   u8 bilangan bahan + bahan), SetObjectPosition 45 (u16 + vec3), SetObjectRotation 46 (u16 + vec3), DestroyObject 47
//   (u16), MoveObject 99 (u16, vec3 kedudukan semasa server, vec3 sasaran, float laju, vec3 putaran sasaran),
//   StopObject 122 (u16); model negatif = QUESTION_MARK_MODEL_ID 18631 untuk client 0.3.7;
// - client Android lama samp/game/object.cpp (CObject: tiada maklumat model = 18631, MoveTo / Process: garis lurus ikut
//   laju m/s, putaran slerp kuaternion ikut baki jarak, RotX/Y/Z <= -999 = putaran tak berubah, StopMoving) +
//   net/scriptrpc.cpp ScrMoveObject (19 Nov: henti dulu, letak di kedudukan semasa server, baru gerak; R5 asal snap ke
//   sasaran lama) + net/objectpool.cpp (id dah ada = buang dulu);
// - R5 (dashr9230/sa-mp, belum lengkap untuk objek): net/scriptrpc.cpp SetObjectPos (TeleportTo), SetObjectRotation,
//   DestroyObject, StopObject.
// Beza dengan client lama: kedudukan dikira terus dari masa sejak mula (laju tetap). Client lama (0.3.7) melangkah
// setiap frame dengan pembetulan masa supaya laju purata sama; hasil akhir sama, tiada hanyut.
#include "objects.h"

#include "game.h"
#include "material_text.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "numbers.h"
#include "object_edit.h"
#include "surfing.h"
#include "text.h"

#include "StringCompressor.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>

namespace mcsamp
{
namespace
{
constexpr int MaxObjects = 2000;         // id 0..1999 (0.3.7 hantar sampai 1000, 0.3.DL / open.mp 2000)
constexpr int32_t QuestionMark = 18631;  // objek tanda soal SA-MP (samp.img)
constexpr float NoRotation = -999.0f;    // MoveObject RotX/Y/Z -1000 (a_objects lalai) = putaran tak berubah
constexpr float MaxCoord = 20000.0f;     // kedudukan semasa MoveObject di luar ni diabaikan (client lama)
constexpr unsigned MaxLogs = 60;         // setiap jenis: server peta besar cipta ribuan objek
constexpr uint32_t RetryMs = 2000;       // kolam objek GTA penuh: cuba cipta lagi
constexpr float DegToRad = 3.14159265f / 180.0f;

struct Obj
{
    bool used = false;
    bool created = false;  // ada dalam GTA (kolam penuh = belum)
    int32_t model = 0;     // model GTA dipakai (selepas tanda soal)
    int32_t server_model = 0;  // S13: model dari server (OnPlayerSelectObject: server banding model dia sendiri)
    float pos[3] = {};
    float q[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    // S13: darjah terakhir dari server / editor (nombor yang sama dihantar balik); tak tahu semasa berputar beransur
    float rot[3] = {};
    bool rot_known = true;
    bool moving = false;
    bool rotate = false;
    float start[3] = {}, target[3] = {};
    float target_rot[3] = {};
    float speed = 0.0f, total = 0.0f;
    uint32_t start_ms = 0;
    float q_start[4] = {0.0f, 0.0f, 0.0f, 1.0f}, q_target[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    uint32_t retry_ms = 0;
    // S12b dilekat: kenderaan / objek (CreateObject), pemain (AttachObjectToPlayer 75)
    int attach = game::AttachNone;
    uint16_t attach_to = 0xFFFF;
    float offset[3] = {}, offset_rot[3] = {};
    bool own_rotation = false;  // AttachObjectToObject SyncRotation 0: kedudukan ikut induk, putaran kekal sendiri
    bool attached = false;  // GTA dah lekat (sasaran ada)
    // S12f: jarak lukis CreateObject (0 = jarak model), kamera tembus (bait CreateObject / SetObjectNoCameraCol 169)
    float draw = 0.0f;
    bool no_camera = false;
};

Obj Objects[MaxObjects];
size_t Count;

// S12d bahan objek (CreateObject + SetObjectMaterial 84): kunci id x 16 + indeks. Jenis 1 = bahan (model, txd,
// tekstur, warna ABGR), jenis 2 = teks bahan (S12e: dilukis teras material_text.cpp, paling banyak 2 sebingkai macam
// client lama ProcessMaterialText; warna fon + latar ARGB macam skrip).
constexpr int MaterialSlots = 16;  // MAX_OBJECT_MATERIAL_SLOTS
struct Material
{
    uint8_t type = 0;
    int32_t model = -1;
    char txd[33] = "", texture[33] = "";
    uint32_t color = 0;
    // teks bahan
    uint8_t size = 0, font_size = 0, bold = 0, align = 0;
    char font[33] = "";
    uint32_t font_color = 0, back_color = 0;
    std::string text;
};
std::map<uint32_t, Material> Materials;
std::set<uint32_t> TextPending;      // teks bahan menunggu dilukis (kunci sama dengan Materials)
constexpr int MaxTextPerFrame = 2;   // client lama ProcessMaterialText: had 2 tekstur sebingkai (UJI13 prestasi)
constexpr int MaxTextVisits = 64;    // guna semula tekstur tak dikira had, tapi langkah sebingkai tetap dihad
unsigned MaterialLogs, TextLogs;
unsigned CreateLogs, PlaceLogs, MoveLogs, DestroyLogs, IgnoreLogs, AttachLogs, CameraLogs;
const char *const AttachNames[] = {"nothing", "vehicle", "object", "player"};
const float Zero[3] = {0.0f, 0.0f, 0.0f};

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

bool finite3(const float v[3])
{
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}

float distance3(const float a[3], const float b[3])
{
    const float dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2];
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

Obj *object_of(uint16_t id, const char *what)
{
    if (id < MaxObjects && Objects[id].used)
        return &Objects[id];
    if (log_ok(IgnoreLogs, "object RPC ignored"))
        mc_samp_log("%s ignored: object %u does not exist", what, (unsigned)id);
    return nullptr;
}

// str8 (u8 panjang + bait) ke out (maks 32 aksara macam R5 / client lama: panjang lebih = false, tak dipakai)
bool read_str8(RakNet::BitStream &bs, char *out, size_t size)
{
    uint8_t length = 0;
    char buffer[256];
    if (!bs.Read(length) || !bs.Read(buffer, length))
        return false;
    buffer[length] = 0;
    if (strlen(buffer) >= size)
    {
        out[0] = 0;
        return true;  // bait tetap dibaca (strim kekal sejajar), nama terlalu panjang = kosong
    }
    memcpy(out, buffer, strlen(buffer) + 1);
    return true;
}

// Satu bahan dari strim (CreateObject selepas bilangan, SetObjectMaterial selepas id): u8 jenis, u8 indeks, data.
bool read_material(RakNet::BitStream &bs, uint8_t &index, Material &m)
{
    if (!bs.Read(m.type) || !bs.Read(index))
        return false;
    if (m.type == 1)
    {
        uint16_t model = 0xFFFF;
        if (!bs.Read(model) || !read_str8(bs, m.txd, sizeof(m.txd)) || !read_str8(bs, m.texture, sizeof(m.texture)) ||
            !bs.Read(m.color))
            return false;
        m.model = model == 0xFFFF || model > 20000 ? -1 : model;  // R5 FUNC_1001B070
        return true;
    }
    if (m.type == 2)
    {
        char text[2049] = "";
        if (!bs.Read(m.size) || !read_str8(bs, m.font, sizeof(m.font)) || !bs.Read(m.font_size) || !bs.Read(m.bold) ||
            !bs.Read(m.font_color) || !bs.Read(m.back_color) || !bs.Read(m.align) ||
            !stringCompressor->DecodeString(text, (int)sizeof(text) - 1, &bs))
            return false;
        m.text = text;
        return true;
    }
    return false;  // jenis tak dikenali: format strim tak diketahui, berhenti
}

void apply_material(uint16_t id, uint8_t index, const Material &m)
{
    if (!Objects[id].created)
        return;
    if (m.type == 1)
        game::object_material(id, index, m.model, m.txd, m.texture, m.color);
    else if (m.type == 2)
        TextPending.insert((uint32_t)id * MaterialSlots + index);  // dilukis dalam objects_process
}

void apply_materials(uint16_t id)
{
    for (auto it = Materials.lower_bound((uint32_t)id * MaterialSlots);
         it != Materials.end() && it->first < (uint32_t)(id + 1) * MaterialSlots; ++it)
        apply_material(id, (uint8_t)(it->first % MaterialSlots), it->second);
}

void forget_materials(uint16_t id)
{
    Materials.erase(Materials.lower_bound((uint32_t)id * MaterialSlots),
                    Materials.lower_bound((uint32_t)(id + 1) * MaterialSlots));
    TextPending.erase(TextPending.lower_bound((uint32_t)id * MaterialSlots),
                      TextPending.lower_bound((uint32_t)(id + 1) * MaterialSlots));
}

bool material_log_ok()
{
    if (MaterialLogs < MaxLogs)
    {
        MaterialLogs++;
        return true;
    }
    if (MaterialLogs == MaxLogs)
    {
        MaterialLogs++;
        mc_samp_log("object materials: more than %u messages this session, not logged any more", MaxLogs);
    }
    return false;
}

void log_material(const char *what, uint16_t id, uint8_t index, const Material &m)
{
    if (!material_log_ok())
        return;
    if (m.type == 1)
    {
        mc_samp_log("%s: id %u index %u: model %d, txd \"%s\", texture \"%s\", colour 0x%08X (ABGR)", what, (unsigned)id,
                    (unsigned)index, (int)m.model, m.txd, m.texture, (unsigned)m.color);
        return;
    }
    const std::string shown = json_cp1252(m.text.c_str(), 60);
    mc_samp_log("%s: id %u index %u: text %s (material size %u, font \"%s\" %u%s, colour 0x%08X, background "
                "0x%08X, align %u)",
                what, (unsigned)id, (unsigned)index, shown.c_str(), (unsigned)m.size, m.font, (unsigned)m.font_size,
                m.bold ? " bold" : "", (unsigned)m.font_color, (unsigned)m.back_color, (unsigned)m.align);
}

void place(uint16_t id, const Obj &o, const float speed[3], bool moving)
{
    if (!o.created)
        return;
    game::ObjectPose p;
    const ObjectAxes a = object_axes_from_quat(o.q);
    for (int i = 0; i < 3; i++)
    {
        p.pos[i] = o.pos[i];
        p.right[i] = a.right[i];
        p.forward[i] = a.forward[i];
        p.up[i] = a.up[i];
        p.speed[i] = speed[i];
    }
    game::object_place(id, p, moving);
    if (o.own_rotation)
        game::object_own_rotation(id, p);
}

bool try_create(uint16_t id, Obj &o)
{
    game::ObjectPose p;
    const ObjectAxes a = object_axes_from_quat(o.q);
    for (int i = 0; i < 3; i++)
    {
        p.pos[i] = o.pos[i];
        p.right[i] = a.right[i];
        p.forward[i] = a.forward[i];
        p.up[i] = a.up[i];
        p.speed[i] = 0.0f;
    }
    if (game::object_create(id, o.model, p))
    {
        // S12f: jarak lukis + kamera tembus dipasang setiap kali objek GTA dicipta (cipta semula / cuba lagi juga)
        if (o.draw > 0.0f)
            game::object_draw_distance(id, o.draw);
        if (o.no_camera)
            game::object_no_camera_collision(id);
        if (o.own_rotation)
            game::object_own_rotation(id, p);
        return true;
    }
    o.retry_ms = now_ms();
    return false;
}

// Gerakan ikut masa sejak mula: kedudukan di garis lurus (laju m/s), putaran slerp ikut pecahan jarak (client lama:
// slerpDelta = 1 - baki / jumlah). Sampai = tepat di sasaran, laju 0.
void advance(uint16_t id, Obj &o, uint32_t now)
{
    const float travelled = o.speed * (float)(uint32_t)(now - o.start_ms) / 1000.0f;
    if (travelled >= o.total)
    {
        o.moving = false;
        memcpy(o.pos, o.target, sizeof(o.pos));
        if (o.rotate)
        {
            memcpy(o.q, o.q_target, sizeof(o.q));
            memcpy(o.rot, o.target_rot, sizeof(o.rot));
            o.rot_known = true;
        }
        place(id, o, Zero, false);
        if (log_ok(MoveLogs, "MoveObject"))
            mc_samp_log("MoveObject: id %u reached (%.2f, %.2f, %.2f)%s", (unsigned)id, o.pos[0], o.pos[1], o.pos[2],
                        o.rotate ? " with its target rotation" : "");
        return;
    }
    const float f = travelled / o.total;
    float speed[3];
    for (int i = 0; i < 3; i++)
    {
        o.pos[i] = o.start[i] + (o.target[i] - o.start[i]) * f;
        speed[i] = (o.target[i] - o.start[i]) / o.total * o.speed;
    }
    if (o.rotate)
    {
        object_quat_slerp(o.q_start, o.q_target, f, o.q);
        o.rot_known = false;
    }
    place(id, o, speed, true);
}

// Mula semula gerakan dari kedudukan + putaran sekarang (SetObjectPosition / Rotation semasa bergerak).
void restart_move(Obj &o, uint32_t now)
{
    memcpy(o.start, o.pos, sizeof(o.start));
    memcpy(o.q_start, o.q, sizeof(o.q_start));
    o.total = distance3(o.start, o.target);
    o.start_ms = now;
}

void rpc_create_object(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF, vehicle = 0xFFFF, object = 0xFFFF;
    int32_t model = 0;
    float pos[3] = {}, rot[3] = {}, draw = 0.0f, offset[3] = {}, offset_rot[3] = {};
    uint8_t no_camera = 0, sync_rotation = 0, materials = 0;
    bool ok = bs.Read(id) && bs.Read(model) && bs.Read(pos[0]) && bs.Read(pos[1]) && bs.Read(pos[2]) &&
              bs.Read(rot[0]) && bs.Read(rot[1]) && bs.Read(rot[2]) && bs.Read(draw) && bs.Read(no_camera) &&
              bs.Read(vehicle) && bs.Read(object);
    const bool attached = vehicle != 0xFFFF || object != 0xFFFF;
    if (ok && attached)
        ok = bs.Read(offset[0]) && bs.Read(offset[1]) && bs.Read(offset[2]) && bs.Read(offset_rot[0]) &&
             bs.Read(offset_rot[1]) && bs.Read(offset_rot[2]) && bs.Read(sync_rotation);
    if (ok)
        bs.Read(materials);
    if (!ok || id >= MaxObjects || !world_position(pos))
    {
        if (log_ok(IgnoreLogs, "object RPC ignored"))
            mc_samp_log("CreateObject ignored: id %u, model %d (%s)", (unsigned)id, (int)model,
                        !ok ? "short packet" : id >= MaxObjects ? "id more than 1999" : "position not a number");
        return;
    }
    if (!finite3(rot))
        rot[0] = rot[1] = rot[2] = 0.0f;
    if (Objects[id].used)
    {
        if (Objects[id].created)
            game::object_destroy(id);
        surf_object_destroyed(id);
        forget_materials(id);
        Objects[id] = Obj();
        Count--;
        if (log_ok(CreateLogs, "CreateObject"))
            mc_samp_log("CreateObject: id %u already exists, old object removed first (like SA-MP)", (unsigned)id);
    }
    int32_t use = model;
    const int kind = game::object_model_kind(model);
    if (kind != 1)
    {
        use = game::object_model_kind(QuestionMark) == 1 ? QuestionMark : -1;
        if (log_ok(CreateLogs, "CreateObject"))
            mc_samp_log("CreateObject: id %u model %d %s, %s", (unsigned)id, (int)model,
                        kind == 2 ? "is a ped / vehicle model" : "has no model info",
                        use < 0 ? "question mark 18631 missing too, not created"
                                : "question mark 18631 instead (like SA-MP)");
        if (use < 0)
            return;
    }
    Obj &o = Objects[id];
    o = Obj();
    o.used = true;
    o.model = use;
    o.server_model = model;
    // S12f client lama UJI42: <= 0 / NaN = jarak model; had atas 20000 (jarak sebenar tetap dihad imbasan dunia GTA)
    o.draw = std::isfinite(draw) && draw > 0.0f ? (draw < 20000.0f ? draw : 20000.0f) : 0.0f;
    o.no_camera = no_camera != 0;
    memcpy(o.pos, pos, sizeof(o.pos));
    object_quat_from_axes(object_axes_from_degrees(rot[0], rot[1], rot[2]), o.q);
    memcpy(o.rot, rot, sizeof(o.rot));
    if (attached && finite3(offset) && finite3(offset_rot))
    {
        // R5 / client lama: kenderaan dulu bila kedua-dua ada; lekat dibuat setiap frame bila sasaran ada (objects_process)
        o.attach = vehicle != 0xFFFF ? game::AttachVehicle : game::AttachObject;
        o.attach_to = vehicle != 0xFFFF ? vehicle : object;
        o.own_rotation = vehicle == 0xFFFF && !sync_rotation;  // SA-MP PC: objek ke objek sahaja
        memcpy(o.offset, offset, sizeof(o.offset));
        memcpy(o.offset_rot, offset_rot, sizeof(o.offset_rot));
    }
    Count++;
    o.created = try_create(id, o);
    // S12d: semua bahan dalam CreateObject (client lama UJI42: [jenis][indeks][data] x bilangan, macam 0.3.7 / open.mp)
    forget_materials(id);
    for (unsigned i = 0; i < materials && i < (unsigned)MaterialSlots; i++)
    {
        uint8_t index = 0;
        Material m;
        if (!read_material(bs, index, m))
            break;
        if (index >= MaterialSlots)
            continue;
        if (m.type == 1 && strlen(m.txd) < 32 && strlen(m.texture) < 32)
            Materials[(uint32_t)id * MaterialSlots + index] = m;
        else if (m.type == 2 && strlen(m.font) < 32 && !m.text.empty())
            Materials[(uint32_t)id * MaterialSlots + index] = m;
        log_material("CreateObject material", id, index, m);
    }
    apply_materials(id);
    if (log_ok(CreateLogs, "CreateObject"))
    {
        mc_samp_log("CreateObject: id %u, model %d at (%.2f, %.2f, %.2f), rot (%.1f, %.1f, %.1f)%s (%u objects)",
                    (unsigned)id, (int)use, pos[0], pos[1], pos[2], rot[0], rot[1], rot[2],
                    o.created ? "" : ", GTA object pool full: trying again every 2 s", (unsigned)Count);
        char extra[160] = "";
        size_t n = 0;
        if (o.draw > 0.0f)
            n += snprintf(extra + n, sizeof(extra) - n, ", draw distance %.1f", o.draw);
        if (o.no_camera)
            n += snprintf(extra + n, sizeof(extra) - n, ", camera passes through (no camera collision)");
        if (n)
            mc_samp_log("CreateObject: id %u %s", (unsigned)id, extra + 2);
        if (o.attach)
            mc_samp_log("CreateObject: id %u attached to %s %u, offset (%.2f, %.2f, %.2f), rot (%.1f, %.1f, %.1f)%s",
                        (unsigned)id, AttachNames[o.attach], (unsigned)o.attach_to, offset[0], offset[1], offset[2],
                        offset_rot[0], offset_rot[1], offset_rot[2],
                        sync_rotation ? ", sync rotation" : o.own_rotation ? ", keeps its own rotation" : "");
    }
}

// SetObjectMaterial / SetObjectMaterialText / SetPlayerObject* (RPC 84): u16 id, satu bahan
void rpc_object_material(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    uint8_t index = 0;
    Material m;
    if (!bs.Read(id) || !read_material(bs, index, m))
        return;
    Obj *o = object_of(id, m.type == 2 ? "SetObjectMaterialText" : "SetObjectMaterial");
    if (!o || index >= MaterialSlots)
        return;
    if ((m.type == 1 && (strlen(m.txd) >= 32 || strlen(m.texture) >= 32)) || (m.type == 2 && m.text.empty()))
        return;  // R5: nama tekstur / fon >= 32 atau teks kosong = abai
    // client lama UJI42: bahan biasa ganti teks bahan pada indeks sama (dan sebaliknya)
    const uint32_t key = (uint32_t)id * MaterialSlots + index;
    Materials[key] = m;
    log_material(m.type == 2 ? "SetObjectMaterialText" : "SetObjectMaterial", id, index, m);
    if (m.type == 1)
        TextPending.erase(key);  // teks lama belum dilukis: tak dilukis lagi
    else if (o->created)
        game::object_material(id, index, -1, "", "", 0);  // bahan biasa lama dibuang dulu, teks dilukis sebingkai dua
    apply_material(id, index, m);
}

// S12f SetObjectNoCameraCol / SetPlayerObjectNoCameraCol (RPC 169, server SA-MP 0.3.7: u16 id). open.mp hantar
// CreateObject semula dengan bait kamera (bahagian CreateObject). Client lama ScrSetObjectNoCameraCol (UJI43).
void rpc_object_no_camera(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    if (!bs.Read(id) || id >= MaxObjects || !Objects[id].used)
    {
        if (log_ok(IgnoreLogs, "object RPC ignored"))
            mc_samp_log("SetObjectNoCameraCol ignored: id %u is not an object", (unsigned)id);
        return;
    }
    Obj &o = Objects[id];
    o.no_camera = true;
    if (o.created)
        game::object_no_camera_collision(id);
    if (log_ok(CameraLogs, "SetObjectNoCameraCol"))
        mc_samp_log("SetObjectNoCameraCol: id %u, camera passes through%s", (unsigned)id,
                    o.created ? "" : " (when the object is created)");
}

MaterialTextSpec spec_of(const Material &m)
{
    MaterialTextSpec s;
    s.size = m.size;
    s.font = m.font;
    s.font_size = m.font_size;
    s.bold = m.bold != 0;
    s.font_argb = m.font_color;
    s.back_argb = m.back_color;
    s.align = m.align;
    s.text = m.text;
    return s;
}

// S12e: paling banyak 2 teks bahan dilukis sebingkai (client lama); teks sama dengan tekstur sedia ada = dikongsi
void process_material_text()
{
    int drawn = 0, visits = 0;
    auto it = TextPending.begin();
    while (it != TextPending.end() && drawn < MaxTextPerFrame && visits < MaxTextVisits)
    {
        const uint32_t k = *it;
        it = TextPending.erase(it);
        ++visits;
        const uint16_t id = (uint16_t)(k / MaterialSlots);
        const unsigned index = k % MaterialSlots;
        const auto m = Materials.find(k);
        if (m == Materials.end() || m->second.type != 2 || id >= MaxObjects || !Objects[id].created)
            continue;
        const MaterialTextSpec spec = spec_of(m->second);
        const uint64_t key = material_text_key(spec);
        if (game::object_material_text_reuse(id, (int)index, key))
        {
            if (log_ok(TextLogs, "object material text"))
                mc_samp_log("object %u material %u: text texture shared (same text, font, size and colours as one "
                            "already drawn)",
                            (unsigned)id, index);
            continue;
        }
        drawn++;
        MaterialTextImage image;
        if (!material_text_render(spec, image))
        {
            if (log_ok(TextLogs, "object material text"))
                mc_samp_log("object %u material %u: text not drawn, no font file in the app", (unsigned)id, index);
            continue;
        }
        const bool ok = game::object_material_image(id, (int)index, key, image.width, image.height, image.rgba.data());
        if (!log_ok(TextLogs, "object material text"))
            continue;
        if (!material_text_size_valid(spec.size))
            mc_samp_log("object %u material %u: material size %u is not an SA-MP size, drawn as %dx%d", (unsigned)id,
                        index, (unsigned)spec.size, image.width, image.height);
        if (!ok)
            mc_samp_log("object %u material %u: text texture %dx%d could not be created", (unsigned)id, index,
                        image.width, image.height);
        else if (image.font_file.empty())
            mc_samp_log("object %u material %u: text drawn %dx%d, background only (font \"%s\" not on the phone)",
                        (unsigned)id, index, image.width, image.height, spec.font.c_str());
        else
            mc_samp_log("object %u material %u: text drawn %dx%d, font %s %.1f px, %d line(s), %d glyph(s), %s",
                        (unsigned)id, index, image.width, image.height, image.font_file.c_str(),
                        (double)image.pixel_size, image.lines, image.glyphs, material_text_placement(image).c_str());
    }
}

void rpc_attach_to_player(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF, player = 0xFFFF;
    float offset[3] = {}, rot[3] = {};
    if (!bs.Read(id) || !bs.Read(player) || !bs.Read(offset[0]) || !bs.Read(offset[1]) || !bs.Read(offset[2]) ||
        !bs.Read(rot[0]) || !bs.Read(rot[1]) || !bs.Read(rot[2]))
        return;
    Obj *o = object_of(id, "AttachObjectToPlayer");
    if (!o || !finite3(offset) || !finite3(rot))
        return;
    o->attach = game::AttachPlayer;
    o->attach_to = player;
    o->own_rotation = false;
    memcpy(o->offset, offset, sizeof(o->offset));
    memcpy(o->offset_rot, rot, sizeof(o->offset_rot));
    o->attached = false;
    o->moving = false;  // GTA letak objek ikut ped
    if (log_ok(AttachLogs, "object attach"))
        mc_samp_log("AttachObjectToPlayer: object %u to player %u%s, offset (%.2f, %.2f, %.2f), rot (%.1f, %.1f, %.1f)",
                    (unsigned)id, (unsigned)player, player == settings().my_id ? " (you)" : "", offset[0], offset[1],
                    offset[2], rot[0], rot[1], rot[2]);
}

// Lekat setiap frame bila sasaran ada (R5 CObject::Process: kenderaan / objek stream masuk kemudian = dilekat masa tu;
// GTA buang rujukan bila sasaran dibuang, jadi lekat semula bila ia kembali).
void process_attach(uint16_t id, Obj &o)
{
    const bool was = o.attached;
    o.attached = game::object_attach(id, o.attach, o.attach_to, o.attach == game::AttachPlayer &&
                                                                     o.attach_to == settings().my_id,
                                     o.offset, o.offset_rot);
    if (o.attached != was && log_ok(AttachLogs, "object attach"))
        mc_samp_log(o.attached ? "object %u attached to %s %u" : "object %u waits for %s %u (not in the game now)",
                    (unsigned)id, AttachNames[o.attach], (unsigned)o.attach_to);
}

void rpc_set_object_pos(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    float pos[3] = {};
    if (!bs.Read(id) || !bs.Read(pos[0]) || !bs.Read(pos[1]) || !bs.Read(pos[2]))
        return;
    Obj *o = object_of(id, "SetObjectPosition");
    if (!o || !world_position(pos) || object_edit_echo_position(id, pos))  // S13: gema kemas kini editor kita sendiri
        return;
    memcpy(o->pos, pos, sizeof(o->pos));
    if (o->moving)
        restart_move(*o, now_ms());  // R5 TeleportTo: gerakan diteruskan dari tempat baru
    place(id, *o, Zero, o->moving);
    if (log_ok(PlaceLogs, "SetObjectPosition / Rotation"))
        mc_samp_log("SetObjectPosition: id %u at (%.2f, %.2f, %.2f)%s", (unsigned)id, pos[0], pos[1], pos[2],
                    o->moving ? ", still moving to its target" : "");
}

void rpc_set_object_rot(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    float rot[3] = {};
    if (!bs.Read(id) || !bs.Read(rot[0]) || !bs.Read(rot[1]) || !bs.Read(rot[2]))
        return;
    Obj *o = object_of(id, "SetObjectRotation");
    if (!o || !finite3(rot) || object_edit_echo_rotation(id, rot))
        return;
    object_quat_from_axes(object_axes_from_degrees(rot[0], rot[1], rot[2]), o->q);
    memcpy(o->rot, rot, sizeof(o->rot));
    o->rot_known = true;
    if (o->moving && o->rotate)
        restart_move(*o, now_ms());  // putaran beransur ke sasaran dari putaran baru
    place(id, *o, Zero, o->moving);
    if (log_ok(PlaceLogs, "SetObjectPosition / Rotation"))
        mc_samp_log("SetObjectRotation: id %u to (%.1f, %.1f, %.1f)", (unsigned)id, rot[0], rot[1], rot[2]);
}

void rpc_destroy_object(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    if (!bs.Read(id))
        return;
    Obj *o = object_of(id, "DestroyObject");
    if (!o)
        return;
    if (o->created)
        game::object_destroy(id);
    surf_object_destroyed(id);
    forget_materials(id);
    *o = Obj();
    Count--;
    if (log_ok(DestroyLogs, "DestroyObject"))
        mc_samp_log("DestroyObject: id %u (%u objects left)", (unsigned)id, (unsigned)Count);
}

void rpc_move_object(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    float current[3] = {}, target[3] = {}, speed = 0.0f, rot[3] = {};
    if (!bs.Read(id) || !bs.Read(current[0]) || !bs.Read(current[1]) || !bs.Read(current[2]) || !bs.Read(target[0]) ||
        !bs.Read(target[1]) || !bs.Read(target[2]) || !bs.Read(speed) || !bs.Read(rot[0]) || !bs.Read(rot[1]) ||
        !bs.Read(rot[2]))
        return;
    Obj *o = object_of(id, "MoveObject");
    if (!o)
        return;
    if (object_edit_has(id))
    {
        // SA-MP PC: objek dalam editor tak ikut MoveObject. Skrip wiki panggil MoveObject setiap kemas kini editor:
        // kedudukan server lebih lama dari jari, objek akan tersentak ke belakang.
        if (log_ok(MoveLogs, "MoveObject"))
            mc_samp_log("MoveObject ignored: id %u is open in the object editor (like SA-MP)", (unsigned)id);
        return;
    }
    if (!world_position(target) || !std::isfinite(speed) || speed <= 0.0f)
    {
        if (log_ok(IgnoreLogs, "object RPC ignored"))
            mc_samp_log("MoveObject ignored: id %u, speed %.2f or target not usable", (unsigned)id, speed);
        return;
    }
    const uint32_t now = now_ms();
    // client lama 19 Nov: henti dulu (putaran sekarang kekal), letak di kedudukan semasa server, baru gerak
    o->moving = false;
    if (finite3(current) && std::fabs(current[0]) < MaxCoord && std::fabs(current[1]) < MaxCoord &&
        std::fabs(current[2]) < MaxCoord)
        memcpy(o->pos, current, sizeof(o->pos));
    memcpy(o->target, target, sizeof(o->target));
    o->speed = speed;
    o->rotate = finite3(rot) && rot[0] > NoRotation && rot[1] > NoRotation && rot[2] > NoRotation;
    restart_move(*o, now);
    if (o->rotate)
    {
        object_quat_from_axes(object_axes_from_degrees(rot[0], rot[1], rot[2]), o->q_target);
        memcpy(o->target_rot, rot, sizeof(o->target_rot));
    }
    else
        memcpy(o->q_target, o->q, sizeof(o->q_target));
    o->moving = true;
    if (log_ok(MoveLogs, "MoveObject"))
    {
        char turn[64] = "";
        if (o->rotate)
            snprintf(turn, sizeof(turn), ", turning to (%.1f, %.1f, %.1f)", rot[0], rot[1], rot[2]);
        mc_samp_log("MoveObject: id %u from (%.2f, %.2f, %.2f) to (%.2f, %.2f, %.2f) at %.2f m/s (%.1f s)%s",
                    (unsigned)id, o->pos[0], o->pos[1], o->pos[2], target[0], target[1], target[2], speed,
                    o->total / speed, turn);
    }
}

void rpc_stop_object(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    if (!bs.Read(id))
        return;
    Obj *o = object_of(id, "StopObject");
    if (!o)
        return;
    if (!o->moving)
    {
        if (log_ok(MoveLogs, "MoveObject"))
            mc_samp_log("StopObject: id %u was not moving", (unsigned)id);
        return;
    }
    advance(id, *o, now_ms());  // kedudukan tepat sekarang
    if (o->moving)
    {
        o->moving = false;
        place(id, *o, Zero, false);
    }
    if (log_ok(MoveLogs, "MoveObject"))
        mc_samp_log("StopObject: id %u stopped at (%.2f, %.2f, %.2f)", (unsigned)id, o->pos[0], o->pos[1], o->pos[2]);
}
}  // namespace

ObjectAxes object_axes_from_degrees(float rx, float ry, float rz)
{
    // CMatrix::SetRotate (Code/Maths/Matrix.cpp): xx yx zx = right, xy yy zy = forward, xz yz zz = up
    const float ax = rx * DegToRad, ay = ry * DegToRad, az = rz * DegToRad;
    const float cax = std::cos(ax), sax = std::sin(ax), cay = std::cos(ay), say = std::sin(ay);
    const float caz = std::cos(az), saz = std::sin(az);
    ObjectAxes a;
    a.right[0] = cay * caz - saz * sax * say;
    a.right[1] = cay * saz + caz * sax * say;
    a.right[2] = -cax * say;
    a.forward[0] = -saz * cax;
    a.forward[1] = cax * caz;
    a.forward[2] = sax;
    a.up[0] = say * caz + saz * sax * cay;
    a.up[1] = say * saz - caz * sax * cay;
    a.up[2] = cax * cay;
    return a;
}

void object_quat_from_axes(const ObjectAxes &a, float q[4])
{
    // matriks putaran: lajur 0 = right, 1 = forward, 2 = up (m[baris][lajur])
    const float m00 = a.right[0], m10 = a.right[1], m20 = a.right[2];
    const float m01 = a.forward[0], m11 = a.forward[1], m21 = a.forward[2];
    const float m02 = a.up[0], m12 = a.up[1], m22 = a.up[2];
    const float tr = m00 + m11 + m22;
    float x, y, z, w;
    if (tr > 0.0f)
    {
        const float s = std::sqrt(tr + 1.0f) * 2.0f;
        w = 0.25f * s;
        x = (m21 - m12) / s;
        y = (m02 - m20) / s;
        z = (m10 - m01) / s;
    }
    else if (m00 > m11 && m00 > m22)
    {
        const float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
        w = (m21 - m12) / s;
        x = 0.25f * s;
        y = (m01 + m10) / s;
        z = (m02 + m20) / s;
    }
    else if (m11 > m22)
    {
        const float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
        w = (m02 - m20) / s;
        x = (m01 + m10) / s;
        y = 0.25f * s;
        z = (m12 + m21) / s;
    }
    else
    {
        const float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
        w = (m10 - m01) / s;
        x = (m02 + m20) / s;
        y = (m12 + m21) / s;
        z = 0.25f * s;
    }
    const float len = std::sqrt(x * x + y * y + z * z + w * w);
    q[0] = x / len;
    q[1] = y / len;
    q[2] = z / len;
    q[3] = w / len;
}

ObjectAxes object_axes_from_quat(const float q[4])
{
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    ObjectAxes a;
    a.right[0] = 1.0f - 2.0f * (y * y + z * z);
    a.right[1] = 2.0f * (x * y + z * w);
    a.right[2] = 2.0f * (x * z - y * w);
    a.forward[0] = 2.0f * (x * y - z * w);
    a.forward[1] = 1.0f - 2.0f * (x * x + z * z);
    a.forward[2] = 2.0f * (y * z + x * w);
    a.up[0] = 2.0f * (x * z + y * w);
    a.up[1] = 2.0f * (y * z - x * w);
    a.up[2] = 1.0f - 2.0f * (x * x + y * y);
    return a;
}

void object_quat_slerp(const float a[4], const float b[4], float t, float out[4])
{
    float bb[4] = {b[0], b[1], b[2], b[3]};
    float dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    if (dot < 0.0f)  // laluan terpendek
    {
        dot = -dot;
        for (float &v : bb)
            v = -v;
    }
    float wa, wb;
    if (dot > 0.9995f)
    {
        wa = 1.0f - t;
        wb = t;
    }
    else
    {
        const float theta = std::acos(dot), s = std::sin(theta);
        wa = std::sin((1.0f - t) * theta) / s;
        wb = std::sin(t * theta) / s;
    }
    float len = 0.0f;
    for (int i = 0; i < 4; i++)
    {
        out[i] = wa * a[i] + wb * bb[i];
        len += out[i] * out[i];
    }
    len = std::sqrt(len);
    for (int i = 0; i < 4; i++)
        out[i] /= len;
}

void register_object_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrCreateObject, rpc_create_object);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetObjectPos, rpc_set_object_pos);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetObjectRotation, rpc_set_object_rot);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrDestroyObject, rpc_destroy_object);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrMoveObject, rpc_move_object);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrStopObject, rpc_stop_object);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrAttachObjectToPlayer, rpc_attach_to_player);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetObjectMaterial, rpc_object_material);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetObjectNoCameraCol, rpc_object_no_camera);
}

void objects_process()
{
    if (!Count)
        return;
    const uint32_t now = now_ms();
    for (int i = 0; i < MaxObjects; i++)
    {
        Obj &o = Objects[i];
        if (!o.used)
            continue;
        if (!o.created && (uint32_t)(now - o.retry_ms) >= RetryMs)
        {
            o.created = try_create((uint16_t)i, o);
            if (o.created)
                apply_materials((uint16_t)i);
            if (o.created && log_ok(CreateLogs, "CreateObject"))
                mc_samp_log("CreateObject: id %d created now (GTA object pool has space again)", i);
        }
        if (o.moving)
            advance((uint16_t)i, o, now);  // belum dicipta: keadaan tetap bergerak, place() langkau GTA
        if (o.attach && o.created)
            process_attach((uint16_t)i, o);
    }
    if (!TextPending.empty())
        process_material_text();
}

bool object_surfable(uint16_t id)
{
    // client lama CObject::AttachedToMovingEntity: bergerak (MoveObject), dilekat ke kenderaan, atau dilekat ke objek
    // yang bergerak. Objek diam = pemain berdiri biasa (tiada surfing dalam sync).
    if (id >= MaxObjects || !Objects[id].used || !Objects[id].created)
        return false;
    const Obj &o = Objects[id];
    if (o.attach == game::AttachVehicle)
        return true;
    if (o.attach == game::AttachObject)
        return o.attach_to < MaxObjects && Objects[o.attach_to].used && Objects[o.attach_to].moving;
    return o.moving;
}

void objects_reset()
{
    const size_t removed = Count;
    for (int i = 0; i < MaxObjects; i++)
    {
        if (Objects[i].used && Objects[i].created)
            game::object_destroy((uint16_t)i);
        if (Objects[i].used)
            surf_object_destroyed((uint16_t)i);
        Objects[i] = Obj();
    }
    Count = 0;
    Materials.clear();
    TextPending.clear();
    CreateLogs = PlaceLogs = MoveLogs = DestroyLogs = IgnoreLogs = AttachLogs = MaterialLogs = TextLogs = CameraLogs = 0;
    if (removed)
        mc_samp_log("objects: %u removed (disconnect / gmx)", (unsigned)removed);
}

size_t objects_count()
{
    return Count;
}

// ---- S13 edit objek (object_edit.cpp)

void object_degrees_from_axes(const ObjectAxes &a, float rot[3])
{
    // songsang object_axes_from_degrees: forward z = sin rx, right z = -cos rx sin ry, up z = cos rx cos ry,
    // forward x = -sin rz cos rx, forward y = cos rx cos rz
    const float sx = a.forward[2] < -1.0f ? -1.0f : a.forward[2] > 1.0f ? 1.0f : a.forward[2];
    rot[0] = std::asin(sx) / DegToRad;
    if (std::fabs(sx) > 0.99999f)
    {
        // hadapan tegak: ry + rz berkongsi satu paksi, semua diberi kepada rz
        rot[1] = 0.0f;
        rot[2] = std::atan2(a.right[1], a.right[0]) / DegToRad;
        return;
    }
    rot[1] = std::atan2(-a.right[2], a.up[2]) / DegToRad;
    rot[2] = std::atan2(-a.forward[0], a.forward[1]) / DegToRad;
}

bool object_state(uint16_t id, ObjectState &s)
{
    if (id >= MaxObjects || !Objects[id].used)
        return false;
    const Obj &o = Objects[id];
    s.model = o.model;
    s.server_model = o.server_model;
    s.created = o.created;
    s.attached = o.attach != game::AttachNone;
    memcpy(s.pos, o.pos, sizeof(s.pos));
    if (o.rot_known)
        memcpy(s.rot, o.rot, sizeof(s.rot));
    else
        object_degrees_from_axes(object_axes_from_quat(o.q), s.rot);
    return true;
}

void object_edit_place(uint16_t id, const float pos[3], const float rot[3])
{
    if (id >= MaxObjects || !Objects[id].used || !finite3(pos) || !finite3(rot))
        return;
    Obj &o = Objects[id];
    o.moving = false;  // MoveObject yang sedang jalan dihentikan: pemain sedang pegang objek ni
    memcpy(o.pos, pos, sizeof(o.pos));
    memcpy(o.rot, rot, sizeof(o.rot));
    o.rot_known = true;
    object_quat_from_axes(object_axes_from_degrees(rot[0], rot[1], rot[2]), o.q);
    place(id, o, Zero, false);
}
}  // namespace mcsamp
