// C++17, tools/voice_check/microphone_check.cpp, Linux (tools/net_test/offline_checks.sh).
// Ujian platform/shared/microphone/mc_microphone.cpp dengan peranti palsu yang lambat dibuka (macam iPhone tukar sesi audio), gagal, atau
// berhenti memberi bunyi: pemanggil tak pernah menunggu peranti, sampel sampai ikut turutan, setiap peranti yang dibuka ditutup sekali.
// Dan mc_microphone_test.cpp (tab Voice launcher) dengan pembesar suara palsu: yang dimainkan ialah yang dirakam.
#include "mc_microphone.h"
#include "mc_system.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace
{
using Clock = std::chrono::steady_clock;

int Failed, Passed;
std::mutex LineLock;
std::string LastLine;

void check(bool ok, const char *what)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    ++(ok ? Passed : Failed);
}

struct Device
{
    std::atomic<int> open_ms{0}, close_ms{0}, opens{0}, closes{0}, most{0};
    std::atomic<bool> refuses{false}, silent{false}, running{false}, in_use{false};
    std::thread thread;

    void play()  // 10 ms setiap kali, nombor berturutan 1, 2, 3, ... (most: balik ke 1 selepasnya)
    {
        short next = 1;
        while (running)
        {
            short part[480];
            for (short &s : part)
            {
                s = next++;
                if (most && next > most)
                    next = 1;
            }
            if (!silent)
                mc_microphone_samples(part, 480);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
} D;

struct Speaker
{
    std::vector<short> sound;
    Clock::time_point began;
    std::atomic<int> starts{0}, stops{0}, too_early{0};
    std::atomic<bool> refuses{false}, stuck{false};
} S;

struct Report
{
    int state, level;
    Clock::time_point at;
};
std::mutex ReportLock;
std::vector<Report> Reports;

void report(void *user, int state, int level)
{
    std::lock_guard<std::mutex> hold(ReportLock);
    Reports.push_back({user == &Reports ? state : -1, level, Clock::now()});
}

std::string states()  // "LPO" = mendengar, memainkan, tamat
{
    std::lock_guard<std::mutex> hold(ReportLock);
    std::string out;
    for (const Report &r : Reports)
        if (const char c = "?OLPF"[r.state + 1]; out.empty() || out.back() != c)
            out += c;
    return out;
}

size_t reports()
{
    std::lock_guard<std::mutex> hold(ReportLock);
    return Reports.size();
}

void test(int volume)
{
    std::lock_guard<std::mutex> hold(ReportLock);
    Reports.clear();
    mc_microphone_test_start(volume, report, &Reports);
}

void wait(int ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

template <typename F>
bool within(int ms, F ready)
{
    for (int i = 0; i < ms / 5; ++i, wait(5))
        if (ready())
            return true;
    return ready();
}

double took(Clock::time_point from)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - from).count();
}

int read_some(std::vector<short> &all)
{
    short part[960];
    const int n = mc_microphone_read(part, 960);
    if (n > 0)
        all.insert(all.end(), part, part + n);
    return n;
}
}  // namespace

extern "C" void mc_log(const char *format, ...)
{
    char line[256];
    va_list a;
    va_start(a, format);
    vsnprintf(line, sizeof(line), format, a);
    va_end(a);
    printf("     log: %s\n", line);
    std::lock_guard<std::mutex> hold(LineLock);
    LastLine = line;
}

extern "C" int mc_microphone_device_open(void)
{
    D.in_use = true;
    wait(D.open_ms);
    ++D.opens;
    if (D.refuses)
    {
        D.in_use = false;
        return 0;
    }
    D.running = true;
    D.thread = std::thread(&Device::play, &D);
    return 1;
}

extern "C" void mc_microphone_device_close(void)
{
    D.running = false;
    D.thread.join();
    wait(D.close_ms);
    ++D.closes;
    D.in_use = false;
}

extern "C" int mc_microphone_playback_start(const short *samples, int count)
{
    if (S.refuses)
        return 0;
    S.too_early += D.in_use;
    S.sound.assign(samples, samples + count);
    S.began = Clock::now();
    ++S.starts;
    return 1;
}

extern "C" int mc_microphone_playback_position(void)
{
    return S.stuck ? 0 : (int)(took(S.began) * 48.0);
}

extern "C" void mc_microphone_playback_stop(void)
{
    ++S.stops;
}

void voice_tab()
{
    D.open_ms = 100;
    D.close_ms = 300;
    D.most = 16384;
    test(100);
    check(within(12000, [] { return states() == "LPO"; }), "the test listens, plays back, and is over");
    bool same = S.sound.size() >= 48000 * 4 && S.sound.size() <= 48000 * 9 / 2;
    for (size_t i = 0; same && i < S.sound.size(); ++i)
        same = S.sound[i] == (short)(i % 16384 + 1);
    check(same, "four seconds, played back exactly as they were recorded");
    check(S.starts == 1 && S.stops == 1 && S.too_early == 0, "the speaker starts after the microphone is closed, and stops once");
    int low = 100, high = 0, played = 0;
    double listening = 0.0;
    {
        std::lock_guard<std::mutex> hold(ReportLock);
        for (const Report &r : Reports)
        {
            if (r.state != MC_MICROPHONE_TEST_LISTENING && r.state != MC_MICROPHONE_TEST_PLAYING)
                continue;
            low = std::min(low, r.level);
            high = std::max(high, r.level);
            played += r.state == MC_MICROPHONE_TEST_PLAYING;
        }
        listening = std::chrono::duration<double>(Reports.back().at - Reports.front().at).count();
    }
    check(high == 87 && low > 20, "the level: half of the loudest is 87 of 100");  // 20 log 0.5 = -6 dB daripada -48
    check(played > 60 && listening > 7.5 && listening < 9.5, "the bar moves about 20 times a second");

    D.close_ms = 0;
    test(200);
    check(within(9000, [] { return S.starts == 2; }), "twice as loud");
    check(S.sound[100] == 202 && S.sound[16383] == 32767 && *std::min_element(S.sound.begin(), S.sound.end()) >= 0, "without going over the top");
    auto from = Clock::now();
    mc_microphone_test_stop(1);
    const size_t after = reports();
    check(took(from) < 200.0 && states() == "LPO" && S.stops == 2, "stopped while it plays: at once, and the last report is that it is over");
    wait(200);
    check(reports() == after, "nothing is reported after that");

    test(100);
    check(within(1000, [] { return states() == "L"; }), "and again");
    wait(300);
    from = Clock::now();
    mc_microphone_test_stop(1);
    check(took(from) < 200.0 && states() == "LO" && S.starts == 2, "stopped while it listens: nothing is played");
    check(within(1000, [] { return mc_microphone_closed() && !D.in_use; }), "the microphone is closed");

    test(100);
    mc_microphone_test_stop(0);
    mc_microphone_test_stop(1);
    check(reports() == 0 || states() == "O", "stopped before it began");
    test(100);
    wait(400);
    mc_microphone_test_start(100, report, &Reports);
    check(within(12000, [] { return states().size() >= 4; }) && states() == "LOLP", "started twice: the first one ends, the second one runs");
    mc_microphone_test_stop(1);

    D.refuses = true;
    test(100);
    check(within(2000, [] { return states() == "F"; }), "a microphone that does not open is reported");
    D.refuses = false;
    S.refuses = true;
    test(100);
    check(within(9000, [] { return states() == "LO"; }), "no speaker: it is over after listening");
    S.refuses = false;
    S.stuck = true;
    test(100);
    check(within(15000, [] { return states() == "LPO"; }) && S.starts == S.stops, "a speaker that gets stuck does not hold it for ever");
    S.stuck = false;
}

int main()
{
    std::vector<short> all;
    short one;
    check(mc_microphone_read(&one, 1) == -1, "nothing is read before it is started");

    D.open_ms = 400;
    auto from = Clock::now();
    mc_microphone_start();
    const int early = read_some(all);
    check(took(from) < 100.0 && early == 0, "starting does not wait for a slow phone");
    check(within(2000, [&] { return read_some(all), all.size() >= 4800; }), "the sound arrives after it opened");
    bool in_order = true;
    for (size_t i = 0; i < all.size(); ++i)
        in_order = in_order && all[i] == (short)(i + 1);
    check(in_order, "every sample once, in order");
    from = Clock::now();
    mc_microphone_stop();
    check(took(from) < 100.0 && read_some(all) == -1, "stopping does not wait either");
    check(within(1000, [] { return D.closes == 1; }) && D.opens == 1, "the phone's microphone is closed");
    wait(50);
    {
        std::lock_guard<std::mutex> hold(LineLock);
        check(LastLine.find("microphone: closed") == 0 && LastLine.find("loudest 1") != std::string::npos, "the log says how long and how loud");
    }

    D.open_ms = 100;
    mc_microphone_start();
    wait(20);
    mc_microphone_stop();  // dilepas semasa peranti masih dibuka
    check(within(1000, [] { return D.closes == 2; }) && D.opens == 2, "let go while it is still opening: opened, then closed");

    D.open_ms = 1;
    for (int i = 0; i < 300; ++i)
    {
        mc_microphone_start();
        if (i % 3)
            wait(i % 4);
        read_some(all);
        mc_microphone_stop();
        if (i % 5 == 0)
            wait(1);
    }
    wait(200);
    check(D.opens == D.closes && !D.running, "pressed and released 300 times: nothing left open");

    D.refuses = true;
    mc_microphone_start();
    check(within(1000, [&] { return read_some(all) == -1; }), "a phone that refuses is reported");
    const int before = D.opens;
    wait(50);
    check(D.opens == before, "and not asked again by itself");
    D.refuses = false;
    mc_microphone_stop();
    mc_microphone_start();
    all.clear();
    check(within(1000, [&] { return read_some(all), !all.empty(); }) && all[0] == 1, "stop and start: it is tried again");

    D.silent = true;
    from = Clock::now();
    check(within(5000, [&] { return read_some(all) == -1; }) && took(from) > 2000.0, "a microphone that goes quiet without a word is reported");
    D.silent = false;
    mc_microphone_stop();
    mc_microphone_start();
    all.clear();
    check(within(1000, [&] { return read_some(all), all.size() > 480; }), "and works again after stop and start");

    wait(1500);  // pembaca tersekat
    all.clear();
    while (read_some(all) > 0)
        ;
    check(!all.empty() && all.size() <= 24000, "a stuck reader finds at most half a second of sound");
    mc_microphone_stop();
    wait(200);
    check(!D.running && mc_microphone_closed(), "closed at the end");
    voice_tab();
    printf("%s: %d checks passed, %d checks failed\n", Failed ? "FAIL" : "PASS microphone_check", Passed, Failed);
    fflush(stdout);
    _Exit(Failed ? 1 : 0);  // thread mikrofon hidup sampai proses tamat
}
