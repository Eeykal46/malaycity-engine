// C++17, tools/voice_check/microphone_check.cpp, Linux (tools/net_test/offline_checks.sh).
// Ujian platform/shared/microphone/mc_microphone.cpp dengan peranti palsu yang lambat dibuka (macam iPhone tukar sesi audio), gagal, atau
// berhenti memberi bunyi: pemanggil tak pernah menunggu peranti, sampel sampai ikut turutan, setiap peranti yang dibuka ditutup sekali.
#include "mc_microphone.h"
#include "mc_system.h"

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
    std::atomic<int> open_ms{0}, opens{0}, closes{0};
    std::atomic<bool> refuses{false}, silent{false}, running{false};
    std::thread thread;

    void play()  // 10 ms setiap kali, nombor berturutan 1, 2, 3, ...
    {
        short next = 1;
        while (running)
        {
            short part[480];
            for (short &s : part)
                s = next++;
            if (!silent)
                mc_microphone_samples(part, 480);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
} D;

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
    wait(D.open_ms);
    ++D.opens;
    if (D.refuses)
        return 0;
    D.running = true;
    D.thread = std::thread(&Device::play, &D);
    return 1;
}

extern "C" void mc_microphone_device_close(void)
{
    ++D.closes;
    D.running = false;
    D.thread.join();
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
    check(!D.running, "closed at the end");
    printf("%s: %d checks passed, %d checks failed\n", Failed ? "FAIL" : "PASS microphone_check", Passed, Failed);
    fflush(stdout);
    _Exit(Failed ? 1 : 0);  // thread mikrofon hidup sampai proses tamat
}
