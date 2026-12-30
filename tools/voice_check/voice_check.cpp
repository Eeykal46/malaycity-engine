// C++17, tools/voice_check/voice_check.cpp, Linux (tools/net_test/offline_checks.sh, selepas build.sh).
// Ujian pencampur suara voice chat M4 (source/samp/core/voice_sound.cpp) dengan cara teras SampVoice Plus memakainya: nada dan kuat yang
// keluar, kiri / kanan, kelajuan, keadaan aliran bila data habis, tiada bunyi "tik" bila suara mula / putus / dibuang, tak melimpah
// di atas bunyi game yang kuat, banyak thread serentak, dan masa CPU untuk 32 orang bercakap. Sampel diukur, bukan didengar.
// Mikrofon palsu: hidup hanya bila diminta, sampel sampai tanpa berubah, peranti yang terputus dibuka semula. Butang TALK
// (talk_button.h): tahan, ketik dua kali, had masa.
#include "talk_button.h"
#include "voice_sound.h"

#include "game.h"

#include "svplus/client/BassApi.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

using namespace mcsamp;

namespace
{
constexpr int Rate = 44100, Source = 48000;
int Failed, Passed;

struct FakeMicrophone
{
    bool present, refuses, lost, on;
    int starts, stops;
    int16_t next;                 // sampel = nombor berturutan, jadi yang hilang atau berulang nampak
    std::vector<int16_t> waiting;

    void speak(int samples)
    {
        for (int i = 0; i < samples; ++i)
            waiting.push_back(next++);
    }
} Phone;

void check(bool ok, const char *what)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    ++(ok ? Passed : Failed);
}

svplus::client::audio::BassApi B;

template <typename F>
bool take(F &f, const char *name)
{
    void *p = voice_sound_function(name);
    memcpy(&f, &p, sizeof(p));
    return p != nullptr;
}

std::vector<int16_t> tone(double hz, double level, double seconds, double phase = 0.0)
{
    std::vector<int16_t> s((size_t)(seconds * Source));
    for (size_t i = 0; i < s.size(); ++i)
        s[i] = (int16_t)std::lround(level * std::sin(phase + 2.0 * M_PI * hz * (double)i / Source));
    return s;
}

void put(HSTREAM h, const std::vector<int16_t> &s)
{
    B.StreamPutData(h, s.data(), (DWORD)(s.size() * 2));
}

std::vector<int16_t> hear(int frames, int16_t game = 0)
{
    std::vector<int16_t> out((size_t)frames * 2, game);
    for (int at = 0; at < frames; at += 2048)  // saiz penimbal telefon
        voice_sound_mix(&out[(size_t)at * 2], std::min(2048, frames - at), Rate);
    return out;
}

struct Measure
{
    double level;  // amplitud nada
    double rest;   // semua yang bukan nada, dB berbanding nada
};

Measure measure(const std::vector<int16_t> &s, int side, double hz, int from, int to)
{
    double re = 0.0, im = 0.0, total = 0.0;
    const int n = to - from;
    for (int i = 0; i < n; ++i)
    {
        const double v = s[(size_t)(from + i) * 2 + (size_t)side], a = 2.0 * M_PI * hz * i / Rate, w = 1.0 - std::cos(2.0 * M_PI * (i + 0.5) / n);
        re += v * std::cos(a) * w;
        im += v * std::sin(a) * w;
        total += v * v * w;
    }
    const double level = 2.0 * std::sqrt(re * re + im * im) / n, noise = total / n - level * level / 2.0;
    return {level, noise > 0.0 ? 10.0 * std::log10(noise / (level * level / 2.0)) : -120.0};
}

int jump(const std::vector<int16_t> &s, int from = 0, int to = 0)  // beza terbesar antara dua sampel berturut-turut
{
    int most = 0;
    for (int i = std::max(1, from); i < (to ? to : (int)s.size() / 2); ++i)
        for (int side = 0; side < 2; ++side)
            most = std::max(most, std::abs(s[(size_t)i * 2 + (size_t)side] - s[(size_t)(i - 1) * 2 + (size_t)side]));
    return most;
}

HSTREAM open()
{
    return B.StreamCreate(Source, 1, 0, STREAMPROC_PUSH, nullptr);
}

void table()
{
    bool all = take(B.GetVersion, "BASS_GetVersion") & take(B.ErrorGetCode, "BASS_ErrorGetCode") & take(B.GetDevice, "BASS_GetDevice") &
               take(B.SetConfig, "BASS_SetConfig") & take(B.GetConfig, "BASS_GetConfig") & take(B.StreamCreate, "BASS_StreamCreate") &
               take(B.StreamFree, "BASS_StreamFree") & take(B.StreamPutData, "BASS_StreamPutData") &
               take(B.RecordGetDeviceInfo, "BASS_RecordGetDeviceInfo") & take(B.RecordInit, "BASS_RecordInit") &
               take(B.RecordFree, "BASS_RecordFree") & take(B.RecordSetDevice, "BASS_RecordSetDevice") &
               take(B.RecordGetDevice, "BASS_RecordGetDevice") & take(B.RecordStart, "BASS_RecordStart") &
               take(B.ChannelIsActive, "BASS_ChannelIsActive") & take(B.ChannelFlags, "BASS_ChannelFlags") &
               take(B.ChannelPlay, "BASS_ChannelPlay") & take(B.ChannelStop, "BASS_ChannelStop") & take(B.ChannelPause, "BASS_ChannelPause") &
               take(B.ChannelSetAttribute, "BASS_ChannelSetAttribute") & take(B.ChannelGetAttribute, "BASS_ChannelGetAttribute") &
               take(B.ChannelSlideAttribute, "BASS_ChannelSlideAttribute") & take(B.ChannelGetData, "BASS_ChannelGetData");
    check(all, "every sound function the voice core needs exists");
    check(!voice_sound_function("BASS_Init") && !voice_sound_function(nullptr), "unknown names are refused");
    const bool before = B.GetDevice() == (DWORD)-1 && B.ErrorGetCode() == BASS_ERROR_INIT && open() == 0;
    hear(64);
    check(before && B.GetDevice() == 1 && B.ErrorGetCode() == BASS_OK, "no voices until the sound device runs, ready after its first call");
}

void quality()
{
    for (double hz : {200.0, 1000.0, 3000.0, 8000.0})
    {
        const HSTREAM h = open();
        put(h, tone(hz, 10000.0, 1.5));
        B.ChannelPlay(h, FALSE);
        const auto s = hear(Rate);
        const Measure l = measure(s, 0, hz, 4410, 39690), r = measure(s, 1, hz, 4410, 39690);
        char what[160];
        snprintf(what, sizeof(what), "%.0f Hz: level %.0f / %.0f of 10000, everything else %.0f dB", hz, l.level, r.level, l.rest);
        // telinga: 0.5 dB = 6%; nada 8 kHz boleh turun sedikit (interpolasi), hampir tiada suara manusia di situ
        check(std::fabs(l.level - 10000.0) < (hz > 4000.0 ? 1200.0 : 350.0) && std::fabs(l.level - r.level) < 2.0 && l.rest < (hz > 4000.0 ? -25.0 : -45.0), what);
        B.StreamFree(h);
        hear(Rate / 10);
    }
}

void placement()
{
    const struct
    {
        float volume, pan;
        double left, right;
    } cases[] = {{1.0f, 0.0f, 1.0, 1.0}, {0.5f, 0.0f, 0.5, 0.5}, {2.0f, 0.0f, 2.0, 2.0}, {1.0f, -1.0f, 1.0, 0.0}, {1.0f, 1.0f, 0.0, 1.0}, {1.0f, 0.5f, 0.5, 1.0}, {0.8f, -0.25f, 0.8, 0.6}, {0.0f, 0.0f, 0.0, 0.0}};
    bool ok = true;
    for (const auto &c : cases)
    {
        const HSTREAM h = open();
        put(h, tone(500.0, 8000.0, 0.8));
        B.ChannelSetAttribute(h, BASS_ATTRIB_VOL, c.volume);
        B.ChannelSetAttribute(h, BASS_ATTRIB_PAN, c.pan);
        B.ChannelPlay(h, FALSE);
        const auto s = hear(Rate / 2);
        const double l = measure(s, 0, 500.0, 4410, 21168).level / 8000.0, r = measure(s, 1, 500.0, 4410, 21168).level / 8000.0;
        if (std::fabs(l - c.left) > 0.01 || std::fabs(r - c.right) > 0.01)
        {
            printf("volume %.2f pan %.2f: left %.3f (%.3f), right %.3f (%.3f)\n", c.volume, c.pan, l, c.left, r, c.right);
            ok = false;
        }
        float v = 0.0f, p = 0.0f;
        ok = ok && B.ChannelGetAttribute(h, BASS_ATTRIB_VOL, &v) && B.ChannelGetAttribute(h, BASS_ATTRIB_PAN, &p) && v == c.volume && p == c.pan;
        B.StreamFree(h);
        hear(Rate / 10);
    }
    check(ok, "volume and left / right are what the voice core asked for");

    const HSTREAM h = open();
    put(h, tone(1000.0, 8000.0, 2.0));
    B.ChannelPlay(h, FALSE);
    hear(Rate / 5);
    B.ChannelSlideAttribute(h, BASS_ATTRIB_FREQ, Source * 1.06f, 80);  // teras cepatkan suara yang ketinggalan
    B.ChannelSlideAttribute(h, BASS_ATTRIB_PAN, 1.0f, 50);
    const auto s = hear(Rate / 2);
    const Measure r = measure(s, 1, 1060.0, 8820, 22050);
    check(r.rest < -40.0 && measure(s, 0, 1060.0, 8820, 22050).level < 5.0 && jump(s) < 1400, "speed and side slide smoothly to the new value (1000 Hz becomes 1060 Hz)");
    B.StreamFree(h);
    hear(Rate / 10);
}

void states()
{
    const HSTREAM h = open();
    bool ok = B.ChannelIsActive(h) == BASS_ACTIVE_STOPPED && B.ChannelGetData(h, nullptr, BASS_DATA_AVAILABLE) == 0;
    const auto piece = tone(440.0, 9000.0, 0.1);
    put(h, piece);
    put(h, piece);
    ok = ok && B.ChannelGetData(h, nullptr, BASS_DATA_AVAILABLE) == 19200;  // 200 ms menunggu
    hear(4410);
    ok = ok && B.ChannelGetData(h, nullptr, BASS_DATA_AVAILABLE) == 19200;  // belum Play: tak dimakan
    B.ChannelPlay(h, FALSE);
    hear(4410);
    const DWORD left = B.ChannelGetData(h, nullptr, BASS_DATA_AVAILABLE);
    ok = ok && B.ChannelIsActive(h) == BASS_ACTIVE_PLAYING && left > 9400 && left < 9800;
    check(ok, "queued sound is counted, waits for play and is used at the speed of real time");
    hear(8820);
    ok = B.ChannelIsActive(h) == BASS_ACTIVE_STALLED;
    put(h, piece);
    ok = ok && B.ChannelIsActive(h) == BASS_ACTIVE_PLAYING;
    const auto s = hear(2205);
    ok = ok && measure(s, 0, 440.0, 1000, 2205).level > 8000.0;
    check(ok, "an empty queue is reported, and the voice goes on by itself when data arrives");
    B.ChannelPause(h);
    ok = B.ChannelIsActive(h) == BASS_ACTIVE_PAUSED && B.ChannelGetData(h, nullptr, BASS_DATA_AVAILABLE) > 0;
    B.ChannelPlay(h, TRUE);  // teras buang suara lama (> 800 ms)
    ok = ok && B.ChannelIsActive(h) == BASS_ACTIVE_PLAYING && B.ChannelGetData(h, nullptr, BASS_DATA_AVAILABLE) == 0;
    B.ChannelStop(h);
    ok = ok && B.ChannelIsActive(h) == BASS_ACTIVE_STOPPED && B.StreamFree(h) && !B.StreamFree(h) && B.ErrorGetCode() == BASS_ERROR_HANDLE &&
         B.ChannelIsActive(h) == BASS_ACTIVE_STOPPED && B.StreamPutData(h, piece.data(), 200) == (DWORD)-1 && !B.ChannelPlay(h, FALSE);
    check(ok, "pause, restart, stop and free; a freed voice is refused");
    const HSTREAM big = open();
    const auto second = tone(440.0, 1000.0, 1.0);
    bool full = false;
    for (int i = 0; i < 10; ++i)
        full = full || B.StreamPutData(big, second.data(), (DWORD)(second.size() * 2)) == (DWORD)-1;
    check(full && B.ChannelGetData(big, nullptr, BASS_DATA_AVAILABLE) <= (1u << 18), "a voice that is never played cannot use unlimited memory");
    B.StreamFree(big);
    check(!B.StreamCreate(Source, 2, 0, STREAMPROC_PUSH, nullptr) && !B.StreamCreate(Source, 1, 0, nullptr, nullptr) && !B.StreamCreate(5, 1, 0, STREAMPROC_PUSH, nullptr) &&
              !B.ChannelSetAttribute(9999, BASS_ATTRIB_VOL, 1.0f), "formats the core never uses are refused");
    const HSTREAM bad = open();
    check(!B.ChannelSetAttribute(bad, BASS_ATTRIB_VOL, NAN) && !B.ChannelSlideAttribute(bad, BASS_ATTRIB_PAN, INFINITY, 50) && B.ChannelSetAttribute(bad, BASS_ATTRIB_VOL, -5.0f),
          "broken numbers never reach the sound");
    B.StreamFree(bad);
    hear(4410);
}

void clicks()
{
    // 440 Hz, amplitud 12000: beza semula jadi antara dua sampel paling banyak 750; suara yang dipotong terus = sampai 12000
    const double top = M_PI / 2.0;
    struct
    {
        const char *what;
        int jump;
    } results[5];
    auto run = [&](int i, const char *what, void (*action)(HSTREAM)) {
        const HSTREAM h = open();
        put(h, tone(440.0, 12000.0, 0.5, top));  // mula di puncak gelombang
        B.ChannelPlay(h, FALSE);
        auto s = hear(4431);
        if (action)
            action(h);
        const auto more = hear(action ? 4410 : 26460);
        s.insert(s.end(), more.begin(), more.end());
        results[i] = {what, jump(s)};
        B.StreamFree(h);
        hear(4410);
    };
    run(0, "the data ends", nullptr);
    run(1, "pause", [](HSTREAM h) { B.ChannelPause(h); });
    run(2, "free", [](HSTREAM h) { B.StreamFree(h); });
    run(3, "restart", [](HSTREAM h) { B.ChannelPlay(h, TRUE); });
    run(4, "muted", [](HSTREAM h) { B.ChannelSetAttribute(h, BASS_ATTRIB_VOL, 0.0f); });
    bool ok = true;
    for (const auto &r : results)
    {
        printf("biggest step between samples, %s: %d\n", r.what, r.jump);
        ok = ok && r.jump < 1200;
    }
    check(ok, "no click when a voice starts, ends, is paused, freed, restarted or muted");
    const auto after = hear(4410);
    check(jump(after) == 0 && after[0] == 0, "silence is exact silence");
}

void loud()
{
    const HSTREAM h = open();
    put(h, tone(440.0, 32000.0, 0.5));
    B.ChannelSetAttribute(h, BASS_ATTRIB_VOL, 4.0f);
    B.ChannelPlay(h, FALSE);
    bool ok = true;
    for (int16_t game : {(int16_t)30000, (int16_t)-30000})
    {
        const auto s = hear(8820, game);
        int low = 32767, high = -32768;
        for (int16_t v : s)
        {
            low = std::min<int>(low, v);
            high = std::max<int>(high, v);
        }
        ok = ok && high == (game > 0 ? 32767 : 2767) && low == (game > 0 ? -2768 : -32768);
    }
    check(ok, "a shouting voice over loud game sound stops at the limit instead of wrapping around");
    B.StreamFree(h);
    hear(4410);
}

void threads()
{
    std::atomic<bool> stop{false};
    std::thread device([&] {
        while (!stop)
            hear(512);
    });
    std::vector<std::thread> speakers;
    for (int t = 0; t < 4; ++t)
        speakers.emplace_back([t] {
            const auto piece = tone(300.0 + 100.0 * t, 3000.0, 0.02);
            for (int round = 0; round < 60; ++round)
            {
                const HSTREAM h = open();
                B.ChannelPlay(h, FALSE);
                for (int i = 0; i < 40; ++i)
                {
                    put(h, piece);
                    B.ChannelSetAttribute(h, BASS_ATTRIB_VOL, 0.5f);
                    B.ChannelSlideAttribute(h, BASS_ATTRIB_PAN, i % 2 ? 0.3f : -0.3f, 50);
                    if (B.ChannelGetData(h, nullptr, BASS_DATA_AVAILABLE) > 30000)
                        B.ChannelPlay(h, TRUE);
                    B.ChannelIsActive(h);
                    voice_sound_status();
                }
                B.StreamFree(h);
            }
        });
    for (auto &s : speakers)
        s.join();
    stop = true;
    device.join();
    check(voice_sound_status().voices == 0, "four threads make and drop voices while the device plays");
    hear(4410);
}

void speed()
{
    std::vector<HSTREAM> all;
    const auto piece = tone(700.0, 500.0, 1.2);
    for (int i = 0; i < 32; ++i)
    {
        all.push_back(open());
        put(all.back(), piece);
        B.ChannelSetAttribute(all.back(), BASS_ATTRIB_PAN, (i % 5 - 2) * 0.4f);
        B.ChannelPlay(all.back(), FALSE);
    }
    const auto start = std::chrono::steady_clock::now();
    hear(Rate);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    char what[120];
    snprintf(what, sizeof(what), "one second of 32 voices at once takes %.1f ms", ms);
    check(ms < 1000.0 && voice_sound_status().playing == 32, what);
    for (HSTREAM h : all)
        B.StreamFree(h);
    hear(4410);
}

bool Talking;  // thread game minta mikrofon berulang-ulang selagi ada kekunci ditekan

std::vector<int16_t> recorded(HRECORD h, size_t most = 48000)
{
    if (Talking)
        voice_sound_microphone(true);
    std::vector<int16_t> s(most);
    const DWORD ready = B.ChannelGetData(h, nullptr, BASS_DATA_AVAILABLE);
    const DWORD bytes = B.ChannelGetData(h, s.data(), (DWORD)(most * 2));
    check(bytes == std::min<DWORD>(ready, (DWORD)(most * 2)), "the microphone gives as much as it says it has");
    s.resize(bytes / 2);
    return s;
}

bool in_order(const std::vector<int16_t> &s, int16_t first)
{
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] != (int16_t)(first + (int)i))
            return false;
    return true;
}

void recording()
{
    BASS_DEVICEINFO info{};
    check(!B.RecordGetDeviceInfo(0, &info) && !B.RecordInit(-1) && !B.RecordStart(Source, 1, 0, nullptr, nullptr),
          "no microphone or not allowed: nothing to record from");
    Phone.present = true;
    check(B.RecordGetDeviceInfo(0, &info) && info.name && (info.flags & BASS_DEVICE_ENABLED) && !B.RecordGetDeviceInfo(1, &info),
          "one microphone when the phone has one");
    check(B.RecordInit(-1) && !B.RecordStart(44100, 1, 0, nullptr, nullptr) && !B.RecordStart(Source, 2, 0, nullptr, nullptr),
          "only 48 kHz mono is recorded");
    const HRECORD h = B.RecordStart(Source, 1, 0, nullptr, nullptr);
    Phone.speak(480);
    check(h && B.ChannelGetData(h, nullptr, BASS_DATA_AVAILABLE) == 0 && !Phone.starts && !voice_sound_status().microphone,
          "the microphone stays off until somebody talks");

    Talking = true;
    std::vector<int16_t> s = recorded(h);
    check(Phone.starts == 1 && voice_sound_status().microphone && s.size() == 480 && in_order(s, 0), "talking opens it, every sample arrives once");
    Phone.speak(5000);  // lebih daripada satu bacaan
    s = recorded(h, 1920);
    const std::vector<int16_t> rest = recorded(h);
    check(s.size() == 1920 && in_order(s, 480) && rest.size() == 3080 && in_order(rest, 2400), "a long wait is read in pieces, in order");
    Phone.speak(20000);
    B.ChannelGetData(h, nullptr, BASS_DATA_AVAILABLE);
    Phone.speak(20000);
    s = recorded(h);
    check(!s.empty() && s.size() <= 24000 && s.back() == (int16_t)(Phone.next - 1), "a stuck reader gets the newest sound, not a growing queue");

    Phone.lost = true;
    recorded(h);
    check(Phone.stops == 1 && !voice_sound_status().microphone, "a microphone that disappears is closed");
    Phone.lost = false;
    Phone.speak(480);
    recorded(h);
    check(Phone.starts == 1, "it is not opened again at once");
    std::this_thread::sleep_for(std::chrono::milliseconds(1050));
    Phone.waiting.clear();
    Phone.speak(480);
    s = recorded(h);
    check(Phone.starts == 2 && s.size() == 480, "it is opened again a second later");

    Talking = false;
    voice_sound_microphone(false);
    Phone.speak(480);
    check(recorded(h).empty() && Phone.stops == 2 && !voice_sound_status().microphone, "it closes when nobody talks");
    std::this_thread::sleep_for(std::chrono::milliseconds(1050));
    Phone.refuses = Talking = true;
    check(recorded(h).empty() && Phone.starts == 3 && Phone.stops == 2 && !voice_sound_status().microphone, "a phone that refuses is asked again later");
    std::this_thread::sleep_for(std::chrono::milliseconds(1050));
    Phone.refuses = false;
    recorded(h);
    check(voice_sound_status().microphone && B.ChannelStop(h) && Phone.stops == 3 && !voice_sound_status().microphone, "leaving the server closes it");
    Talking = false;
    voice_sound_microphone(false);
    check(B.RecordFree() && Phone.stops == 3, "it is closed only once");

    const HRECORD again = B.RecordStart(Source, 1, 0, nullptr, nullptr);
    std::this_thread::sleep_for(std::chrono::milliseconds(1050));
    voice_sound_microphone(true);  // kemudian app ditinggalkan: thread game berhenti
    recorded(again);
    const bool open = voice_sound_status().microphone;
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    recorded(again);
    const bool still = voice_sound_status().microphone;
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    recorded(again);
    check(open && still && !voice_sound_status().microphone && Phone.stops == 4, "left for the home screen while talking: it closes by itself");
    voice_sound_microphone(false);
    B.RecordFree();
}

void talk_button()
{
    const uint32_t start = 0xFFFFF000u;  // jam 32-bit berpusing balik ke 0 semasa ujian
    uint32_t now = start;
    TalkButton b;
    check(!b.talking() && !b.locked(), "TALK: silent at the start");
    b.down(now);
    check(b.talking() && !b.locked(), "TALK: talks as soon as it is pressed");
    b.tick(now += 5000);
    check(b.talking(), "TALK: talks for as long as it is held");
    b.up(now);
    check(!b.talking(), "TALK: stops when the finger is lifted");
    b.down(now += 100);
    check(b.talking() && !b.locked(), "TALK: a press after a long hold is not a double tap");
    b.up(now += 150);
    b.down(now += 200);
    check(b.talking() && b.locked() && b.locked_for(now + 3000) == 3000, "TALK: a double tap locks it");
    b.up(now += 100);
    b.tick(now += 60000);
    check(b.talking() && b.locked(), "TALK: locked, it talks without a finger");
    b.down(now += 100);
    check(!b.talking() && !b.locked(), "TALK: one more tap unlocks it");
    b.up(now += 50);
    b.down(now += 100);
    check(b.talking() && !b.locked(), "TALK: the tap that unlocks does not count as the first of a double tap");
    b.up(now += 100);
    b.down(now += TalkButton::SecondTap + 1);
    check(!b.locked(), "TALK: two slow taps do not lock");
    b.tick(now += TalkButton::HoldLimit + 1);
    check(!b.talking(), "TALK: a lost finger lets go after 90 seconds");
    b.up(now);
    b.down(now += 1000);
    b.up(now += 100);
    b.down(now += 100);
    b.up(now += 100);
    b.tick(now += TalkButton::LockLimit - 200);
    check(b.locked(), "TALK: a lock holds for 10 minutes");
    b.tick(now += 300);
    check(!b.talking() && !b.locked(), "TALK: and then ends by itself");
    b.down(now += 1000);
    b.release();
    check(!b.talking(), "TALK: the pause menu or a lost connection lets go");
    b.up(now += 100);
    b.down(now += 100);
    check(b.talking() && !b.locked(), "TALK: lifting the finger after that is not a tap");
}
}  // namespace

extern "C" void mc_samp_log(const char *, ...) {}

namespace mcsamp
{
namespace game
{
bool microphone_present()
{
    return Phone.present;
}

bool microphone_start()
{
    ++Phone.starts;
    Phone.on = !Phone.refuses;
    return Phone.on;
}

int microphone_read(int16_t *samples, int most)
{
    if (Phone.lost || !Phone.on)
        return -1;
    const int n = std::min(most, (int)Phone.waiting.size());
    std::copy_n(Phone.waiting.begin(), n, samples);
    Phone.waiting.erase(Phone.waiting.begin(), Phone.waiting.begin() + n);
    return n;
}

void microphone_stop()
{
    ++Phone.stops;
    Phone.on = false;
}
}  // namespace game
}  // namespace mcsamp

int main()
{
    table();
    quality();
    placement();
    states();
    clicks();
    loud();
    threads();
    speed();
    recording();
    talk_button();
    printf("%s: %d checks passed, %d checks failed\n", Failed ? "FAIL" : "PASS voice_check", Passed, Failed);
    return Failed ? 1 : 0;
}
