// C++17, tools/stream_check/stream_check.cpp, Linux (tanpa GTA, tanpa server SA-MP; CI samp_test.yml "Offline checks").
// S17 bunyi: audio stream RPC 41 / 42 dengan server radio kecil dalam ujian ni sendiri (127.0.0.1): fail MP3 / OGG / WAV,
// radio Shoutcast + Icecast dengan tajuk ICY, chunked, redirect, senarai main, putus + sambung semula, server lambat,
// server rosak; dan RPC 16 / 33 / 112. Nada yang sampai ke "peranti bunyi" palsu (fake_sound.cpp) diukur.
// S19c https: pintu TLS tools/stream_check/tls_server.py (OpenSSL) di depan server yang sama, dengan sijil betul dan sijil
// yang mesti ditolak.
//
//   g++ -std=gnu++17 -w -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat
//       -o stream_check tools/stream_check/stream_check.cpp <semua .o samp_test kecuali samp_test.o> libmc_tls.a -lpthread
//   ./stream_check tools/stream_check/data          keluar 1 kalau ada yang gagal (~50 s, masa sebenar)
#include "../net_test/offline_rpc.h"

#include "../../source/samp/core/audio_decoder.h"
#include "../../source/samp/core/audio_stream.h"
#include "../../source/samp/core/http_stream.h"
#include "../../source/samp/core/player_state.h"
#include "../../source/samp/core/sounds.h"
#include "../../source/samp/core/text.h"
#include "../../source/samp/vendor/mbedtls/mc_tls.h"

#include <arpa/inet.h>
#include <atomic>
#include <cmath>
#include <fstream>
#include <functional>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

void fake_menu(bool open);              // fake_sound.cpp
void fake_radio_volume(float volume);
double fake_audio_heard();

namespace
{
using namespace mcsamp;

std::string Data;  // folder data/
std::string load(const char *name)
{
    std::ifstream f(Data + "/" + name, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

// ---------------------------------------------------------------- server radio
struct Visit
{
    int fd;
    std::string path, head;
    int count;  // kali ke berapa laluan ni diminta (0 = pertama)
    bool send(const std::string &s) const
    {
        size_t at = 0;
        while (at < s.size())
        {
            const ssize_t n = ::send(fd, s.data() + at, s.size() - at, MSG_NOSIGNAL);
            if (n <= 0)
                return false;
            at += (size_t)n;
        }
        return true;
    }
    std::string field(const char *name) const
    {
        const size_t at = head.find(name);
        if (at == std::string::npos)
            return "";
        const size_t start = at + strlen(name);
        return head.substr(start, head.find('\r', start) - start);
    }
};

struct RadioServer
{
    int listener = -1, port = 0;
    std::map<std::string, std::function<void(const Visit &)>> pages;
    std::mutex lock;
    std::map<std::string, int> visits;
    std::map<std::string, double> closed;  // laluan -> masa sambungan ditutup oleh client

    void start()
    {
        listener = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in a = {};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        socklen_t n = sizeof(a);
        if (bind(listener, (sockaddr *)&a, sizeof(a)) || listen(listener, 64) || getsockname(listener, (sockaddr *)&a, &n))
        {
            perror("server");
            exit(2);
        }
        port = ntohs(a.sin_port);
        std::thread([this] {
            for (;;)
            {
                const int fd = accept(listener, nullptr, nullptr);
                if (fd < 0)
                    return;
                std::thread([this, fd] { serve(fd); }).detach();
            }
        }).detach();
    }

    void serve(int fd)
    {
        std::string head;
        char c;
        while (head.size() < 8192 && recv(fd, &c, 1, 0) == 1)
        {
            head += c;
            if (head.size() >= 4 && head.compare(head.size() - 4, 4, "\r\n\r\n") == 0)
                break;
        }
        Visit v = {fd, "", head, 0};
        const size_t a = head.find(' '), b = head.find(' ', a + 1);
        if (a != std::string::npos && b != std::string::npos)
            v.path = head.substr(a + 1, b - a - 1);
        std::function<void(const Visit &)> page;
        {
            std::lock_guard<std::mutex> k(lock);
            v.count = visits[v.path]++;
            const auto it = pages.find(v.path);
            if (it != pages.end())
                page = it->second;
        }
        if (page)
            page(v);
        else
            v.send("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n");
        shutdown(fd, SHUT_WR);
        pollfd p = {fd, POLLIN, 0};
        while (poll(&p, 1, 1000) > 0 && recv(fd, &c, 1, 0) > 0)
            ;
        close(fd);
        std::lock_guard<std::mutex> k(lock);
        closed[v.path] = seconds();
    }

    std::string url(const char *path) { return "http://127.0.0.1:" + std::to_string(port) + path; }
    int seen(const char *path)
    {
        std::lock_guard<std::mutex> k(lock);
        return visits[path];
    }
    double closed_at(const char *path)
    {
        std::lock_guard<std::mutex> k(lock);
        return closed.count(path) ? closed[path] : -1.0;
    }
};
RadioServer Web;

// ---------------------------------------------------------------- pintu TLS (tls_server.py), hidup selagi ujian ni hidup
std::map<std::string, int> Doors;  // nama -> port

std::string door(const char *name, const char *path)
{
    return "https://localhost:" + std::to_string(Doors[name]) + path;
}

void start_doors()
{
    static char folder[] = "/tmp/mc_tls_XXXXXX";
    int in[2], out[2];
    if (!mkdtemp(folder) || pipe(in) || pipe(out))
        exit(2);
    const std::string script = Data + "/../tls_server.py", port = std::to_string(Web.port);
    if (fork() == 0)
    {
        dup2(in[0], 0);
        dup2(out[1], 1);
        for (int fd : {in[0], in[1], out[0], out[1]})
            close(fd);
        execlp("python3", "python3", "-I", script.c_str(), folder, port.c_str(), (char *)nullptr);
        _exit(127);
    }
    close(in[0]);
    close(out[1]);
    FILE *f = fdopen(out[0], "r");
    char line[128], name[32];
    int number = 0;
    while (fgets(line, sizeof(line), f) && strcmp(line, "ready\n"))
        if (sscanf(line, "%31s %d", name, &number) == 2)
            Doors[name] = number;
    check("https: test TLS server ready", Doors.size() == 14);
    setenv("MC_TEST_ROOTS", (std::string(folder) + "/ca.pem").c_str(), 1);
}

std::string ok_head(const std::string &type, size_t length)
{
    return "HTTP/1.1 200 OK\r\nContent-Type: " + type + "\r\nContent-Length: " + std::to_string(length) + "\r\n\r\n";
}

// Radio tanpa henti: fail diulang ikut kelajuan main (+ letusan di awal), metadata ICY setiap interval bait
void radio(const Visit &v, const std::string &head, const std::string &song, int interval, double bytes_per_second,
           double burst, double limit, const std::function<std::string(double)> &title)
{
    if (!v.send(head))
        return;
    const double start = seconds();
    size_t at = 0, sent = 0;
    std::string last;
    for (;;)
    {
        const double t = seconds() - start;
        if (t > limit)
            return;
        if ((double)sent > burst + t * bytes_per_second)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            continue;
        }
        std::string block;
        while ((int)block.size() < interval)
        {
            const size_t n = std::min(song.size() - at, (size_t)interval - block.size());
            block += song.substr(at, n);
            at = (at + n) % song.size();
        }
        sent += block.size();
        std::string text = title ? title(t) : "";
        std::string meta;
        if (title && text != last)
        {
            last = text;
            meta = "StreamTitle='" + text + "';StreamUrl='';";
            meta.resize((meta.size() + 15) / 16 * 16, '\0');
        }
        if (title)
            block += std::string(1, (char)(meta.size() / 16)) + meta;
        if (!v.send(block))
            return;
    }
}

std::string chunked(const std::string &data, const std::vector<int> &sizes)
{
    std::string out;
    size_t at = 0;
    for (size_t i = 0; at < data.size(); ++i)
    {
        const size_t n = std::min(data.size() - at, (size_t)sizes[i % sizes.size()]);
        char size[32];
        snprintf(size, sizeof(size), i % 3 == 1 ? "%zX;name=value\r\n" : "%zx\r\n", n);
        out += size + data.substr(at, n) + "\r\n";
        at += n;
    }
    return out + "0\r\n\r\n";
}

// ---------------------------------------------------------------- ukur bunyi
struct Meter : AudioSink
{
    long frames = 0, crossings = 0;
    int rate = 0, channels = 0, changes = 0;
    double seconds_total = 0.0, sum = 0.0;
    bool above = false;
    std::string song;
    void pcm(int r, int c, const int16_t *p, int n) override
    {
        changes += rate && (r != rate || c != channels);
        rate = r;
        channels = c;
        for (int i = 0; i < n; ++i)
        {
            const double v = c == 2 ? (p[i * 2] + p[i * 2 + 1]) / 2.0 : p[i];
            sum += v * v;
            if (above ? v < -500 : v > 500)
            {
                crossings += above ? 0 : 1;
                above = !above;
            }
        }
        frames += n;
        seconds_total += (double)n / r;
    }
    void tags(const char *a, const char *t) override { song += std::string(a) + "/" + t + ";"; }
    int tone() const { return seconds_total > 0 ? (int)std::lround(crossings / seconds_total) : 0; }
};

bool near(double a, double b, double within) { return std::fabs(a - b) <= within; }

Meter decode(const std::string &data, size_t step, const char *type = "", std::string *why = nullptr, bool *fine = nullptr)
{
    Meter m;
    std::string reason;
    auto d = create_audio_decoder((const uint8_t *)data.data(), std::min(data.size(), (size_t)512), type, reason);
    if (why)
        *why = reason;
    bool ok = d != nullptr;
    for (size_t at = 0; d && ok && at < data.size(); at += step)
        ok = d->feed((const uint8_t *)data.data() + at, std::min(step, data.size() - at), m);
    if (d && ok)
        d->finish(m);
    if (fine)
        *fine = ok;
    return m;
}

std::string wav(int rate, int channels, int bits, bool is_float, double length, int tone, bool list)
{
    auto u16 = [](int v) { return std::string{(char)v, (char)(v >> 8)}; };
    auto u32 = [](uint32_t v) { return std::string{(char)v, (char)(v >> 8), (char)(v >> 16), (char)(v >> 24)}; };
    std::string samples;
    for (int i = 0; i < (int)(rate * length); ++i)
        for (int c = 0; c < channels; ++c)
        {
            const double s = 0.5 * std::sin(i * 2.0 * M_PI * tone / rate);
            if (is_float)
            {
                const float f = (float)s;
                samples.append((const char *)&f, 4);
            }
            else if (bits == 8)
                samples += (char)(int)(128 + s * 127);
            else
            {
                const int32_t v = (int32_t)(s * 2147483000.0);
                samples.append((const char *)&v + 4 - bits / 8, (size_t)bits / 8);
            }
        }
    const int block = channels * bits / 8;
    std::string f = "fmt " + u32(16) + u16(is_float ? 3 : 1) + u16(channels) + u32((uint32_t)rate) +
                    u32((uint32_t)(rate * block)) + u16(block) + u16(bits);
    const std::string extra = list ? "LIST" + u32(5) + std::string("abcde") + '\0' : "";
    std::string body = "WAVE" + extra + f + "data" + u32((uint32_t)samples.size()) + samples + extra;
    return "RIFF" + u32((uint32_t)body.size()) + body;
}

// ---------------------------------------------------------------- RPC + frame
void send_to_client(int number, RakNet::BitStream &bs)
{
    for (auto &h : Handlers)
        if (*h.first == number)
        {
            RPCParameters p = RPCParameters();
            p.input = bs.GetData();
            p.numberOfBitsOfData = bs.GetNumberOfBitsUsed();
            h.second(&p);
            return;
        }
    check(("handler registered for RPC " + std::to_string(number)).c_str(), false);
}

void play(const std::string &url, bool use_position = false, float x = 0, float y = 0, float z = 0, float distance = 50)
{
    RakNet::BitStream bs;
    bs.Write((uint8_t)url.size());
    bs.Write(url.data(), (int)url.size());
    write_floats(bs, {x, y, z, distance});
    bs.Write((uint8_t)(use_position ? 1 : 0));
    send_to_client(41, bs);
}

void stop_stream()
{
    RakNet::BitStream bs;
    send_to_client(42, bs);
}

void sound(uint32_t id, float x = 0, float y = 0, float z = 0)
{
    RakNet::BitStream bs;
    bs.Write(id);
    write_floats(bs, {x, y, z});
    send_to_client(16, bs);
}

void frame()
{
    const uint32_t now = (uint32_t)(seconds() * 1000.0);
    sounds_process(now);
    audio_stream_process(now);
    std::this_thread::sleep_for(std::chrono::milliseconds(8));
}

bool run_until(const std::function<bool()> &done, double limit)
{
    const double start = seconds();
    while (seconds() - start < limit)
    {
        frame();
        if (done())
            return true;
    }
    return false;
}
void run(double time)
{
    run_until([] { return false; }, time);
}
bool logged_within(const char *text, size_t before, double limit)
{
    return run_until([&] { return count_log(text) > before; }, limit);
}
std::string last_line(const char *part)
{
    std::lock_guard<std::mutex> k(Lock);
    for (size_t i = Log.size(); i-- > 0;)
        if (Log[i].find(part) != std::string::npos)
            return Log[i];
    return "";
}
// "FAKE audio heard 4.0 s: tone 440 Hz, level 35%, gain 0.70" terakhir. Pengekod MP3 tambah ~50 ms senyap di depan
// setiap salinan fail, jadi nada purata radio yang mengulang fail tu lebih rendah sikit
bool tone_is(int hz)
{
    int tone = 0;
    const std::string l = last_line("FAKE audio heard");
    const size_t at = l.find("tone ");
    return at != std::string::npos && sscanf(l.c_str() + at, "tone %d", &tone) == 1 && std::abs(tone - hz) <= hz / 18;
}

#define LOGGED(text, limit) logged_within(text, before(text), limit)
std::map<std::string, size_t> Seen;
size_t before(const char *text) { return Seen[text]; }
void mark()  // baris log selepas ni sahaja yang dikira
{
    std::lock_guard<std::mutex> k(Lock);
    Log.clear();
    Seen.clear();
}

// ---------------------------------------------------------------- ujian
void url_checks()
{
    HttpUrl u;
    std::string e;
    check("url: host, port, path", parse_url("http://radio.test:8000/live?x=1#top", u, e) && u.host == "radio.test" &&
                                       u.port == 8000 && u.path == "/live?x=1");
    check("url: no path", parse_url("HTTP://radio.test", u, e) && u.path == "/" && u.port == 80);
    check("url: query without path", parse_url("http://radio.test?a=/b", u, e) && u.path == "/?a=/b");
    check("url: no scheme", parse_url("radio.test/a.mp3", u, e) && u.host == "radio.test" && u.path == "/a.mp3");
    check("url: spaces and non ASCII", parse_url("  http://a.b/my song \xE9.mp3 ", u, e) && u.path == "/my%20song%20%E9.mp3");
    check("url: login", parse_url("http://me:p%40ss@a.b/x", u, e) && u.login == "me:p@ss" && u.host == "a.b");
    check("url: IPv6", parse_url("http://[::1]:81/x", u, e) && u.host == "::1" && u.port == 81);
    check("url: https", parse_url("HTTPS://a.b/x", u, e) && u.tls && u.port == 443 && u.host == "a.b" && u.path == "/x");
    check("url: https with a port", parse_url("https://a.b:8443", u, e) && u.tls && u.port == 8443);
    check("url: http after https is plain again", parse_url("http://a.b", u, e) && !u.tls && u.port == 80);
    check("url: ftp is refused", !parse_url("ftp://a.b/x", u, e) && e == "ftp is not supported (http and https only)");
    for (const char *bad : {"", "http://", "http:///x", "http://a b/x", "http://a\r\nX: y/x", "http://a.b:99999/", "http://a.b:x/",
                            "http://[::1/x", "http://a.b@/x"})
        check((std::string("url: refused \"") + bad + "\"").c_str(), !parse_url(bad, u, e));
    parse_url("http://h.test:81/dir/list.m3u?k=1", u, e);
    check("join: absolute", join_url(u, "http://o.test/y") == "http://o.test/y");
    check("join: root", join_url(u, "/y.mp3") == "http://h.test:81/y.mp3");
    check("join: relative", join_url(u, "y.mp3") == "http://h.test:81/dir/y.mp3");
    check("join: other host", join_url(u, "//o.test/y") == "http://o.test/y");
    check("join: query", join_url(u, "?z") == "http://h.test:81/dir/list.m3u?z");
    parse_url("https://h.test/dir/list.m3u", u, e);
    check("join: https stays https", join_url(u, "y.mp3") == "https://h.test/dir/y.mp3" && join_url(u, "//o.test/y") == "https://o.test/y" &&
                                         join_url(u, "http://o.test/y") == "http://o.test/y");
    parse_url("http://h.test:81/dir/list.m3u?k=1", u, e);

    std::string t;
    check("title: simple", title_from_metadata("StreamTitle='A - B';StreamUrl='x';", t) && t == "A - B");
    check("title: quote and semicolon inside", title_from_metadata("StreamTitle='Rock 'n' Roll; Live';", t) && t == "Rock 'n' Roll; Live");
    check("title: quote + semicolon before more fields", title_from_metadata("StreamTitle='First 'Song'; Live';StreamUrl='';", t) && t == "First 'Song'; Live");
    check("title: without end", title_from_metadata(std::string("StreamTitle='A - B\0\0\0", 22), t) && t == "A - B");
    check("title: none", !title_from_metadata("StreamUrl='x';", t));

    auto list = playlist_entries("[playlist]\r\nNumberOfEntries=2\r\nFile1=http://a/1\r\nTitle1=x\r\nFile2=/2\r\n", u);
    check("playlist: PLS", list.size() == 2 && list[0] == "http://a/1" && list[1] == "http://h.test:81/2");
    list = playlist_entries("\xEF\xBB\xBF#EXTM3U\n#EXTINF:1,x\nhttp://a/1\n\n  b.mp3  \n", u);
    check("playlist: M3U", list.size() == 2 && list[0] == "http://a/1" && list[1] == "http://h.test:81/dir/b.mp3");
    const std::string text = "http://a/1\n", mp3 = load("tone440.mp3");
    check("playlist: known by its type", looks_like_playlist("audio/x-mpegurl", "/x", (const uint8_t *)text.data(), text.size()));
    check("playlist: known by its name", looks_like_playlist("", "/x.M3U?a", (const uint8_t *)text.data(), text.size()));
    check("playlist: MP3 data is not one", !looks_like_playlist("audio/x-mpegurl", "/x.m3u", (const uint8_t *)mp3.data(), mp3.size()));
    check("playlist: a web page is not one", !looks_like_playlist("text/html", "/", (const uint8_t *)"<html>", 6));

    check("json: quotes, control, broken UTF-8", json_utf8("a\"b\\c\n\xC3\xA9\xFF\xE2\x82\xAC") == "\"a\\\"b\\\\c\xC3\xA9\xE2\x82\xAC\"");
    check("json: cut between characters", json_utf8("ab\xE2\x82\xAC", 4) == "\"ab\"");

    check("volume: no position", near(audio_stream_volume(1.0f, false, false, 0, 0), 0.7, 0.001));
    check("volume: at the source", near(audio_stream_volume(1.0f, true, true, 0, 50), 0.8, 0.001));
    check("volume: 20 of 50 m (PC measured 0.48)", near(audio_stream_volume(1.0f, true, true, 20, 50), 0.48, 0.001));
    check("volume: outside", audio_stream_volume(1.0f, true, true, 60, 50) == 0.0f);
    check("volume: no ped, no distance, NaN", audio_stream_volume(1, true, false, 0, 50) == 0.0f &&
                                                  audio_stream_volume(1, true, true, 0, 0) == 0.0f &&
                                                  audio_stream_volume(1, true, true, NAN, 50) == 0.0f);
    check("volume: radio at half", near(audio_stream_volume(0.5f, false, false, 0, 0), 0.35, 0.001));
    check("volume: phone slider at 80 (GTA factor 1.25)", near(audio_stream_volume(1.25f, false, false, 0, 0), 0.875, 0.001) &&
                                                              near(audio_stream_volume(1.25f, true, true, 25, 50), 0.5, 0.001));
    check("volume: phone slider at 100 stays at most 1", audio_stream_volume(1.5625f, false, false, 0, 0) == 1.0f &&
                                                             audio_stream_volume(1.5625f, true, true, 0, 50) == 1.0f);
}

void decoder_checks()
{
    const std::string mp3 = load("tone440.mp3"), low = load("tone660.mp3"), ogg = load("tone880.ogg"), ogg2 = load("tone550.ogg");
    check("test tones found", mp3.size() > 20000 && low.size() > 10000 && ogg.size() > 5000 && ogg2.size() > 5000);
    const Meter whole = decode(mp3, mp3.size());
    check("mp3: 440 Hz stereo 44100, 4 s", whole.rate == 44100 && whole.channels == 2 && near(whole.tone(), 440, 12) &&
                                                near(whole.seconds_total, 4.05, 0.1));
    for (size_t step : {(size_t)1, (size_t)7, (size_t)1000, (size_t)4096})
        check(("mp3: same samples in pieces of " + std::to_string(step)).c_str(), decode(mp3, step).frames == whole.frames);
    const Meter m2 = decode(low, 4096);
    check("mp3: 660 Hz mono 22050 (MPEG 2)", m2.rate == 22050 && m2.channels == 1 && near(m2.tone(), 660, 20));
    std::string tag = std::string("ID3\x04\0\0\0\x12\x4F\x40", 10);  // 0x12 << 14 | 0x4F << 7 | 0x40 bait
    tag += std::string((0x12u << 14 | 0x4Fu << 7 | 0x40u), '\xFF');
    check("mp3: big ID3 tag skipped", near((double)decode(tag + mp3, 3000).frames, (double)whole.frames, 2400));
    check("mp3: joins in the middle", near(decode(mp3.substr(10001), 4096).tone(), 440, 8));
    std::string noisy;
    for (int i = 0; i < 40000; i++)
        noisy += (char)(i * 7919 >> 3);
    check("mp3: noise before the sound", near(decode(noisy + mp3 + noisy + mp3, 4096).seconds_total, 8.1, 0.4));
    bool fine = true;
    check("mp3: 300 KB without a frame is given up", (decode(std::string(300000, 'x'), 4096, "", nullptr, &fine), !fine));

    const Meter o = decode(ogg, ogg.size());
    check("ogg: 880 Hz stereo 44100, 4 s, tags", o.rate == 44100 && o.channels == 2 && near(o.tone(), 880, 8) &&
                                                     near(o.seconds_total, 4.0, 0.1) && o.song == "Tone Maker/Eight Eighty;");
    check("ogg: same samples byte by byte", decode(ogg, 1).frames == o.frames);
    const Meter chain = decode(ogg + ogg2 + ogg, 999);
    check("ogg: chained songs, rate changes", chain.changes == 2 && near(chain.seconds_total, 12.0, 0.3) &&
                                                  chain.song == "Tone Maker/Eight Eighty;Tone Maker/Five Fifty;Tone Maker/Eight Eighty;");
    check("ogg: damaged in the middle goes on", near(decode(ogg.substr(0, 6000) + noisy.substr(0, 3000) + ogg.substr(9000), 777).tone(), 880, 60));

    struct { int channels, bits; bool is_float; } Kinds[] = {{1, 8, false}, {2, 16, false}, {1, 24, false}, {6, 32, false}, {2, 32, true}};
    for (auto &k : Kinds)
    {
        const Meter w = decode(wav(24000, k.channels, k.bits, k.is_float, 1.0, 500, true), 101);
        char name[80];
        snprintf(name, sizeof(name), "wav: %d channels %d bit%s", k.channels, k.bits, k.is_float ? " float" : "");
        check(name, w.rate == 24000 && w.channels == (k.channels == 1 ? 1 : 2) && w.frames == 24000 && near(w.tone(), 500, 3));
    }
    std::string why;
    decode("fLaC....", 8, "", &why);
    check("flac: named", why == "FLAC");
    decode(std::string("\xFF\xF1\x50\x80\x01\x1F\xFC\0", 8), 8, "", &why);
    check("aac: named", why == "AAC");
    decode("<html></html>", 13, "text/html; charset=utf-8", &why);
    check("web page: named", why.find("not audio") == 0);
    decode(std::string("OggS\0\x02", 6) + std::string(20, '\0') + "\x01\x13OpusHead", 38, "", &why);
    check("opus: named", why == "Opus");
}

std::string read_all(const std::string &url, std::string *error = nullptr, uint64_t from = 0, HttpStream **keep = nullptr)
{
    static std::atomic<bool> never{false};
    HttpStream *h = new HttpStream(never);
    std::string all;
    if (h->open(url, from))
    {
        uint8_t b[1500];
        int n;
        while ((n = h->read(b, sizeof(b))) > 0)
            all.append((const char *)b, (size_t)n);
        if (n == HttpStream::End && error)
            *error = "";
    }
    if (error && !h->error().empty())
        *error = h->error();
    if (keep)
        *keep = h;
    else
        delete h;
    return all;
}

// Laluan server hidup sampai ujian tamat, jadi data yang mereka pegang lewat rujukan mesti static
void http_checks()
{
    static const std::string mp3 = load("tone440.mp3");
    static std::string seen;
    std::string e;
    auto page = [](const char *path, std::function<void(const Visit &)> f) { Web.pages[path] = std::move(f); };
    page("/plain.mp3", [&](const Visit &v) {
        seen = v.head;
        v.send(ok_head("audio/mpeg", mp3.size()) + mp3);
    });
    check("http: file with a length", read_all(Web.url("/plain.mp3"), &e) == mp3 && e.empty());
    check("http: request like SA-MP PC", seen.find("GET /plain.mp3 HTTP/1.1\r\n") == 0 && seen.find("User-Agent: SA-MP/0.3\r\n") != std::string::npos &&
                                              seen.find("Icy-MetaData: 1\r\n") != std::string::npos && seen.find("Host: 127.0.0.1:") != std::string::npos);
    page("/close.mp3", [&](const Visit &v) { v.send("HTTP/1.0 200 OK\r\n\r\n" + mp3); });
    check("http: file that ends by closing", read_all(Web.url("/close.mp3"), &e) == mp3 && e.empty());
    page("/chunked.mp3", [&](const Visit &v) {
        v.send("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n" + chunked(mp3, {1, 777, 8192, 3, 20000}));
    });
    check("http: chunked", read_all(Web.url("/chunked.mp3"), &e) == mp3 && e.empty());
    page("/lf.mp3", [&](const Visit &v) { v.send("HTTP/1.0 200 OK\nContent-Length: 5\n\nhelloEXTRA"); });
    check("http: line feeds only, extra bytes ignored", read_all(Web.url("/lf.mp3"), &e) == "hello" && e.empty());

    static std::string icy;
    const std::string meta = std::string("StreamTitle='One - Two';") + std::string(8, '\0');
    for (size_t at = 0; at < mp3.size(); at += 4096)
        icy += mp3.substr(at, 4096) + (at == 4096 ? std::string(1, (char)(meta.size() / 16)) + meta : std::string(1, '\0'));
    page("/icy.mp3", [&](const Visit &v) { v.send("ICY 200 OK\r\nicy-name: My Radio \r\nicy-metaint: 4096\r\n\r\n" + icy); });
    HttpStream *h = nullptr;
    const bool same = read_all(Web.url("/icy.mp3"), &e, 0, &h).compare(0, mp3.size(), mp3) == 0;
    std::string title;
    check("icy: metadata removed, station and title read", same && h->station() == "My Radio" && h->take_title(title) &&
                                                               title == "One - Two" && !h->take_title(title));
    check("icy: closing a radio is a lost connection", h->live() && e.find("closed") != std::string::npos);
    delete h;

    page("/r1", [&](const Visit &v) { v.send("HTTP/1.1 302 Found\r\nLocation: /r2?a b\r\nContent-Length: 0\r\n\r\n"); });
    page("/r2?a%20b", [&](const Visit &v) { v.send("HTTP/1.1 301 Moved\r\nlocation: " + Web.url("/plain.mp3") + "\r\n\r\n"); });
    check("http: redirects", read_all(Web.url("/r1"), &e) == mp3 && e.empty());
    page("/loop", [&](const Visit &v) { v.send("HTTP/1.1 302 Found\r\nLocation: /loop\r\n\r\n"); });
    check("http: redirect loop ends", read_all(Web.url("/loop"), &e).empty() && e == "too many redirects");
    check("http: 404", read_all(Web.url("/none"), &e).empty() && e.find("HTTP 404") == 0);
    page("/junk", [&](const Visit &v) { v.send("SSH-2.0-OpenSSH\r\n"); });
    check("http: not an HTTP server", read_all(Web.url("/junk"), &e).empty() && e.find("not an HTTP server") != std::string::npos);
    page("/endless", [&](const Visit &v) {
        v.send("HTTP/1.1 200 OK\r\n");
        for (int i = 0; i < 5000 && v.send("X-Header: " + std::string(100, 'a') + "\r\n"); i++)
            ;
    });
    check("http: endless header", read_all(Web.url("/endless"), &e).empty() && e.find("no end") != std::string::npos);
    page("/half.mp3", [&](const Visit &v) { v.send(ok_head("audio/mpeg", mp3.size()) + mp3.substr(0, 9000)); });
    check("http: half a file is a lost connection", read_all(Web.url("/half.mp3"), &e).size() == 9000 && e == "connection lost");
    page("/badchunk", [&](const Visit &v) { v.send("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\nabc"); });
    check("http: broken chunk", read_all(Web.url("/badchunk"), &e).empty() && e == "bad chunk");
    page("/range.mp3", [&](const Visit &v) {
        const size_t from = (size_t)atoi(v.field("Range: bytes=").c_str());
        v.send("HTTP/1.1 206 Partial Content\r\nContent-Length: " + std::to_string(mp3.size() - from) + "\r\n\r\n" + mp3.substr(from));
    });
    check("http: rest of a file (range)", read_all(Web.url("/range.mp3"), &e, 5000) == mp3.substr(5000) && e.empty());
    check("http: rest of a file, server without range", read_all(Web.url("/plain.mp3"), &e, 5000) == mp3.substr(5000) && e.empty());
    check("http: nobody listens", read_all("http://127.0.0.1:1/x", &e).empty() && e.find("cannot connect") == 0);
    check("http: unknown host", read_all("http://no-such-host.invalid/x", &e).empty() && e.find("host not found") == 0);

    page("/silent", [&](const Visit &v) {
        v.send(ok_head("audio/mpeg", 100000));
        std::this_thread::sleep_for(std::chrono::seconds(3));
    });
    std::atomic<bool> stop{false};
    HttpStream s(stop);
    const bool opened = s.open(Web.url("/silent"));
    std::thread t([&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        stop = true;
    });
    const double start = seconds();
    uint8_t b[16];
    const int n = s.read(b, 16);
    check("http: stop interrupts a silent server", opened && n == HttpStream::Lost && seconds() - start < 0.8);
    t.join();
}

void stream_checks()
{
    static const std::string mp3 = load("tone440.mp3"), low = load("tone660.mp3"), ogg = load("tone880.ogg"), ogg2 = load("tone550.ogg");
    auto page = [](const char *path, std::function<void(const Visit &)> f) { Web.pages[path] = std::move(f); };

    // fail biasa sampai habis
    mark();
    play(Web.url("/plain.mp3"));
    check("stream: MP3 file plays", LOGGED("audio stream: playing, 44100 Hz stereo", 3) && LOGGED("FAKE vehicle radio off", 1));
    check("stream: volume 0.7 without a position", count_log("FAKE audio out gain 0.70") == 1);
    check("stream: the tone is right", LOGGED("FAKE audio heard 2", 4) && tone_is(440));
    check("stream: ends by itself, vehicle radio back", LOGGED("audio stream stopped: the end of the file", 6) && count_log("FAKE vehicle radio back") == 1);
    check("stream: the whole file was heard", near(atof(last_line("FAKE audio out closed").c_str() + last_line("FAKE audio out closed").find("closed, ") + 8), 4.05, 0.15));
    check("stream: no island without a title", count_log("Now playing") == 0);
    check("stream: inactive after the end", !audio_stream_active());

    // OGG dengan tag, menu GTA, kuat radio
    page("/song.ogg", [&](const Visit &v) { v.send(ok_head("application/ogg", ogg.size()) + ogg); });
    mark();
    play(Web.url("/song.ogg"));
    check("stream: OGG file plays, title on the island", LOGGED("now playing \"Tone Maker - Eight Eighty\"", 3) && count_log("Now playing: Tone Maker - Eight Eighty") == 1);
    fake_menu(true);
    check("stream: silent while the GTA menu is open", LOGGED("FAKE audio out gain 0.00", 1));
    fake_menu(false);
    fake_radio_volume(0.5f);
    check("stream: follows the radio volume", LOGGED("FAKE audio out gain 0.35", 1));
    fake_radio_volume(1.0f);
    run_until([] { return fake_audio_heard() > 2.2; }, 4);
    check("stream: OGG tone", tone_is(880));
    stop_stream();
    check("stream: StopAudioStreamForPlayer closes at once", count_log("FAKE audio out closed") == 1 && !audio_stream_active() && count_log("FAKE vehicle radio back") == 1);

    // radio dengan tajuk; henti = server nampak sambungan ditutup
    page("/radio", [&](const Visit &v) {
        radio(v, "HTTP/1.0 200 OK\r\nContent-Type: audio/mpeg\r\nicy-name: Tone FM\r\nicy-metaint: 2048\r\n\r\n", mp3, 2048, 8000, 16000, 60,
              [](double t) { return std::string(t < 2.5 ? "First 'Song'; <b>Live</b>" : "Caf\xE9 \"Two\""); });
    });
    mark();
    play(Web.url("/radio"));
    check("radio: opens as a radio", LOGGED("opened: MP3, radio, station Tone FM", 3));
    check("radio: first title with the station", LOGGED("Now playing: First 'Song'; <b>Live</b>", 4) && last_line("note_srv").find("Tone FM") != std::string::npos);
    check("radio: next title (Windows-1252 text)", LOGGED("Caf\xC3\xA9", 12));
    check("radio: tone, no gaps", tone_is(440) && count_log("ran dry") == 0);
    const double stopped = seconds();
    stop_stream();
    check("radio: the server sees the goodbye", run_until([&] { return Web.closed_at("/radio") >= stopped; }, 2.0));

    // berkedudukan
    page("/radio2", [&](const Visit &v) { radio(v, "ICY 200 OK\r\nicy-name: Two\r\n\r\n", low, 1024, 4000, 20000, 60, nullptr); });
    mark();
    float at[3];
    game::ped_position(at);
    play(Web.url("/radio2"), true, at[0] + 20, at[1], at[2], 50);
    check("position: 20 of 50 m = 0.48", LOGGED("FAKE audio out gain 0.48", 3));
    game::set_position(at[0] + 80, at[1], at[2]);
    check("position: 60 m away = silent", LOGGED("FAKE audio out gain 0.00", 1));
    game::set_position(at[0] + 20, at[1], at[2]);
    check("position: at the source = 0.80", LOGGED("FAKE audio out gain 0.80", 1));
    game::set_position(at[0], at[1], at[2]);
    check("position: 22050 Hz mono", LOGGED("FAKE audio out: 22050 Hz mono", 1) && LOGGED("FAKE audio heard 2", 4) && tone_is(660));

    // ganti semasa main: hanya yang baru
    mark();
    play(Web.url("/song.ogg"));
    check("replace: old one stopped, new one plays", count_log("audio stream stopped: replaced") == 1 && LOGGED("FAKE audio out: 44100 Hz stereo", 3));
    check("replace: the vehicle radio stays off in between", count_log("FAKE vehicle radio back") == 0);
    // banyak permintaan sekali gus
    mark();
    for (int i = 0; i < 25; i++)
        play(Web.url(i % 2 ? "/radio" : "/silent"));
    play(Web.url("/song.ogg"));
    check("replace: the last of 26 requests plays", LOGGED("now playing \"Tone Maker - Eight Eighty\"", 6));
    // kuat radio 0: yang baru tak dimulakan (macam PC), yang lama tetap dihentikan
    mark();
    fake_radio_volume(0.0f);
    play(Web.url("/radio"));
    run(0.2);
    check("replace: with the radio volume at 0 only the old one stops", LOGGED("audio stream ignored: the radio volume", 1) &&
          count_log("FAKE audio out closed") == 1 && count_log("FAKE vehicle radio back") == 1 && !audio_stream_active());
    fake_radio_volume(1.0f);
    stop_stream();

    // senarai main
    page("/list.pls", [&](const Visit &v) {
        const std::string l = "[playlist]\nFile1=" + Web.url("/none") + "\nFile2=/list.m3u\nNumberOfEntries=2\n";
        v.send(ok_head("audio/x-scpls", l.size()) + l);
    });
    page("/list.m3u", [&](const Visit &v) { v.send("HTTP/1.0 200 OK\r\n\r\n#EXTM3U\r\nhttp://127.0.0.1:1/dead\r\nplain.mp3\r\n"); });
    mark();
    play(Web.url("/list.pls"));
    check("playlist: PLS -> M3U -> second entry", LOGGED("audio stream: playing, 44100 Hz stereo", 4));
    stop_stream();
    page("/self.m3u", [&](const Visit &v) { v.send("HTTP/1.0 200 OK\r\n\r\n#EXTM3U\r\n/self.m3u\r\n"); });
    mark();
    play(Web.url("/self.m3u"));
    check("playlist: one that names itself ends", LOGGED("playlist inside playlist", 3) && LOGGED("audio stream stopped", 1));
    page("/hls.m3u8", [&](const Visit &v) { v.send("HTTP/1.0 200 OK\r\n\r\n#EXTM3U\n#EXT-X-TARGETDURATION:10\n#EXTINF:9,\nseg1.ts\n"); });
    mark();
    play(Web.url("/hls.m3u8"));
    check("playlist: HLS is named", LOGGED("format not supported: HLS", 3));

    // radio putus: sambung semula sendiri
    page("/drop", [&](const Visit &v) {
        radio(v, "HTTP/1.0 200 OK\r\nicy-name: Drop FM\r\nicy-metaint: 1024\r\n\r\n", mp3, 1024, 8000, 24000, v.count == 0 ? 1.5 : 30,
              [](double) { return std::string("Same - Song"); });
    });
    mark();
    play(Web.url("/drop"));
    check("reconnect: the radio closed the connection", LOGGED("the radio closed the connection, reconnect in 1 s", 6));
    check("reconnect: plays on", run_until([] { return fake_audio_heard() > 6.5; }, 10) && Web.seen("/drop") == 2 && tone_is(440));
    check("reconnect: the same title is shown once", count_log("now playing \"Same - Song\"") == 1);
    stop_stream();

    // fail putus separuh jalan: baki diminta dengan Range, bunyi bersambung
    auto cut_file = [&](const Visit &v) {
        const size_t from = (size_t)atoi(v.field("Range: bytes=").c_str());
        const std::string rest = mp3.substr(from);
        v.send("HTTP/1.1 " + std::string(from ? "206 Partial Content" : "200 OK") + "\r\nContent-Type: audio/mpeg\r\nContent-Length: " +
               std::to_string(rest.size()) + "\r\n\r\n" + rest.substr(0, v.count < 2 ? 12000 : rest.size()));
    };
    page("/cut.mp3", cut_file);
    page("/cut2.mp3", cut_file);
    mark();
    play(Web.url("/cut.mp3"));
    check("file cut twice: heard to the end", LOGGED("audio stream stopped: the end of the file", 14) && Web.seen("/cut.mp3") == 3);
    check("file cut twice: nothing lost", near(atof(last_line("FAKE audio out closed").c_str() + last_line("FAKE audio out closed").find("closed, ") + 8), 4.05, 0.15));

    // server lebih lambat dari lagu
    page("/slow", [&](const Visit &v) { radio(v, "HTTP/1.0 200 OK\r\nicy-name: Slow\r\n\r\n", mp3, 512, 5000, 20000, 20, nullptr); });
    mark();
    play(Web.url("/slow"));
    check("slow radio: fills up again and goes on", LOGGED("the network is slower than the music", 12) && run_until([] { return count_log("FAKE audio out plays") >= 2; }, 6));
    stop_stream();

    // format bertukar dalam satu stream
    page("/chain.ogg", [&](const Visit &v) { v.send(ok_head("audio/ogg", ogg.size() + ogg2.size()) + ogg + ogg2); });
    mark();
    play(Web.url("/chain.ogg"));
    check("chained OGG: both songs heard", LOGGED("audio stream stopped: the end of the file", 14) && count_log("FAKE audio out: 32000 Hz mono") == 1 &&
                                               count_log("while") == 0);
    check("chained OGG: 8 s heard", near(atof(last_line("FAKE audio out closed").c_str() + last_line("FAKE audio out closed").find("closed, ") + 8), 8.0, 0.2));

    // tak boleh dibuka
    mark();
    play("http://127.0.0.1:1/x.mp3");
    check("dead server: said in the log, radio back", LOGGED("cannot connect to 127.0.0.1:1 (nothing played)", 3) && LOGGED("FAKE vehicle radio back", 1) && !audio_stream_active());
    mark();
    play(door("expired", "/song.ogg"));
    check("https: a refused certificate is said in the log", LOGGED("its certificate has expired (nothing played)", 3) && LOGGED("audio stream stopped", 1));
    mark();
    play(door("tls13", "/radio"));
    check("https: a radio plays", LOGGED("localhost opened: MP3, radio, station Tone FM, TLS 1.3", 3) && LOGGED("FAKE audio heard 4", 8) && tone_is(440) &&
                                       count_log("ran dry") == 0);
    mark();
    for (int i = 0; i < 24; i++)
        play(i % 3 ? door(i % 2 ? "tls13" : "tls12", "/radio") : door("silent", "/x"));
    play(door("tls12", "/song.ogg"));
    check("https: the last of 25 requests plays", LOGGED("now playing \"Tone Maker - Eight Eighty\"", 6));
    stop_stream();
    mark();
    play(door("tls12", "/cut2.mp3"));
    check("https: file cut twice, heard to the end", LOGGED("audio stream stopped: the end of the file", 14) && Web.seen("/cut2.mp3") == 3 &&
          near(atof(last_line("FAKE audio out closed").c_str() + last_line("FAKE audio out closed").find("closed, ") + 8), 4.05, 0.15));
    page("/page", [&](const Visit &v) { v.send(ok_head("text/html", 6) + "<html>"); });
    mark();
    play(Web.url("/page"));
    check("web page: said in the log", LOGGED("format not supported: not audio", 2));
    mark();
    play("");
    check("empty url: nothing", !audio_stream_active());
    fake_radio_volume(0.0f);
    play(Web.url("/plain.mp3"));
    check("radio volume 0: not started (like SA-MP PC)", !audio_stream_active() && count_log("the radio volume in the game settings is 0") == 1);
    fake_radio_volume(1.0f);

    // putus dari server SA-MP
    mark();
    play(Web.url("/radio"));
    LOGGED("audio stream: playing", 3);
    audio_stream_reset();
    check("disconnect: stream closed", !audio_stream_active() && count_log("FAKE audio out closed") == 1 && count_log("FAKE vehicle radio back") == 1);
    // paket rosak
    RakNet::BitStream bad;
    bad.Write((uint8_t)200);
    bad.Write("http", 4);
    send_to_client(41, bad);
    check("short packet: ignored", !audio_stream_active());
}

void sound_checks()
{
    mark();
    sound(1052, 1, 2, 3);
    check("sound 1052: one shot at the position", count_log("FAKE sound 1052 at (1.0, 2.0, 3.0)") == 1);
    sound(1057, NAN, 2, 3);
    check("sound with a broken position: in the ears", count_log("FAKE sound 1057 at (0.0, 0.0, 0.0)") == 1);
    sound(5);
    check("sound 5: music track", count_log("FAKE music track 5") == 1);
    sound(1);
    check("sound 1: weather muted", weather_sounds_muted());
    sound(0);
    check("sound 0: track stopped, weather back, no mission sound to clear", count_log("FAKE music track stop") == 1 && !weather_sounds_muted() &&
                                                                                 count_log("FAKE mission sound cleared") == 0);
    sound(3200, 4, 5, 6);
    check("sound 3200: loading", count_log("FAKE mission sound 3200 loading, at (4.0, 5.0, 6.0)") == 1);
    run(0.1);
    check("sound 3200: plays once when it is ready", count_log("FAKE mission sound plays after 3 polls") == 1);
    sound(2000);
    check("sound 2000: the old one is cleared first", count_log("FAKE mission sound cleared") == 1);
    sound(0);
    run(0.1);
    check("sound 0: a loading sound never plays", count_log("FAKE mission sound cleared") == 2 && count_log("FAKE mission sound plays") == 1);
    sound(45401);
    sound(70000);
    sound(0xFFFFFFFFu);
    check("sound ids outside the game's table: ignored", count_log("not in the game data") == 1 && count_log("no such sound, ignored") == 2);
    sound(7);
    sound(1);
    mark();
    sounds_reset();
    check("disconnect: server sounds stopped", count_log("FAKE music track stop") == 1 && !weather_sounds_muted());
    sounds_reset();
    check("disconnect: nothing twice", count_log("FAKE music track stop") == 1);
    mark();
    sound(1187);  // lagu yang main sampai dihentikan (muzik log masuk), 1000 = bunyi helikopter mati
    sound(1000);
    sounds_reset();
    check("disconnect: music started by a script sound stops, helicopters are heard again",
          count_log("FAKE music track stop") == 1 && count_log("FAKE sound 1001") == 1);
    sound(1056);
    sounds_reset();
    check("disconnect: helicopters are left alone otherwise", count_log("FAKE sound 1001") == 1);

    auto crime = [](uint32_t in_vehicle, uint32_t model, uint32_t colour, uint32_t id, float x) {
        RakNet::BitStream bs;
        bs.Write((uint16_t)3);
        bs.Write(in_vehicle);
        bs.Write(model);
        bs.Write(colour);
        bs.Write(id);
        write_floats(bs, {x, 2, 3});
        send_to_client(112, bs);
    };
    mark();
    crime(1, 411, 3, 4, 100);
    check("crime: suspect in a vehicle", count_log("FAKE police radio: crime 4 at (100.0, 2.0, 3.0), vehicle model 411 colour 3") == 1);
    crime(0, 411, 3, 22, 100);
    check("crime: suspect on foot", count_log("FAKE police radio: crime 22 at (100.0, 2.0, 3.0), vehicle model 0") == 1);
    crime(1, 612, 3, 5, 100);
    check("crime: not a vehicle model", count_log("FAKE police radio: crime 5 at (100.0, 2.0, 3.0), vehicle model 0") == 1);
    crime(1, 411, 3, 1, 100);
    crime(1, 411, 3, 23, 100);
    crime(1, 411, 3, 4, INFINITY);
    check("crime: bad number or place ignored", count_log("FAKE police radio") == 3);

    auto shop = [](std::string name) {
        name.resize(32, '\0');
        RakNet::BitStream bs;
        bs.Write(name.data(), 32);
        send_to_client(33, bs);
    };
    mark();
    shop("FDPIZA");
    check("shop: name given to the game", count_log("FAKE shop name \"FDPIZA\"") == 1);
    shop("");
    check("shop: empty clears", count_log("FAKE shop name \"\"") == 1);
    shop("ELEVENCHARS");
    shop(std::string(32, 'A'));
    shop("A B");
    check("shop: names GTA cannot have", count_log("FAKE shop name") == 2 && count_log("not a GTA shop name") == 1);
    shop(std::string("FDBURG\0\xCC\x7F leftover bytes \xFF\xFE..\x01\x02", 32));  // open.mp: medan 32 bait tak dikosongkan
    check("shop: junk after the end of the name", count_log("FAKE shop name \"FDBURG\"") == 1);
}

// ---------------------------------------------------------------- https
std::string big_file(size_t n)
{
    std::string s;
    for (uint32_t x = 1; s.size() < n; x = x * 1664525u + 1013904223u)
        s.append((const char *)&x, 4);
    return s;
}

void https_checks()
{
    // senarai akar sebenar app: setiap sijil mesti difahami dengan tetapan Mbed TLS kita
    std::ifstream f("source/ui/mcui/ca/cacert.pem", std::ios::binary);
    const std::string mozilla((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    int listed = 0;
    for (size_t at = 0; (at = mozilla.find("-----BEGIN CERTIFICATE-----", at)) != std::string::npos; ++at)
        ++listed;
    check(("https: all " + std::to_string(listed) + " Mozilla root certificates are understood").c_str(),
          listed > 50 && mc_tls_set_roots((const unsigned char *)mozilla.c_str(), mozilla.size() + 1) == listed);

    std::string e;
    static const std::string mp3 = load("tone440.mp3"), big = big_file(6000000);
    auto page = [](const char *path, std::function<void(const Visit &)> f) { Web.pages[path] = std::move(f); };
    struct Case
    {
        const char *name, *expect;
    };
    for (const Case &c : {Case{"tls13", "TLS 1.3"}, Case{"tls12", "TLS 1.2"}, Case{"chacha", "TLS 1.2"}, Case{"cbc", "TLS 1.2"}, Case{"ecdsa", "TLS 1.3"}})
    {
        HttpStream *h = nullptr;
        const bool same = read_all(door(c.name, "/plain.mp3"), &e, 0, &h) == mp3 && e.empty();
        check((std::string("https: whole file, ") + c.name).c_str(), same && std::string(h->security()) == c.expect);
        delete h;
    }
    page("/big", [&](const Visit &v) { v.send(ok_head("audio/mpeg", big.size()) + big); });
    const double start = seconds();
    check("https: 6 MB file", read_all(door("tls13", "/big"), &e) == big && e.empty() && seconds() - start < 10);
    check("https: by address", read_all("https://127.0.0.1:" + std::to_string(Doors["tls13"]) + "/plain.mp3", &e) == mp3 && e.empty());
    check("https: 404", read_all(door("tls13", "/none"), &e).empty() && e == "HTTP 404 from localhost");

    for (const Case &c : {Case{"expired", "its certificate has expired"}, Case{"future", "its certificate is not valid yet"},
                          Case{"othername", "its certificate belongs to another host"}, Case{"unknown", "its certificate is not from a known authority"},
                          Case{"nochain", "its certificate is not from a known authority"}, Case{"static", "TLS error"}, Case{"cut", "the server closed the connection"}})
        check((std::string("https: refused, ") + c.name).c_str(),
              read_all(door(c.name, "/plain.mp3"), &e).empty() && e.find(std::string("no secure connection to localhost: ") + c.expect) == 0);
    check("https: a plain http server", read_all("https://localhost:" + std::to_string(Web.port) + "/plain.mp3", &e).empty() &&
                                            e.find("no secure connection to localhost: ") == 0);
    check("http: a TLS server", read_all("http://localhost:" + std::to_string(Doors["tls13"]) + "/plain.mp3", &e).empty() && !e.empty());

    page("/up", [&](const Visit &v) { v.send("HTTP/1.1 302 Found\r\nLocation: " + door("tls13", "/down") + "\r\n\r\n"); });
    page("/down", [&](const Visit &v) { v.send("HTTP/1.1 302 Found\r\nLocation: " + Web.url("/plain.mp3") + "\r\n\r\n"); });
    check("https: redirect http -> https -> http", read_all(Web.url("/up"), &e) == mp3 && e.empty());
    page("/old.mp3", [&](const Visit &v) { v.send("HTTP/1.0 200 OK\r\nContent-Type: audio/mpeg\r\n\r\n" + mp3); });
    check("https: file without a length", read_all(door("tls13", "/old.mp3"), &e) == mp3 && e.empty());
    check("https: server that leaves without a goodbye", read_all(door("rude", "/old.mp3"), &e) == mp3 && e.empty() &&
                                                             read_all(door("rude", "/plain.mp3"), &e) == mp3 && e.empty());

    std::atomic<bool> stop{false};
    std::thread t([&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        stop = true;
    });
    const double asked = seconds();
    HttpStream s(stop);
    const bool opened = s.open(door("silent", "/x"));
    check("https: stop interrupts a server that never answers", !opened && seconds() - asked < 0.8);
    t.join();
}
}  // namespace

int main(int argc, char **argv)
{
    signal(SIGPIPE, SIG_DFL);  // SIGPIPE mesti tak pernah berlaku (MSG_NOSIGNAL)
    Data = argc > 1 ? argv[1] : "tools/stream_check/data";
    Web.start();
    mc_samp_setup(1, "Stream_Test");
    RakClientInterface *k = fake_client();
    register_sounds_rpcs(k);
    register_audio_stream_rpcs(k);
    register_state_rpcs(k);
    url_checks();
    decoder_checks();
    http_checks();
    start_doors();
    https_checks();
    sound_checks();
    stream_checks();
    printf("%d checks failed\n", Failed);
    fflush(stdout);
    _exit(Failed ? 1 : 0);  // thread server masih hidup
}
