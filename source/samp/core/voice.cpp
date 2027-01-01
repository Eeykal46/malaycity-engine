// C++, source/samp/core/voice.cpp, semua platform. Lihat voice.h.
#include "voice.h"

#include "client_settings.h"
#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "samp_core.h"
#include "talk_button.h"
#include "text.h"
#include "voice_sound.h"

#include "svplus_mobile.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

namespace mcsamp
{
namespace
{
constexpr uint16_t FirstPlusControl = 100;  // jenis kawalan 100 ke atas: hanya server SampVoice Plus
constexpr uint32_t Interval = 250;          // nama pemain + senarai penutur (client Android lama)
constexpr uint32_t MaxSpeakers = 8;         // dalam pulau mcui (client Android lama)
constexpr uint32_t NoVoiceWait = 10000;     // bersambung selama ni tanpa maklumat server voice = server tiada plugin
constexpr uint32_t ReportInterval = 30000;
constexpr uint32_t MicrophoneHold = 10000;  // mikrofon ditutup selepas senyap selama ni (membukanya semula ambil masa)
constexpr uint32_t FrameGap = 1000;         // app di latar belakang atau game tersekat: teras lepaskan semua kekunci, kita pun
constexpr uint8_t DefaultTalkKey = 0x42;    // B: kekunci bercakap biasa skrip SampVoice, dan satu-satunya dalam client Android lama
constexpr int LogBurst = 80;                // log teras: sebanyak ni sekali gus, kemudian satu setiap LogRefillMs
constexpr int64_t LogRefillMs = 1000;

svp_session_t *Session;
bool Failed;             // teras tak boleh dimulakan: voice mati, game jalan macam biasa
bool Joined, PlusServer;
bool ServerReported, ReadyReported;
uint32_t JoinTime, LastInterval, LastReport, ReportedMs;
uint32_t KeysDown[8];  // satu bit setiap kekunci
uint32_t TalkTime;
bool MicrophoneOn;
bool AskedForRecording;  // server minta rakam terus (SvStartRecord): pemain ditanya sekali sahaja
TalkButton Talk;
uint8_t TalkKey;         // kekunci yang butang TALK sedang tekan, 0 = tiada
bool TalkAsked;          // butang TALK sudah buka soalan kebenaran mikrofon
uint32_t LastFrame;
int MicSent;
std::string TalkSent;
char Names[MaxPlayers][MaxPlayerName + 1];
std::string SpeakersSent = "[]";

int64_t clock_ms()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Alamat IPv4 dan kunci sesi voice dalam log teras tak masuk log kita.
std::string without_address(const char *text)
{
    std::string out;
    for (const char *p = text; *p;)
    {
        const char *q = p;
        int parts = 0;
        while (parts < 4 && *q >= '0' && *q <= '9')
        {
            while (*q >= '0' && *q <= '9')
                ++q;
            if (++parts < 4 && *q == '.' && q[1] >= '0' && q[1] <= '9')
                ++q;
            else
                break;
        }
        if (parts == 4)
        {
            out += "(server)";
            p = q;
        }
        else if (!strncmp(p, "key=0x", 6))
        {
            out += "key=(hidden)";
            for (p += 6; (*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'F') || (*p >= 'a' && *p <= 'f');)
                ++p;
        }
        else if (q > p)
        {
            out.append(p, q);
            p = q;
        }
        else
            out += *p++;
    }
    return out;
}

void log_line(void *, int32_t level, const char *message)  // mana-mana thread
{
    static std::mutex &lock = *new std::mutex;
    static int room = LogBurst, skipped = 0;
    static int64_t refilled = 0;
    // "Bound to mobile BASS library": pustaka kita, bukan BASS. "join payload": voice_join log sendiri, tanpa alamat server
    if (!message || strstr(message, "BASS library") || strstr(message, "join payload"))
        return;
    int missed = 0;
    {
        std::lock_guard<std::mutex> hold(lock);
        const int64_t now = clock_ms();
        if (const int64_t more = (now - refilled) / LogRefillMs)
        {
            room = (int)std::min<int64_t>(LogBurst, room + more);
            refilled = now;
        }
        if (level < SVP_LOG_WARN && room <= 0)
        {
            ++skipped;
            return;
        }
        room -= room > 0 ? 1 : 0;
        std::swap(missed, skipped);
    }
    if (missed)
        mc_samp_log("voice: (%d lines not shown)", missed);
    if (!strncmp(message, "[sv+:", 5) && strlen(message) > 10)  // "[sv+:INF] "
        message += 10;
    mc_samp_log("voice%s: %s", level == SVP_LOG_ERROR ? " ERROR" : level == SVP_LOG_WARN ? " warning" : "",
                without_address(message).c_str());
}

void send_control(void *, const uint8_t *bytes, uint32_t size)
{
    RakNet::BitStream bs;
    bs.Write((const char *)bytes, (int)size);
    send_packet(bs, RELIABLE, 0);
}

int32_t get_camera(void *, float pos[3], float front[3], float up[3])
{
    game::CameraPose c;
    game::camera_pose(c);
    std::copy(c.pos, c.pos + 3, pos);
    std::copy(c.forward, c.forward + 3, front);
    std::copy(c.up, c.up + 3, up);
    return 1;
}

int32_t get_ped(void *, float pos[3])
{
    return game::ped_position(pos);
}

int32_t get_player(void *, uint16_t id, float pos[3])
{
    return id == settings().my_id ? game::ped_position(pos) : game::voice_player(id, pos);
}

int32_t get_vehicle(void *, uint16_t id, float pos[3])
{
    static const float centre[3] = {0.0f, 0.0f, 0.0f};
    return game::vehicle_point(id, centre, pos);
}

int32_t get_object(void *, uint16_t id, float pos[3])
{
    game::ObjectPose pose;
    if (!game::object_pose(id, pose))
        return 0;
    std::copy(pose.pos, pose.pos + 3, pos);
    return 1;
}

int32_t in_vehicle(void *, uint16_t id)
{
    game::LocalVehicle v;
    return game::local_vehicle(v) && v.in_vehicle && v.id == id;
}

// Server Plus boleh minta suara di balik dinding diredam. Suara yang melekat pada objek: objek tu sendiri tak dikira dinding.
int32_t is_clear(void *, const float from[3], const float to[3], uint16_t ignore_object)
{
    return ignore_object == SVP_INVALID_OBJECT_ID ? game::sight_clear(from, to) : game::line_clear(from, to);
}

void *sound_function(void *, const char *name)
{
    return voice_sound_function(name);
}

int32_t decode_text(void *, const uint8_t *raw, uint32_t length, char *out, uint32_t size)
{
    const std::string text = utf8_cp1252(std::string((const char *)raw, length).c_str());
    if (!size || text.size() >= size)
        return 0;
    memcpy(out, text.c_str(), text.size() + 1);
    return 1;
}

bool open()
{
    if (Session || Failed)
        return Session != nullptr;
    svp_host_t host = {};
    host.struct_size = sizeof(host);
    host.send_control = send_control;
    host.get_camera = get_camera;
    host.get_local_ped_position = get_ped;
    host.get_player_position = get_player;
    host.get_vehicle_position = get_vehicle;
    host.get_object_position = get_object;
    host.is_local_in_vehicle = in_vehicle;
    host.is_line_of_sight_clear = is_clear;
    host.get_bass_proc = sound_function;
    host.decode_text = decode_text;
    host.log = log_line;
    const ClientSettings &player = client_settings();
    svp_config_t config = {};  // selain tetapan pemain: lalai plugin PC
    config.struct_size = sizeof(config);
    config.sound_enable = config.micro_enable = player.voice_chat;
    config.sound_volume = player.voices_volume;
    config.local_volume = config.global_volume = 100;
    config.micro_gain = player.microphone_volume;
    config.micro_noise_suppress = 1;
    config.talk_mode = SVP_TALK_MODE_PUSH_TO_TALK;
    config.loud_guard = 1;
    config.voice_activation_sensitivity = 50;
    config.voice_activation_hold_ms = 3000;
    config.ptt_release_delay_ms = 500;
    game::voice_output(voice_sound_mix);
    const svp_result_t result = svp_create(&host, &config, &Session);
    if (result != SVP_OK)
    {
        Failed = true;
        Session = nullptr;
        mc_samp_log("voice ERROR: the voice core did not start (%d), no voice chat in this run", (int)result);
        return false;
    }
    const unsigned version = svp_get_version();
    mc_samp_log("voice: SampVoice Plus core %u.%u.%u started, voices %d%%, microphone %d%%%s", version / 10000, version / 100 % 100, version % 100,
                player.voices_volume, player.microphone_volume, player.voice_chat ? "" : ", turned OFF in the settings");
    return true;
}

void send_names()
{
    for (int i = 0; i < MaxPlayers; ++i)
    {
        const Player &p = player(i);
        const char *name = p.present ? p.name : "";
        if (!strcmp(name, Names[i]))
            continue;
        strcpy(Names[i], name);
        if (name[0])
            svp_set_player_name(Session, (uint16_t)i, name);
        else
            svp_clear_player(Session, (uint16_t)i);
    }
}

// mcui "spk": [[id, nama, nama saluran, "RRGGBB"], ...], sama dengan client Android lama
void send_speakers()
{
    static svp_speaker_info_t list[MaxSpeakers];
    list[0].struct_size = sizeof(list[0]);
    uint32_t count = 0;
    std::string j = "[";
    if (svp_get_speakers(Session, list, MaxSpeakers, &count) == SVP_OK)
        for (uint32_t i = 0; i < std::min(count, MaxSpeakers); ++i)
        {
            const svp_speaker_info_t &s = list[i];
            if (s.blocked)
                continue;
            // warna saluran: 3.1 0xAABBGGRR (ImGui plugin PC), Plus 0xAARRGGBB
            const unsigned c = s.stream_color, rgb = PlusServer ? c & 0xFFFFFF : (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF);
            char color[8];
            snprintf(color, sizeof(color), "%06X", rgb);
            j += (j.size() > 1 ? ",[" : "[") + std::to_string(s.player_id) + "," + json_utf8(s.player_name) + "," +
                 json_utf8(s.stream_name) + ",\"" + (c ? color : "") + "\"]";
        }
    j += "]";
    if (j == SpeakersSent)
        return;
    SpeakersSent = j;
    mc_ui_send("spk", j.c_str());
}

bool key_down()
{
    for (uint32_t keys : KeysDown)
        if (keys)
            return true;
    return false;
}

void note(const char *kind, const char *title, const char *more)
{
    ui_note(kind, title, more, 4500);
}

bool registered(uint8_t key)  // server daftar kekunci ni (SvAddKey)
{
    uint8_t keys[32];
    uint32_t count = 0;
    if (!Session || !client_settings().voice_chat || svp_get_keys(Session, keys, sizeof(keys), &count, nullptr) != SVP_OK)
        return false;
    const uint8_t *const end = keys + std::min<uint32_t>(count, sizeof(keys));
    return std::find((const uint8_t *)keys, end, key) != end;
}

uint8_t talk_key()  // 0 = server tak daftar kekunci bercakap, atau pemain matikan voice chat
{
    uint8_t keys[32];
    uint32_t count = 0;
    if (!client_settings().voice_chat || svp_get_keys(Session, keys, sizeof(keys), &count, nullptr) != SVP_OK)
        return 0;
    count = std::min<uint32_t>(count, sizeof(keys));
    if (std::find(keys, keys + count, DefaultTalkKey) != keys + count)
        return DefaultTalkKey;
    return count ? keys[0] : 0;
}

bool muted_by_server()
{
    svp_status_t s;
    s.struct_size = sizeof(s);
    return svp_get_status(Session, &s) == SVP_OK && s.server_muted;
}

void send_microphone()  // pulau mcui: 0 = diam, 1 = bercakap, 2 = dikunci selama t saat
{
    const int now = Talk.locked() ? 2 : Talk.talking() || (Joined && key_down() && !muted_by_server()) ? 1 : 0;
    if (now == MicSent)
        return;
    MicSent = now;
    char j[48];
    snprintf(j, sizeof(j), "{\"st\":%d,\"t\":%u}", now, (unsigned)Talk.locked_for((uint32_t)clock_ms()) / 1000);
    mc_ui_send("mic", j);
}

void talk_process(uint32_t now)
{
    if (now - LastFrame > FrameGap)
        MicrophoneOn = false;  // dan mikrofon tak dibuka semula sendiri bila pemain balik
    if (now - LastFrame > FrameGap || !Joined || game::menu_open())
        Talk.release();
    LastFrame = now;
    Talk.tick((uint32_t)clock_ms());
    if (Talk.talking() != (TalkKey != 0))
    {
        const uint8_t key = TalkKey ? TalkKey : talk_key();
        if (key)
            voice_key(key, !TalkKey);
        else
            Talk.release();
        TalkKey = TalkKey ? 0 : key;
    }
    send_microphone();
}

// mcui "tk": butang TALK nampak (v), bertanda pangkah (x) kalau server bisukan kita atau telefon tak benarkan mikrofon; k = kod Windows
// kekunci bercakap (senarai kekunci F1 PC)
void send_talk(const svp_status_t &s)
{
    const bool visible = Joined && s.voice_ready && game::microphone_present() && talk_key();
    bool crossed = false;
    if (visible)
    {
        const game::MicrophonePermission permission = game::microphone_permission();
        crossed = s.server_muted || permission == game::MicrophonePermission::Denied;
        if (TalkAsked && permission == game::MicrophonePermission::Allowed)
        {
            TalkAsked = false;
            note("ok", "Microphone ready", "hold to talk, tap twice to lock");
        }
    }
    char j[48];
    snprintf(j, sizeof(j), "{\"v\":%d,\"x\":%d,\"k\":%d}", visible, crossed, visible ? talk_key() : 0);
    if (TalkSent == j)
        return;
    TalkSent = j;
    mc_ui_send("tk", j);
}

void microphone(uint32_t now, bool transmitting)
{
    using Permission = game::MicrophonePermission;
    const bool talking = transmitting || key_down();
    const Permission permission = talking ? game::microphone_permission() : Permission::Allowed;
    if (permission != Permission::Allowed)
    {
        if (permission == Permission::NotAsked && !AskedForRecording)
            game::microphone_ask();
        AskedForRecording = true;
        MicrophoneOn = false;
    }
    else if (talking)
    {
        TalkTime = now;
        MicrophoneOn = true;
    }
    else if (MicrophoneOn && now - TalkTime >= MicrophoneHold)
        MicrophoneOn = false;
    voice_sound_microphone(MicrophoneOn && Joined);
}

void report(uint32_t now, const svp_status_t &s)
{
    if (s.voice_ready && !ReadyReported)
    {
        ReadyReported = ServerReported = true;
        LastReport = now;
        mc_samp_log("voice: ready, %s server, sound device %s", PlusServer ? "SampVoice Plus" : "SampVoice 3.1",
                    s.audio_ready ? "running" : "NOT running yet");
    }
    else if (!ServerReported && (int32_t)(now - JoinTime) >= (int32_t)NoVoiceWait)  // JoinTime boleh lebih baru dari awal frame ni
    {
        ServerReported = true;
        if (!s.server_has_voice)
            mc_samp_log("voice: this server has no voice chat (no SampVoice plugin)");
    }
    if (now - LastReport < ReportInterval)
        return;
    LastReport = now;
    const VoiceSoundStatus sound = voice_sound_status();
    if (sound.mixed_ms == ReportedMs)
        return;
    mc_samp_log("voice: %.1f s of voices played in the last %u s, peak %d%%, %d voices now%s", (sound.mixed_ms - ReportedMs) / 1000.0f,
                (unsigned)(ReportInterval / 1000), sound.peak * 100 / 32768, sound.playing, s.audio_ready ? "" : ", sound device NOT running");
    ReportedMs = sound.mixed_ms;
}
}  // namespace

void voice_join(RakNet::BitStream &join, uint32_t address, uint16_t port)
{
    if (!open())
        return;
    voice_disconnected();
    uint8_t data[SVP_JOIN_PAYLOAD_SIZE];
    uint32_t size = 0;
    const svp_result_t result = svp_build_join_payload(Session, "", address, port, data, sizeof(data), &size);
    if (result != SVP_OK || size > sizeof(data))
    {
        mc_samp_log("voice ERROR: no join data (%d)", (int)result);
        return;
    }
    join.Write((const char *)data, (int)size);
    svp_set_connected(Session, 1);
    Joined = true;
    PlusServer = ServerReported = ReadyReported = false;
    JoinTime = (uint32_t)clock_ms();
    mc_samp_log("voice: SampVoice mark added to ClientJoin (protocol %u, microphone %s)", (unsigned)data[4], data[5] ? "yes" : "no");
}

void voice_disconnected()
{
    if (!Joined)
        return;
    Joined = false;
    svp_set_connected(Session, 0);
}

void voice_key(uint8_t key, bool down)
{
    uint32_t &keys = KeysDown[key / 32];
    keys = down ? keys | 1u << key % 32 : keys & ~(1u << key % 32);
    if (!Session)
        return;
    svp_set_key_state(Session, key, down);
    if (down && Joined)
        voice_sound_microphone(true);  // terus, tanpa tunggu selang seterusnya
}

void voice_keyboard_key(uint8_t key, bool down)
{
    const bool held = KeysDown[key / 32] >> key % 32 & 1;
    if (down == held || (down && (!Joined || !registered(key))))
        return;
    voice_key(key, down);
    if (down && muted_by_server())
        note("warn", "Microphone off", "the server muted you");
}

void voice_talk(bool down, uint32_t ago)
{
    const uint32_t when = (uint32_t)clock_ms() - ago;
    if (!down)
    {
        Talk.up(when);
        return;
    }
    if (!Joined || !talk_key())
        return;
    const game::MicrophonePermission permission = game::microphone_permission();
    if (permission == game::MicrophonePermission::Allowed)
    {
        Talk.down(when);
        return;
    }
    // Android tanya sekali lagi kalau pemain tolak sekali sahaja; selepas tu, dan di iPhone, hanya dalam tetapan telefon
    game::microphone_ask();
    if (permission == game::MicrophonePermission::Denied)
        note("warn", "Microphone blocked", "allow it in the phone settings");
    TalkAsked = true;
}

void voice_packet(const uint8_t *data, size_t size)
{
    if (!Joined)
        return;
    if (size >= 3 && (data[1] | data[2] << 8) >= FirstPlusControl)
        PlusServer = true;
    svp_on_control_packet(Session, data, (uint32_t)size, nullptr);
}

void voice_process(uint32_t now)
{
    if (!Session)
        return;
    const bool due = now - LastInterval >= Interval;
    if (due)
        send_names();
    talk_process(now);
    svp_frame(Session);
    if (!due)
        return;
    LastInterval = now;
    send_speakers();
    svp_status_t s;
    s.struct_size = sizeof(s);
    if (svp_get_status(Session, &s) != SVP_OK)
        return;
    send_talk(s);
    microphone(now, s.transmitting != 0);
    if (Joined)
        report(now, s);
}

void voice_resend_ui()
{
    if (SpeakersSent != "[]")
        mc_ui_send("spk", SpeakersSent.c_str());
    if (!TalkSent.empty())
        mc_ui_send("tk", TalkSent.c_str());
    if (MicSent)
    {
        MicSent = 0;
        send_microphone();
    }
}
}  // namespace mcsamp
