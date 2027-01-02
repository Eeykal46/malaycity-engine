// C++, tools/fuzz_check/fuzz_check.cpp, Linux (tanpa GTA, tanpa server).
// Ujian fuzz teras SA-MP: RPC, paket sync, mesej UI, sentuhan + frame rawak diberi kepada teras yang sudah spawn, dengan
// AddressSanitizer + UndefinedBehaviorSanitizer. Server awam boleh hantar apa sahaja: tiada satu pun boleh jatuhkan
// client, baca / tulis luar memori, atau hantar JSON rosak ke mcui.
//
// Dua cara (build.sh dalam folder ni):
//   fuzz_check <corpus>      libFuzzer (clang -fsanitize=fuzzer): cari kes baru
//   fuzz_check fail ...      ulang kes yang disimpan (MC_FUZZ_REPLAY: g++ pun boleh, untuk CI)
//
// Bentuk input: ulangan [u8 jenis][u8 pilihan][u16 panjang][data]
//   jenis 0 = RPC (pilihan = nombor RPC), 1 = paket (pilihan = nombor paket), 2 = frame (pilihan x 16 ms), 3 = mesej
//   mcui (pilihan = nama mesej, data = args), 4 = sentuhan editor objek, 5 = perbuatan pemain sendiri (game palsu: naik
//   kereta, pandu, bidik, tembak, baling, bengkel mod ...)
// scenario.h (tools/spectate_check, tools/actor_check) guna fail ni sebagai "server + game palsu yang sudah bersambung"
// (MC_SCENARIO: tiada main; jam, log, paket dan RPC yang dihantar boleh dibaca).
#include "mc_samp.h"

#include "../../source/samp/core/audio_stream.h"
#include "../../source/samp/core/camera.h"
#include "../../source/samp/core/chat.h"
#include "../../source/samp/core/gang_zones.h"
#include "../../source/samp/core/labels.h"
#include "../../source/samp/core/local_player.h"
#include "../../source/samp/core/map_markers.h"
#include "../../source/samp/core/nametags.h"
#include "../../source/samp/core/network.h"
#include "../../source/samp/core/network_internal.h"
#include "../../source/samp/core/object_edit.h"
#include "../../source/samp/core/objects.h"
#include "../../source/samp/core/pickups.h"
#include "../../source/samp/core/remote_players.h"
#include "../../source/samp/core/samp_core.h"
#include "../../source/samp/core/textdraws.h"
#include "../../source/samp/core/world_bounds.h"

#include "RakNetworkFactory.h"
#include "StringCompressor.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

// ---------------------------------------------------------------- jam palsu
static int64_t FakeNow = 1000000000000ll;

namespace std
{
namespace chrono
{
inline namespace _V2
{
steady_clock::time_point steady_clock::now() noexcept
{
    return time_point(duration(FakeNow));
}
}  // namespace _V2
}  // namespace chrono
}  // namespace std

// tools/net_test/fake_game.cpp
void fake_walk(bool on);
void fake_stick_up(double duration);
void fake_attack();
void fake_aim(double duration, bool fire);
void fake_shot_by();
void fake_combat(const char *action);
void fake_hold(double duration);
void fake_carkeys(const char *spec);
void fake_turret(const char *spec);
void fake_anim(const char *spec);
void fake_swing();
void fake_driver_driveby(bool left);
void fake_vehicle_action(const char *action);
void fake_footkeys(const char *spec);
void fake_actor_action(const char *action);  // fake_actor.cpp

namespace
{
struct SentData
{
    int number;  // paket, atau 1000 + nombor RPC
    std::string data;
};
std::vector<std::string> *LogSink;
std::vector<SentData> *SentSink;

[[noreturn]] void broken(const char *what, const char *detail)
{
    fprintf(stderr, "FUZZ: %s: %s\n", what, detail);
    abort();
}

// ---------------------------------------------------------------- JSON ke mcui mesti sah
struct Json
{
    const unsigned char *p, *end;
    int depth = 0;

    void space()
    {
        while (p < end && (*p == ' ' || *p == '\n' || *p == '\t' || *p == '\r'))
            ++p;
    }
    bool text(const char *t)
    {
        const size_t n = strlen(t);
        if ((size_t)(end - p) < n || memcmp(p, t, n))
            return false;
        p += n;
        return true;
    }
    bool string()
    {
        if (p >= end || *p != '"')
            return false;
        ++p;
        while (p < end && *p != '"')
        {
            const unsigned char c = *p++;
            if (c < 0x20)
                return false;
            if (c == '\\')
            {
                if (p >= end)
                    return false;
                const unsigned char e = *p++;
                if (e == 'u')
                {
                    for (int i = 0; i < 4; i++, ++p)
                        if (p >= end || !isxdigit(*p))
                            return false;
                }
                else if (!strchr("\"\\/bfnrt", e))
                    return false;
            }
            else if (c >= 0x80)  // UTF-8
            {
                const int more = c >= 0xC2 && c <= 0xDF ? 1 : (c & 0xF0) == 0xE0 ? 2 : c >= 0xF0 && c <= 0xF4 ? 3 : -1;
                if (more < 0)
                    return false;
                for (int i = 0; i < more; i++, ++p)
                    if (p >= end || (*p & 0xC0) != 0x80)
                        return false;
            }
        }
        if (p >= end)
            return false;
        ++p;
        return true;
    }
    bool number()
    {
        const unsigned char *s = p;
        if (p < end && *p == '-')
            ++p;
        if (p >= end || !isdigit(*p))
            return false;
        while (p < end && isdigit(*p))
            ++p;
        if (p < end && *p == '.')
        {
            ++p;
            if (p >= end || !isdigit(*p))
                return false;
            while (p < end && isdigit(*p))
                ++p;
        }
        if (p < end && (*p == 'e' || *p == 'E'))
        {
            ++p;
            if (p < end && (*p == '+' || *p == '-'))
                ++p;
            if (p >= end || !isdigit(*p))
                return false;
            while (p < end && isdigit(*p))
                ++p;
        }
        return p > s;
    }
    bool value()
    {
        if (++depth > 32)
            return false;
        space();
        bool ok = false;
        if (p >= end)
            ok = false;
        else if (*p == '"')
            ok = string();
        else if (*p == '{' || *p == '[')
        {
            const bool object = *p == '{';
            const unsigned char close = object ? '}' : ']';
            ++p;
            space();
            if (p < end && *p == close)
            {
                ++p;
                ok = true;
            }
            else
                for (;;)
                {
                    space();
                    if (object)
                    {
                        if (!string())
                            break;
                        space();
                        if (!text(":"))
                            break;
                    }
                    if (!value())
                        break;
                    space();
                    if (p < end && *p == close)
                    {
                        ++p;
                        ok = true;
                        break;
                    }
                    if (!text(","))
                        break;
                }
        }
        else
            ok = text("true") || text("false") || text("null") || number();
        --depth;
        return ok;
    }
};

bool valid_json(const char *s)
{
    Json j{(const unsigned char *)s, (const unsigned char *)s + strlen(s)};
    if (!j.value())
        return false;
    j.space();
    return j.p == j.end;
}
}  // namespace

extern "C" void fake_bad_number(const char *function, float value)
{
    broken("the core gave a broken number to the game", (std::string(function) + ": " + std::to_string(value)).c_str());
}

// ---------------------------------------------------------------- fungsi platform
extern "C" void mc_samp_platform_log(const char *line)
{
    static const bool show = getenv("MC_FUZZ_LOG") != nullptr;
    if (show)
        fprintf(stderr, "%s\n", line);
    if (LogSink)
        LogSink->push_back(line);
}

extern "C" void mc_ui_send(const char *ev, const char *json)
{
    if (!ev || !*ev)
        broken("mcui message without a name", json ? json : "");
    if (json && *json && !valid_json(json))
        broken("mcui message is not valid JSON", (std::string(ev) + " " + json).c_str());
    if (LogSink)
        LogSink->push_back(std::string("UI ") + ev + " " + (json ? json : ""));
    // MC_FUZZ_UI=<fail>: setiap mesej (sekali sahaja) disimpan untuk check_ui.py (mcui sebenar dalam Chrome)
    static FILE *const file = getenv("MC_FUZZ_UI") ? fopen(getenv("MC_FUZZ_UI"), "a") : nullptr;
    static std::set<std::string> seen;
    if (file && strcmp(ev, "wfont"))
    {
        const std::string line = std::string("[\"") + ev + "\"," + (json && *json ? json : "null") + "]";
        if (seen.size() < 200000 && seen.insert(line).second)
            fprintf(file, "%s\n", line.c_str());
    }
}

extern "C" void mc_ui_show(int)
{
}

extern "C" int mc_samp_platform_data_path(const char *relative, char *out, size_t size)
{
    if (!relative || strstr(relative, ".."))
        return 0;
    const std::string full = std::string("/tmp/mc_fuzz_data/") + relative;
    for (size_t i = 1; i < full.size(); i++)
        if (full[i] == '/')
            mkdir(full.substr(0, i).c_str(), 0755);
    return snprintf(out, size, "%s", full.c_str()) < (int)size;
}

extern "C" void mc_samp_platform_quit(void)
{
}

extern "C" int mc_samp_platform_set_fps(int limit, int *paced)
{
    *paced = limit >= 60;
    return 60;
}

extern "C" void *mc_samp_platform_system_font(const char *, int, size_t *, int *, char *, size_t)  // telefon
{
    return nullptr;
}

extern "C" void *mc_samp_platform_load_asset(const char *path, size_t *size)
{
    const std::string full = std::string("source/ui/") + (path ? path : "");
    FILE *f = fopen(full.c_str(), "rb");
    if (!f)
        return nullptr;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    void *buf = n > 0 ? malloc((size_t)n) : nullptr;
    if (buf && fread(buf, 1, (size_t)n, f) == (size_t)n && size)
        *size = (size_t)n;
    fclose(f);
    return buf;
}

// ---------------------------------------------------------------- RakClient palsu
namespace
{
std::map<int, void (*)(RPCParameters *)> Handlers;  // ikut nombor RPC
std::deque<Packet *> Incoming;
std::map<int, unsigned> PacketsSent, RpcsSent;  // ikut nombor, untuk ringkasan ulangan

template <typename F> size_t slot_of(F member)
{
    // ABI Itanium: penunjuk fungsi maya = 1 + offset dalam jadual maya. ARM: offset sahaja, tanda "maya" dalam medan kedua
    size_t v[2] = {0, 0};
    memcpy(v, &member, sizeof(member));
#if defined(__arm__) || defined(__aarch64__)
    return v[0] / sizeof(void *);
#else
    return (v[0] - 1) / sizeof(void *);
#endif
}

intptr_t ignore_call(void *)
{
    return 0;
}

// server palsu: kaunter mesej RakNet, balas ping (atau diam), berapa kali disambung / diputus
RakNetStatisticsStruct Stats;
bool ServerAnswers = true;
unsigned Pings, Connects, Disconnects;
std::thread::id DisconnectedBy;
int LastPing = 65535;

RakNetStatisticsStruct *stats_call(void *)
{
    return &Stats;
}

void ping_call(void *)
{
    ++Pings;
    Stats.messagesReceived += ServerAnswers;
}

int last_ping_call(void *)
{
    return LastPing;
}

bool connect_call(void *, const char *, unsigned short, unsigned short, unsigned, int)
{
    ++Connects;
    return true;
}

void disconnect_call(void *, unsigned, unsigned char)
{
    ++Disconnects;
    DisconnectedBy = std::this_thread::get_id();
}

// Paket sync yang dihantar: saiz tepat (server buang / tendang paket pelik) dan semua float mesti nombor sebenar.
bool send_packet(void *, RakNet::BitStream *bs, PacketPriority, PacketReliability, char)
{
    struct Format
    {
        uint8_t id;
        int size;
        int from, floats;  // float pertama + bilangan berturutan
        int from2, floats2;
    };
    static const Format Formats[] = {
        {200, 64, 9, 11, 0, 0},  // pemandu: quaternion, kedudukan, laju, nyawa
        {203, 32, 2, 7, 0, 0},   // aim
        {205, 9, 0, 0, 0, 0},    // stats
        {206, 41, 4, 9, 0, 0},   // peluru
        {207, 69, 7, 7, 39, 6},  // on-foot: kedudukan, quaternion; laju, offset surf
        {209, 68, 4, 16, 0, 0},  // kenderaan kosong
        {210, 55, 3, 13, 0, 0},  // treler
        {211, 25, 13, 3, 0, 0},  // penumpang
        {212, 19, 7, 3, 0, 0},   // penonton: kedudukan kamera
    };
    const unsigned char *d = bs->GetData();
    const int size = bs->GetNumberOfBytesUsed();
    if (SentSink && size > 0)
        SentSink->push_back({d[0], std::string((const char *)d, (size_t)size)});
    for (const Format &f : Formats)
    {
        if (size < 1 || d[0] != f.id)
            continue;
        PacketsSent[f.id]++;
        if (size != f.size)
            broken("wrong size of an outgoing packet", (std::to_string(f.id) + ": " + std::to_string(size)).c_str());
        for (int i = 0; i < f.floats + f.floats2; i++)
        {
            const int at = i < f.floats ? f.from + i * 4 : f.from2 + (i - f.floats) * 4;
            float v;
            memcpy(&v, d + at, sizeof(v));
            if (!std::isfinite(v))
                broken("outgoing packet with a float that is not a number",
                       (std::to_string(f.id) + " offset " + std::to_string(at)).c_str());
        }
    }
    return true;
}

bool send_rpc_call(void *, int *id, RakNet::BitStream *bs)
{
    RpcsSent[*id]++;
    if (SentSink)
        SentSink->push_back({1000 + *id, bs ? std::string((const char *)bs->GetData(), (size_t)bs->GetNumberOfBytesUsed()) : ""});
    return true;
}

void register_rpc(void *, int *id, void (*handler)(RPCParameters *))
{
    Handlers[*id] = handler;
}

Packet *receive_packet(void *)
{
    if (Incoming.empty())
        return nullptr;
    Packet *p = Incoming.front();
    Incoming.pop_front();
    return p;
}

void free_packet(void *, Packet *p)
{
    free(p->data);
    delete p;
}

RakClientInterface *fake_client()
{
    static void *table[128];
    static void *object[1] = {table + 2};
    for (void *&f : table)
        f = (void *)&ignore_call;
    void **m = table + 2;
    typedef RakClientInterface K;
    m[slot_of(&K::RegisterAsRemoteProcedureCall)] = (void *)&register_rpc;
    m[slot_of(&K::Receive)] = (void *)&receive_packet;
    m[slot_of(&K::DeallocatePacket)] = (void *)&free_packet;
    m[slot_of(&K::Connect)] = (void *)&connect_call;
    m[slot_of(&K::Disconnect)] = (void *)&disconnect_call;
    m[slot_of(&K::GetStatistics)] = (void *)&stats_call;
    m[slot_of(static_cast<void (K::*)(void)>(&K::PingServer))] = (void *)&ping_call;
    m[slot_of(&K::GetLastPing)] = (void *)&last_ping_call;
    m[slot_of(static_cast<bool (K::*)(RakNet::BitStream *, PacketPriority, PacketReliability, char)>(&K::Send))] =
        (void *)&send_packet;
    m[slot_of(static_cast<bool (K::*)(int *, RakNet::BitStream *, PacketPriority, PacketReliability, char, bool,
                                      NetworkID, RakNet::BitStream *)>(&K::RPC))] = (void *)&send_rpc_call;
    return (RakClientInterface *)object;
}
}  // namespace

RakClientInterface *RakNetworkFactory::GetRakClientInterface(void)
{
    return fake_client();
}

// ---------------------------------------------------------------- satu langkah
namespace
{
void rpc(int number, const uint8_t *data, size_t size)
{
    const auto h = Handlers.find(number);
    if (h == Handlers.end())
        return;
    // salinan tepat saiznya: baca luar hujung data = AddressSanitizer nampak
    uint8_t *copy = size ? (uint8_t *)malloc(size) : nullptr;
    if (size)
        memcpy(copy, data, size);
    RPCParameters p = RPCParameters();
    p.input = copy;
    p.numberOfBitsOfData = (unsigned)size * 8;
    mc_samp_trace_rpc(number);
    h->second(&p);
    free(copy);
}

void rpc(int number, const RakNet::BitStream &bs)
{
    rpc(number, bs.GetData(), (size_t)bs.GetNumberOfBytesUsed());
}

void packet(uint8_t id, const uint8_t *data, size_t size)
{
    Packet *p = new Packet();
    p->length = (unsigned)size + 1;
    p->bitSize = p->length * 8;
    p->data = (unsigned char *)malloc(size + 1);
    p->data[0] = id;
    if (size)
        memcpy(p->data + 1, data, size);
    Incoming.push_back(p);
}

void frame(unsigned ms)
{
    FakeNow += (int64_t)ms * 1000000;
    mcsamp::process_ui();
    mcsamp::network_process();
    mcsamp::local_player_process();
    mcsamp::textdraws_process();
    mcsamp::objects_process();
    mcsamp::object_edit_process();
    mcsamp::pickups_process();
    mcsamp::map_markers_process();
    mcsamp::world_bounds_process();
    mcsamp::camera_follow();  // pintu #139 (awal CCamera::Process)
    // yang jambatan GTA minta setiap frame untuk melukis
    mcsamp::GizmoDraw gizmo;
    mcsamp::object_edit_draw(gizmo);
    if (mcsamp::Font *font = mcsamp::nametag_font(1170.0f))
    {
        mcsamp::TagDraw draw;
        const float scale = mcsamp::nametag_scale(1170.0f);
        for (uint16_t id = 0; id < 8; id++)
        {
            mcsamp::Nametag tag;
            if (mcsamp::nametag_of(id, tag))
                mcsamp::nametag_layout(*font, scale, 900.0f, 500.0f, tag, draw);
            mcsamp::ChatBubble b;
            if (mcsamp::chat_bubble(id, b))
                mcsamp::bubble_layout(*font, scale, 900.0f, 500.0f, b.text, b.rgba, draw);
        }
        for (const mcsamp::LabelSpot &s : mcsamp::labels_visible())
            mcsamp::label_layout(*font, scale, s.label->text.c_str(), s.label->color, draw);
    }
    for (const auto &it : mcsamp::gang_zones())
    {
        // radar 180 m di tempat spawn, dipusing ikut masa
        const mcsamp::GangZone &z = it.second;
        const float world[4][2] = {{z.x0, z.y0}, {z.x1, z.y0}, {z.x1, z.y1}, {z.x0, z.y1}};
        const float turn = (float)(FakeNow / 1000000 % 6283) / 1000.0f, c = std::cos(turn), s = std::sin(turn);
        float corner[4][2], polygon[8][2];
        for (int i = 0; i < 4; i++)
        {
            const float x = (world[i][0] - 1958.0f) / 180.0f, y = (world[i][1] - 1343.0f) / 180.0f;
            corner[i][0] = c * x + s * y;
            corner[i][1] = -s * x + c * y;
        }
        const int n = mcsamp::clip_to_radar(corner, polygon);
        for (int i = 0; i < n; i++)
            if (!(std::fabs(polygon[i][0]) < 1.001f) || !(std::fabs(polygon[i][1]) < 1.001f))
                broken("a gang zone leaves the radar", std::to_string(it.first).c_str());
    }
    if (!mcsamp::textdraws_hidden())
        for (int i = 0; i < mcsamp::MaxTextDraws; i++)
            if (const mcsamp::TextDraw *t = mcsamp::textdraw(i))
            {
                mcsamp::textdraw_layout(*t, 2532.0f, 1170.0f);
                mcsamp::textdraw_hit_rect(*t, 2532.0f, 1170.0f);
                std::string txd, texture;
                mcsamp::textdraw_sprite_name(t->text, txd, texture);
                mcsamp::textdraw_preview_plan(t->model, t->model < 312, t->model < 20000, true);
            }
}

const char *const UiEvents[] = {
    "ready",    "sb_open",  "sb_close", "sb_click", "dlg_resp", "sp_prev",  "sp_next",   "sp_spawn", "chat_send",
    "chat_open", "chat_close", "chat_bar", "key",   "kp_open",  "kp_close", "pseat",     "td_touch", "td_cancel",
    "oe_btn",   "so_cancel", "wfont_ok", "wfont_err", "unknown", "menu_row", "menu_exit", "hotkey",    "vkey",
    "menu_at",
};

// Papan kekunci + tetikus PC (mc_samp.h)
void pc_input(unsigned choice, float x, float y)
{
    static const char *const names[] = {"f4", "f7", "f9", "f10", "left", "right", "shift", "unknown"};
    const int down = choice >> 3 & 1;
    switch (choice >> 4 & 3)
    {
    case 0: mc_samp_key(names[choice & 7], down); break;
    case 1: mc_samp_pointer(x, y, down); break;
    case 2: mc_samp_voice_key(0x42 + (int)(choice & 7), down); break;
    default:
        if (choice & 1)
            mc_samp_leave();
        else
            mc_samp_note("Screenshot saved", choice & 2 ? "sa-mp-000.png" : nullptr);
    }
}

void player_action(unsigned choice)
{
    switch (choice % 27)
    {
    case 0: fake_vehicle_action("enter"); break;
    case 1: fake_vehicle_action("exit"); break;
    case 2: fake_vehicle_action("drive"); break;
    case 3: fake_vehicle_action("crash"); break;
    case 4: fake_vehicle_action("push"); break;
    case 5: fake_vehicle_action("modshop"); break;
    case 6: fake_aim(1.0, false); break;
    case 7: fake_aim(1.0, true); break;
    case 8: fake_hold(0.5); break;
    case 9: fake_swing(); break;
    case 10: fake_attack(); break;
    case 11: fake_stick_up(1.0); break;
    case 12: fake_shot_by(); break;
    case 13: fake_combat("hit"); break;
    case 14: fake_combat("miss"); break;
    case 15: fake_combat("hurt"); break;
    case 16: fake_combat("hitcar"); break;
    case 17: fake_driver_driveby(true); break;
    case 18: fake_driver_driveby(false); break;
    case 19: fake_carkeys("4:0.5"); break;    // KEY_FIRE
    case 20: fake_carkeys("1:0.5"); break;    // KEY_ACTION
    case 21: fake_turret("90:0.5"); break;
    case 22: fake_anim("PARACHUTE:PARA_float:1.0"); break;
    case 23: fake_footkeys("132:0.5"); break;  // tembak + bidik (penonton: 212)
    case 24: fake_actor_action("hit:5"); break;
    case 25: fake_actor_action("aim:5"); break;
    default: fake_walk((choice / 27) & 1); break;
    }
}

void init_game(int32_t rate = 30)  // ms antara dua sync: jalan kaki, kenderaan, senjata
{
    RakNet::BitStream bs;
    for (bool b : {true, false, false, false})
        bs.WriteCompressed(b);
    bs.Write(200.0f);
    bs.WriteCompressed(false);
    bs.Write(70.0f);
    for (bool b : {false, true, false})
        bs.WriteCompressed(b);
    bs.Write((int32_t)3);
    bs.Write((uint16_t)5);
    bs.WriteCompressed(true);
    bs.Write((int32_t)1);
    bs.Write((uint8_t)12);
    bs.Write((uint8_t)10);
    bs.Write(0.008f);
    bs.WriteCompressed(false);
    bs.Write((int32_t)0);
    bs.WriteCompressed(false);
    for (int32_t v : {rate, rate, rate, 10, 1})
        bs.Write(v);
    bs.Write((uint8_t)4);
    bs.Write("Test", 4);
    const std::vector<char> models(212, 0);
    bs.Write(models.data(), 212);
    bs.Write((int32_t)0);
    rpc(139, bs);
}

void server_join(uint16_t id, const char *name)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint32_t)0xFF8800FF);
    bs.Write((uint8_t)0);
    bs.Write((uint8_t)strlen(name));
    bs.Write(name, (int)strlen(name));
    rpc(137, bs);
}

void spawn_info(RakNet::BitStream &bs)
{
    bs.Write((uint8_t)255);
    bs.Write((int32_t)7);
    bs.Write((uint8_t)0);
    for (float v : {1958.0f, 1343.0f, 15.3f, 270.0f})
        bs.Write(v);
    for (int32_t v : {24, 31, 0, 50, 100, 0})
        bs.Write(v);
}

// Setiap input mula dari keadaan sama: sambungan lama putus (semua reset jalan), kemudian InitGame + spawn.
void start(int32_t rate = 30)
{
    packet(33 /* ID_CONNECTION_LOST */, nullptr, 0);
    frame(16);
    for (Packet *p : Incoming)
        free_packet(nullptr, p);
    Incoming.clear();
    init_game(rate);
    server_join(1, "Remote_A");
    server_join(2, "Remote_B");
    RakNet::BitStream bs;
    bs.Write((uint8_t)1);
    spawn_info(bs);
    rpc(128, bs);
    RakNet::BitStream world;  // Remote_A dalam strim
    world.Write((uint16_t)1);
    world.Write((uint8_t)255);
    world.Write((int32_t)7);
    for (float v : {1960.0f, 1343.0f, 15.3f, 0.0f})
        world.Write(v);
    world.Write((uint32_t)0xFF8800FF);
    world.Write((uint8_t)4);
    for (int i = 0; i < 11; i++)
        world.Write((uint16_t)999);
    rpc(32, world);
    frame(16);
    RakNet::BitStream spawn;
    spawn.Write((uint8_t)2);  // SpawnPlayer: spawn terus
    rpc(129, spawn);
    frame(16);
}
}  // namespace

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
    StringCompressor::AddReference();  // RakClient sebenar buat ni dalam pembina (teks dialog dimampat)
    mcsamp::audio_stream_test_threads(false);  // RPC 41 rawak: tiada sambungan keluar (data stream: stream_fuzz.cpp)
    remove("/tmp/mc_fuzz_data/SAMP/sa-mp.cfg");  // tetapan dari larian lepas
    mc_samp_setup(1, "Fuzz_A");
    mc_samp_server("127.0.0.1", 7777, "", "0.3.7");
    if (Handlers.size() < 105)
        broken("the core registered too few RPCs", std::to_string(Handlers.size()).c_str());
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    start();
    unsigned steps = 0;
    while (size >= 4 && ++steps <= 64)
    {
        const uint8_t kind = data[0] % 6, choice = data[1];
        size_t n = (size_t)(data[2] | (data[3] << 8));
        data += 4;
        size -= 4;
        if (n > size)
            n = size;
        switch (kind)
        {
        case 0:
            rpc(choice, data, n);
            break;
        case 1:
            packet(choice, data, n);
            break;
        case 2:
            frame(choice * 16u);
            n = 0;
            break;
        case 3:
            mc_ui_receive(UiEvents[choice % (sizeof(UiEvents) / sizeof(UiEvents[0]))],
                          std::string((const char *)data, n).c_str());
            break;
        case 5:
            player_action(choice);
            n = 0;
            break;
        default:
        {
            float xy[2] = {1266.0f, 585.0f};
            memcpy(xy, data, n < sizeof(xy) ? n : sizeof(xy));
            if (choice & 0x40)
                pc_input(choice, xy[0], xy[1]);
            else
                mcsamp::object_edit_touch(choice & 3, (choice & 4) != 0, xy[0], xy[1]);
            break;
        }
        }
        data += n;
        size -= n;
    }
    frame(16);
    frame(1200);
    static const int null_file = open("/dev/null", O_WRONLY);
    mc_samp_crash_report(null_file);
    return 0;
}

#if defined(MC_FUZZ_REPLAY) && !defined(MC_SCENARIO)
int main(int argc, char **argv)
{
    LLVMFuzzerInitialize(&argc, &argv);
    for (int i = 1; i < argc; i++)
    {
        FILE *f = fopen(argv[i], "rb");
        if (!f)
        {
            fprintf(stderr, "cannot open %s\n", argv[i]);
            return 2;
        }
        std::vector<uint8_t> data;
        uint8_t chunk[4096];
        size_t n;
        while ((n = fread(chunk, 1, sizeof(chunk), f)) > 0)
            data.insert(data.end(), chunk, chunk + n);
        fclose(f);
        LLVMFuzzerTestOneInput(data.data(), data.size());
    }
    for (const auto &p : PacketsSent)
        printf("sent packet %d x%u\n", p.first, p.second);
    for (const auto &p : RpcsSent)
        printf("sent RPC %d x%u\n", p.first, p.second);
    printf("fuzz replay: %d inputs, 0 problems\n", argc - 1);
    return 0;
}
#endif
