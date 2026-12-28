// C++20, tools/voice_check/voice_packets.cpp, Linux (tools/voice_check/packets.sh, CI kerja "fuzz").
// Server voice palsu yang jahat: teras SampVoice Plus sebenar + pencampur kita + opus terima paket kawalan 222 dan datagram suara yang
// sah, dipotong, dipanjangkan, bit terbalik, nombor NaN / gila, aliran yang tak wujud, putus dan sambung semula di tengah cakap, dengan
// AddressSanitizer + UndefinedBehaviorSanitizer. Server awam boleh hantar apa sahaja: app tak boleh crash atau berhenti menjawab.
//
//   voice_packets <saat> [benih]      keluar 0 = tamat tanpa masalah dan suara sah masih kedengaran selepas semua tu
#include "svplus_mobile.h"
#include "voice_sound.h"

#include <opus.h>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

using Bytes = std::vector<uint8_t>;

namespace
{
std::mt19937 Rng;
uint32_t pick(uint32_t n) { return std::uniform_int_distribution<uint32_t>(0, n - 1)(Rng); }
uint32_t any() { return (uint32_t)Rng(); }  // Rng() sendiri 64-bit di Linux

constexpr uint32_t Key = 0x1234ABCD;
int Server = -1;
sockaddr_in Client{};
std::atomic<int> Peak{0};
std::atomic<long> Lines{0};
std::vector<Bytes> Speech;  // paket opus sah

template <typename T>
void add(Bytes &b, T v)
{
    const auto *p = reinterpret_cast<const uint8_t *>(&v);
    b.insert(b.end(), p, p + sizeof(v));
}

float number()
{
    static const float odd[] = {0.0f, -0.0f, 1.0f, -1.0f, 0.4f, 40.0f, 1e-30f, 3e38f, -3e38f, NAN, INFINITY, -INFINITY, 48000.0f, 100.0f, 65536.0f};
    return pick(3) ? odd[pick(sizeof(odd) / sizeof(odd[0]))] : std::uniform_real_distribution<float>(-3000.0f, 3000.0f)(Rng);
}

uint32_t stream() { return pick(20) ? 1 + pick(6) : any(); }

void name(Bytes &b)
{
    for (uint32_t n = pick(8) ? pick(24) : pick(600); n; --n)
        b.push_back((uint8_t)(pick(6) ? 'a' + pick(26) : pick(256)));
    if (pick(5))
        b.push_back(0);
}

Bytes control(uint16_t type, const Bytes &data)
{
    Bytes b{222};
    add(b, type);
    add(b, (uint16_t)data.size());
    b.insert(b.end(), data.begin(), data.end());
    return b;
}

uint16_t server_port()
{
    sockaddr_in a{};
    socklen_t n = sizeof(a);
    getsockname(Server, (sockaddr *)&a, &n);
    return ntohs(a.sin_port);
}

Bytes valid(uint16_t type)
{
    Bytes b;
    switch (type)
    {
    case 0:
        add(b, pick(30) ? Key : any());
        add(b, pick(30) ? server_port() : (uint16_t)any());
        break;
    case 1:
        add(b, pick(2) ? 24000u : any());
        add(b, (uint8_t)(pick(8) == 0));
        break;
    case 6: case 7:
        add(b, (uint8_t)pick(256));
        break;
    case 9:
        add(b, stream());
        add(b, any());
        name(b);
        break;
    case 10:
        add(b, stream());
        for (int i = 0; i < 4; ++i)
            add(b, number());
        add(b, any());
        name(b);
        break;
    case 11: case 12: case 13:
        add(b, stream());
        add(b, number());
        add(b, pick(6) ? pick(1100) : any());
        add(b, any());
        name(b);
        break;
    case 14:
        add(b, stream());
        add(b, number());
        break;
    case 15:
        add(b, stream());
        for (int i = 0; i < 3; ++i)
            add(b, number());
        break;
    case 16:
        add(b, stream());
        break;
    case 19:
        add(b, stream());
        add(b, pick(4) ? 1 + pick(8) : any());
        add(b, number());
        break;
    case 20:
        add(b, stream());
        add(b, 1 + pick(8));
        add(b, number());
        add(b, number());
        add(b, pick(4) ? pick(5000) : any());
        break;
    case 21:
        add(b, stream());
        add(b, pick(5));
        add(b, pick(8) ? pick(9) : any());
        add(b, (int32_t)any());
        for (uint32_t n = pick(14); n; --n)
            add(b, number());
        break;
    case 22:
        add(b, stream());
        add(b, pick(5));
        break;
    default:
        if (type >= 100)
            for (uint32_t n = pick(3) ? pick(40) : pick(1500); n; --n)
                b.push_back((uint8_t)(pick(3) ? pick(8) : pick(256)));
    }
    return b;
}

void spoil(Bytes &b)
{
    for (uint32_t n = 1 + pick(4); n; --n)
        switch (pick(4))
        {
        case 0:
            if (!b.empty())
                b[pick((uint32_t)b.size())] ^= (uint8_t)(1u << pick(8));
            break;
        case 1:
            b.resize(pick((uint32_t)b.size() + 1));
            break;
        case 2:
            for (uint32_t i = pick(40); i; --i)
                b.push_back((uint8_t)any());
            break;
        default:
            if (!b.empty())
                b[pick((uint32_t)b.size())] = (uint8_t)any();
        }
}

uint32_t crc32c(const uint8_t *p, size_t n)
{
    uint32_t c = ~0u;
    while (n--)
    {
        c ^= *p++;
        for (int i = 0; i < 8; ++i)
            c = (c >> 1) ^ (0x82F63B78u & (0u - (c & 1)));
    }
    return ~c;
}

void send_voice(uint32_t to, uint16_t player, uint32_t packet, Bytes opus, bool good)
{
    Bytes b;
    add(b, uint32_t{0});
    add(b, good || pick(30) ? Key : any());
    add(b, good || pick(12) ? 1u : any());
    add(b, to);
    add(b, player);
    add(b, (uint16_t)(good || pick(20) ? opus.size() : any()));
    add(b, packet);
    const uint32_t hash = crc32c(&b[4], 20);
    memcpy(b.data(), &hash, 4);
    b.insert(b.end(), opus.begin(), opus.end());
    if (!good && !pick(10))
        spoil(b);
    if (!b.empty())
        sendto(Server, b.data(), b.size(), 0, (sockaddr *)&Client, sizeof(Client));
}

bool find_client()  // alamat UDP client dari keep-alive dia
{
    uint8_t b[2048];
    sockaddr_in from{};
    socklen_t n = sizeof(from);
    bool found = false;
    while (recvfrom(Server, b, sizeof(b), MSG_DONTWAIT, (sockaddr *)&from, &n) >= 24)
    {
        Client = from;
        found = true;
    }
    return found;
}

int32_t yes3(void *, float p[3], float f[3], float u[3])
{
    p[0] = p[1] = p[2] = 0.0f;
    f[0] = f[2] = u[0] = u[1] = 0.0f;
    f[1] = u[2] = 1.0f;
    return 1;
}
int32_t ped(void *, float p[3])
{
    p[0] = p[1] = p[2] = 0.0f;
    return 1;
}
int32_t thing(void *, uint16_t id, float p[3])
{
    p[0] = (float)(id % 40) - 20.0f;
    p[1] = 5.0f;
    p[2] = 0.0f;
    return id % 7 != 0;
}
int32_t in_car(void *, uint16_t id) { return id == 3; }
int32_t clear(void *, const float *, const float *, uint16_t id) { return id % 2; }
void to_server(void *, const uint8_t *, uint32_t) {}
void *function(void *, const char *what) { return mcsamp::voice_sound_function(what); }
void log(void *, int32_t level, const char *line)
{
    ++Lines;
    if (level >= SVP_LOG_ERROR)
        printf("core: %s\n", line);
}

void join(svp_session_t *s)
{
    uint8_t mark[SVP_JOIN_PAYLOAD_SIZE];
    uint32_t n = 0;
    svp_build_join_payload(s, "", inet_addr("127.0.0.1"), 7777, mark, sizeof(mark), &n);
    svp_set_connected(s, 1);
}

void give(svp_session_t *s, const Bytes &b)
{
    if (!b.empty())
        svp_on_control_packet(s, b.data(), (uint32_t)b.size(), nullptr);
}
}  // namespace

extern "C" void mc_samp_log(const char *format, ...)
{
    va_list a;
    va_start(a, format);
    vprintf(format, a);
    va_end(a);
    putchar('\n');
}

namespace mcsamp::game
{
bool microphone_present() { return true; }
bool microphone_start() { return true; }
int microphone_read(int16_t *s, int n)
{
    static int64_t given = 0;
    static const auto start = std::chrono::steady_clock::now();
    const int64_t due = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count() * 48 / 1000 - given;
    n = (int)std::min<int64_t>(n, due);
    for (int i = 0; i < n; ++i)
        s[i] = (int16_t)((given + i) * 7919 % 9000 - 4500);
    given += n;
    return n;
}
void microphone_stop() {}
}  // namespace mcsamp::game

int main(int argc, char **argv)
{
    const double seconds = argc > 1 ? atof(argv[1]) : 10.0;
    const uint32_t seed = argc > 2 ? (uint32_t)atoll(argv[2]) : (uint32_t)std::random_device()();
    printf("seed %u\n", seed);
    Rng.seed(seed);

    int error = 0;
    OpusEncoder *e = opus_encoder_create(48000, 1, OPUS_APPLICATION_VOIP, &error);
    for (int f = 0; f < 40; ++f)
    {
        int16_t pcm[4800];
        for (int i = 0; i < 4800; ++i)
            pcm[i] = (int16_t)(9000.0 * std::sin((f * 4800 + i) * 0.0576));
        Bytes b(1400);
        b.resize((size_t)std::max(1, opus_encode(e, pcm, 4800, b.data(), (int)b.size())));
        Speech.push_back(b);
    }
    opus_encoder_destroy(e);

    Server = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(Server, (sockaddr *)&a, sizeof(a)))
        return 2;

    std::atomic<bool> stop{false};
    std::thread device([&] {
        while (!stop)
        {
            int16_t out[1024 * 2] = {};
            mcsamp::voice_sound_mix(out, 1024, 44100);
            int most = 0;
            for (int16_t v : out)
                most = std::max(most, std::abs((int)v));
            if (most > Peak)
                Peak = most;
            std::this_thread::sleep_for(std::chrono::microseconds(1024 * 1000000LL / 44100));
        }
    });

    svp_host_t host = {};
    host.struct_size = sizeof(host);
    host.send_control = to_server;
    host.get_camera = yes3;
    host.get_local_ped_position = ped;
    host.get_player_position = thing;
    host.get_vehicle_position = thing;
    host.get_object_position = thing;
    host.is_local_in_vehicle = in_car;
    host.is_line_of_sight_clear = clear;
    host.get_bass_proc = function;
    host.log = log;
    svp_session_t *s = nullptr;
    if (svp_create(&host, nullptr, &s) != SVP_OK)
        return 2;
    join(s);

    const uint16_t types[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 19, 20, 21, 22, 100, 102, 103, 104, 106, 107, 108, 109, 110, 112, 113, 115, 116, 117, 118, 119};
    long controls = 0, voices = 0;
    const auto start = std::chrono::steady_clock::now();
    auto passed = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); };
    give(s, control(0, valid(0)));
    while (passed() < seconds)
    {
        for (uint32_t n = pick(24); n; --n, ++controls)
        {
            const uint16_t type = pick(40) ? types[pick(sizeof(types) / 2)] : (uint16_t)any();
            Bytes data = valid(type);
            Bytes b = control(type, data);
            if (!pick(3))
                spoil(b);
            if (!pick(500))
                b = control(0, valid(0));
            give(s, b);
        }
        find_client();
        if (Client.sin_port)
            for (uint32_t n = pick(12); n; --n, ++voices)
            {
                Bytes opus = Speech[pick((uint32_t)Speech.size())];
                if (!pick(3))
                    spoil(opus);
                send_voice(stream(), (uint16_t)(pick(9) ? pick(8) : any()), pick(5) ? (uint32_t)(passed() * 10.0) + pick(4) : any(), opus, false);
            }
        if (!pick(60))
            svp_set_player_name(s, (uint16_t)any(), pick(2) ? "Player" : "\xff\xfe\x80 name");
        if (!pick(40))
            svp_set_key_state(s, (uint8_t)pick(256), (uint8_t)pick(2));
        mcsamp::voice_sound_microphone(pick(4) != 0);
        if (!pick(400))
        {
            svp_set_connected(s, 0);
            if (pick(2))
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            join(s);
            give(s, control(0, valid(0)));
        }
        svp_frame(s);
        svp_speaker_info_t list[4];
        list[0].struct_size = sizeof(list[0]);
        uint32_t count = 0;
        svp_get_speakers(s, list, 4, &count);
        svp_status_t status;
        status.struct_size = sizeof(status);
        svp_get_status(s, &status);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    // selepas semua tu: sambung semula macam biasa, suara sah mesti kedengaran
    svp_set_connected(s, 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    join(s);
    Client = {};
    find_client();
    Bytes info, ready;
    add(info, Key);
    add(info, server_port());
    give(s, control(0, info));
    add(ready, 24000u);
    add(ready, uint8_t{0});
    give(s, control(1, ready));
    Bytes near;
    add(near, 77u);
    add(near, 40.0f);
    add(near, 1u);
    add(near, 0xFFFF0000u);
    near.insert(near.end(), {'N', 'e', 'a', 'r', 0});
    give(s, control(12, near));
    for (int i = 0; i < 100 && !find_client(); ++i)
    {
        svp_frame(s);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    Peak = 0;
    for (int i = 0; i < 20; ++i)
    {
        send_voice(77, 1, 1000 + (uint32_t)i, Speech[(size_t)i % Speech.size()], true);
        for (int j = 0; j < 10; ++j)
        {
            svp_frame(s);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    const int heard = Peak;
    svp_destroy(s);
    stop = true;
    device.join();
    const bool good = heard > 2000 && mcsamp::voice_sound_status().voices == 0;
    printf("%s voice_packets: %ld control packets, %ld voice datagrams, %ld log lines, then a good voice is heard at %d%%, %d voices left\n",
           good ? "PASS" : "FAIL", controls, voices, Lines.load(), heard * 100 / 32768, mcsamp::voice_sound_status().voices);
    return good ? 0 : 1;
}
