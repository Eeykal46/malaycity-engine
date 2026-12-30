// C++, source/samp/core/audio_stream.cpp, semua platform. Lihat audio_stream.h.
// Rujukan: nota PC sa-engine (samp-rs/docs/phase3/m9-notes.md + trace-notes.md "Audio (TRACE-8)", diukur pada samp.dll
// 0.3.7), client Android lama samp/audiostream.cpp, format open.mp Shared/NetCode/core.hpp PlayAudioStreamForPlayer.
// Beza sengaja dengan PC: baris chat "Audio stream: <url>" dan baris tajuk bawah kiri = log + notifikasi pulau (peraturan
// projek: notifikasi lain, chat lain); fail habis / gagal dibuka = radio GTA hidup semula (PC kekal senyap sampai 42);
// radio yang putus disambung semula sendiri (telefon bertukar WiFi / 4G).
#include "audio_stream.h"

#include "audio_decoder.h"
#include "client_settings.h"
#include "game.h"
#include "http_stream.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "text.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace mcsamp
{
namespace
{
constexpr int ChunkMs = 100;            // satu ketul PCM = satu penimbal OpenAL
constexpr int DecodedLimitMs = 5000;    // PCM menunggu thread game (thread latar berhenti membaca bila penuh)
constexpr int StartMs = 1000;           // bunyi mula bila ada sebanyak ni
constexpr int RefillMs = 2000;          // lepas terputus-putus (rangkaian lambat), kumpul lebih sikit
constexpr int MaxWorkers = 4;           // thread latar serentak (DNS yang tersekat tak boleh dihentikan)
constexpr int MaxReconnects = 6;
constexpr uint32_t TitleGapMs = 8000;   // notifikasi tajuk paling kerap (radio tukar tajuk iklan setiap beberapa saat)

struct Chunk
{
    int rate = 0, channels = 0;
    std::vector<int16_t> pcm;
    int ms() const { return rate && channels ? (int)((int64_t)(pcm.size() / (size_t)channels) * 1000 / rate) : 0; }
};

// Dikongsi thread game + satu thread latar. Hidup sampai dua-dua lepaskan (shared_ptr), jadi henti = tanda sahaja.
struct Session
{
    std::atomic<bool> stop{false};
    std::string url;

    std::mutex lock;
    std::condition_variable room;
    std::deque<Chunk> chunks;
    int decoded_ms = 0;
    bool done = false;                 // thread latar habis: tiada ketul baru
    std::string title, station;        // UTF-8
    bool title_new = false;
};

std::shared_ptr<Session> Now;
bool Started, Playing, Announced;
int NeedMs;
uint32_t PlayTime, TitleTime;
bool TitleWaiting;
float PosX, PosY, PosZ, Distance;
bool UsePosition;
int QueueRate, QueueChannels;
unsigned PlayLogs, StopLogs, Underruns;
std::atomic<int> Workers{0};
bool ThreadsOff;

bool log_ok(unsigned &count)
{
    return ++count <= 200 || count % 100 == 0;
}

// Teks server (tajuk ICY): UTF-8 yang sah kekal, selain tu Windows-1252 macam PC
std::string to_utf8(const std::string &s)
{
    for (size_t i = 0; i < s.size();)
    {
        const uint8_t c = (uint8_t)s[i];
        const int n = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
        bool ok = n > 0 && i + (size_t)n <= s.size();
        for (int k = 1; ok && k < n; ++k)
            ok = ((uint8_t)s[i + (size_t)k] & 0xC0) == 0x80;
        if (!ok)
            return utf8_cp1252(s.c_str(), 400);
        i += (size_t)n;
    }
    return s.substr(0, 400);
}

// ---------------------------------------------------------------- thread latar

class Worker : public AudioSink
{
public:
    explicit Worker(std::shared_ptr<Session> s) : s_(std::move(s)), http_(s_->stop) {}

    void run()
    {
        std::string error;
        int tries = 0;
        if (open(s_->url, 0, error))
            for (;;)
            {
                const uint32_t played = frames_ms_;
                if (stream(error))
                    break;  // fail habis dengan elok
                if (s_->stop || !decoder_ || !(http_.live() || http_.length() >= 0))
                    break;
                if (frames_ms_ - played > 30000)
                    tries = 0;  // sudah lama elok: putus baru, kiraan baru
                if (!reconnect(tries, error))
                    break;
                error.clear();
            }
        if (s_->stop)
            return;  // tiada log selepas henti: app mungkin sedang ditutup
        flush();
        if (!error.empty())
            mc_samp_log("audio stream: %s%s", error.c_str(), frames_ms_ ? "" : " (nothing played)");
        std::lock_guard<std::mutex> k(s_->lock);
        s_->done = true;
    }

    // --- AudioSink
    void pcm(int rate, int channels, const int16_t *samples, int frames) override
    {
        if (rate < 4000 || rate > 192000 || channels < 1 || channels > 2)
            return;
        if (part_.rate != rate || part_.channels != channels)
        {
            flush();
            part_.rate = rate;
            part_.channels = channels;
        }
        part_.pcm.insert(part_.pcm.end(), samples, samples + frames * channels);
        frames_done_ += (uint64_t)frames;
        if (frames_done_ >= (uint64_t)rate / 100)
        {
            const uint32_t ms = (uint32_t)(frames_done_ * 1000 / (uint64_t)rate);
            frames_ms_ += ms;
            frames_done_ -= (uint64_t)ms * (uint64_t)rate / 1000;
        }
        if (part_.ms() >= ChunkMs)
            flush();
    }
    void tags(const char *artist, const char *title) override
    {
        // PC: "artist - title" bila dua-dua ada
        std::string t = artist[0] && title[0] ? std::string(artist) + " - " + title : title[0] ? title : artist;
        if (!t.empty())
            set_title(t);
    }

private:
    // Buka url (senarai main dibuka terus: entri dicuba satu-satu). decoder_ sedia bila true.
    bool open(const std::string &url, int depth, std::string &error)
    {
        if (!http_.open(url))
        {
            error = http_.error();
            return false;
        }
        head_.clear();
        uint8_t data[4096];
        while (head_.size() < 512)
        {
            const int n = http_.read(data, (int)sizeof(data));
            if (n <= 0)
            {
                if (n == HttpStream::Lost)
                {
                    error = http_.error();
                    return false;
                }
                break;
            }
            head_.insert(head_.end(), data, data + n);
        }
        if (looks_like_playlist(http_.content_type(), http_.url().path, head_.data(), head_.size()))
            return playlist(depth, error);

        std::string why;
        decoder_ = create_audio_decoder(head_.data(), head_.size(), http_.content_type(), why);
        if (!decoder_)
        {
            error = "format not supported: " + why;
            return false;
        }
        const std::string station = to_utf8(http_.station());
        mc_samp_log("audio stream: %s opened: %s%s%s%s%s%s", http_.url().host.c_str(), decoder_->name(),
                    http_.live() ? ", radio" : ", file", station.empty() ? "" : ", station ", station.c_str(),
                    *http_.security() ? ", " : "", http_.security());
        std::lock_guard<std::mutex> k(s_->lock);
        s_->station = station;
        return true;
    }

    bool playlist(int depth, std::string &error)
    {
        if (depth >= 3)
        {
            error = "playlist inside playlist inside playlist";
            return false;
        }
        std::string text((const char *)head_.data(), head_.size());
        uint8_t data[4096];
        int n = 0;
        while (text.size() < 65536 && (n = http_.read(data, (int)sizeof(data))) > 0)
            text.append((const char *)data, (size_t)n);
        if (text.find("#EXT-X-") != std::string::npos)
        {
            error = "format not supported: HLS";
            return false;
        }
        const std::vector<std::string> list = playlist_entries(text, http_.url());
        error = "empty playlist";
        for (const std::string &entry : list)
        {
            if (s_->stop)
                return false;
            if (open(entry, depth + 1, error))
                return true;
        }
        return false;
    }

    // Baca + nyahkod sampai habis. true = fail habis, false = putus / rosak / henti (error)
    bool stream(std::string &error)
    {
        if (!head_.empty())
        {
            if (!decoder_->feed(head_.data(), head_.size(), *this))
                return broken(error);
            head_.clear();
        }
        uint8_t data[4096];
        while (!s_->stop)
        {
            std::string title;
            const int n = http_.read(data, (int)sizeof(data));
            if (http_.take_title(title))
                set_title(title);
            if (n == HttpStream::End)
            {
                decoder_->finish(*this);
                if (!frames_ms_ && !frames_done_)
                    error = std::string("no ") + decoder_->name() + " sound in the data";
                return true;
            }
            if (n < 0)
            {
                error = http_.error();
                return false;
            }
            if (!decoder_->feed(data, (size_t)n, *this))
                return broken(error);
        }
        return false;
    }

    bool broken(std::string &error)
    {
        error = std::string("the data is not ") + decoder_->name();
        decoder_.reset();
        return false;
    }

    // Radio: sambung semula dengan penyahkod baru. Fail: sambung dari bait terakhir (Range), penyahkod sama.
    bool reconnect(int &tries, std::string &error)
    {
        static const int Wait[MaxReconnects] = {1, 2, 3, 5, 10, 20};
        const bool live = http_.live();
        const uint64_t from = live ? 0 : http_.position();
        const std::string url = live ? s_->url : http_.address();
        while (tries < MaxReconnects)
        {
            mc_samp_log("audio stream: %s, reconnect in %d s", error.c_str(), Wait[tries]);
            for (int i = 0; i < Wait[tries] * 10 && !s_->stop; ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            ++tries;
            if (s_->stop)
                return false;
            if (live)
            {
                flush();
                if (open(url, 0, error))
                    return true;
            }
            else if (http_.open(url, from))
                return true;
            else
                error = http_.error();
        }
        return false;
    }

    void set_title(const std::string &raw)
    {
        const std::string title = to_utf8(raw);
        std::lock_guard<std::mutex> k(s_->lock);
        if (title == s_->title)
            return;
        s_->title = title;
        s_->title_new = true;
    }

    // Ketul siap ke thread game; tunggu bila penuh (rangkaian ikut kelajuan main)
    void flush()
    {
        if (part_.pcm.empty())
            return;
        Chunk c;
        c.rate = part_.rate;
        c.channels = part_.channels;
        c.pcm.swap(part_.pcm);
        std::unique_lock<std::mutex> k(s_->lock);
        while (s_->decoded_ms >= DecodedLimitMs && !s_->stop)
            s_->room.wait_for(k, std::chrono::milliseconds(100));
        if (s_->stop)
            return;
        s_->decoded_ms += c.ms();
        s_->chunks.push_back(std::move(c));
    }

    std::shared_ptr<Session> s_;
    HttpStream http_;
    std::unique_ptr<AudioDecoder> decoder_;
    std::vector<uint8_t> head_;
    Chunk part_;
    uint64_t frames_done_ = 0;
    uint32_t frames_ms_ = 0;  // jumlah bunyi yang sudah dinyahkod
};

void start_worker()
{
    ++Workers;
    std::shared_ptr<Session> s = Now;
    std::thread([s] {
        {
            std::unique_ptr<Worker> w(new Worker(s));
            w->run();
        }
        --Workers;
    }).detach();
}

// ---------------------------------------------------------------- thread game

// radio_back = false: stream lain terus menggantikan (radio GTA tak hidup sekejap di antaranya)
void stop(const char *reason, bool radio_back = true)
{
    if (!Now)
        return;
    Now->stop = true;
    Now->room.notify_all();
    Now.reset();
    game::audio_out_close();
    if (radio_back)
        game::radio_restore();
    Started = Playing = false;
    TitleWaiting = false;
    if (reason && log_ok(StopLogs))
        mc_samp_log("audio stream stopped: %s", reason);
}

void play(const std::string &url)
{
    const bool audible = game::radio_volume() > 0.0f;
    stop("replaced by a new stream", url.empty() || !audible);
    if (url.empty())
        return;
    // PC: stream tak dimulakan langsung bila kuat radio GTA 0 (menaikkannya kemudian tak hidupkan stream)
    if (!audible)
    {
        mc_samp_log("audio stream ignored: the radio volume in the game settings is 0");
        return;
    }
    Now = std::make_shared<Session>();
    Now->url = url;
    Started = Playing = Announced = false;
    NeedMs = StartMs;
    Underruns = 0;
    QueueRate = QueueChannels = 0;
    TitleWaiting = false;
    TitleTime = 0;
}

float current_volume()
{
    if (game::menu_open())
        return 0.0f;  // PC: senyap dalam menu GTA
    float p[3] = {0.0f, 0.0f, 0.0f}, d = 0.0f;
    const bool ped = UsePosition && game::ped_position(p);
    if (ped)
        d = sqrtf((p[0] - PosX) * (p[0] - PosX) + (p[1] - PosY) * (p[1] - PosY) + (p[2] - PosZ) * (p[2] - PosZ));
    return audio_stream_volume(game::radio_volume(), UsePosition, ped, d, Distance);
}

// Tajuk lagu: notifikasi pulau (PC: baris "<title> - <station>" bawah kiri skrin)
void announce(const std::string &title, const std::string &station)
{
    std::string j = "{\"k\":\"info\",\"t\":" + json_utf8(("Now playing: " + title).c_str(), 160);
    if (!station.empty())
        j += ",\"s\":" + json_utf8(station.c_str(), 80);
    j += ",\"ms\":5000}";
    mc_ui_send("note_srv", json_utf8(j.c_str(), 1000).c_str());
}

void titles(uint32_t now)
{
    std::string title, station;
    {
        std::lock_guard<std::mutex> k(Now->lock);
        if (Now->title_new)
        {
            Now->title_new = false;
            TitleWaiting = true;
        }
        if (!TitleWaiting || !Playing || (Announced && now - TitleTime < TitleGapMs))
            return;
        title = Now->title;
        station = Now->station;
    }
    TitleWaiting = false;
    if (title.empty())
        return;
    Announced = true;
    TitleTime = now;
    const bool shown = client_settings().audio_messages;  // S19b /audiomsg
    mc_samp_log("audio stream: now playing \"%s\"%s%s%s", title.c_str(), station.empty() ? "" : " on ", station.c_str(),
                shown ? "" : " (audio messages are off)");
    if (shown)
        announce(title, station);
}

void rpc_play_stream(RPCParameters *r)
{
    READ_RPC(r);
    uint8_t length = 0;
    char url[256] = {0};
    float x = 0, y = 0, z = 0, distance = 0;
    uint8_t use_position = 0;
    if (!bs.Read(length) || (length && !bs.Read(url, length)))
        return;
    if (!bs.Read(x) || !bs.Read(y) || !bs.Read(z) || !bs.Read(distance) || !bs.Read(use_position))
        return;
    url[length] = 0;
    PosX = x;
    PosY = y;
    PosZ = z;
    Distance = distance;
    UsePosition = use_position != 0;
    if (log_ok(PlayLogs))
    {
        if (UsePosition)
            mc_samp_log("Audio stream: %s (at %.1f %.1f %.1f, heard within %.1f m)", url, x, y, z, distance);
        else
            mc_samp_log("Audio stream: %s", url);
    }
    play(url);
}

void rpc_stop_stream(RPCParameters *)
{
    stop("StopAudioStreamForPlayer");
}
}  // namespace

void register_audio_stream_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrPlayAudioStream, rpc_play_stream);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrStopAudioStream, rpc_stop_stream);
}

float audio_stream_volume(float radio, bool use_position, bool has_ped, float d, float distance)
{
    if (!(radio > 0.0f) || (use_position && (!has_ped || !(d < distance))))
        return 0.0f;
    const float v = use_position ? radio * 0.8f * (1.0f - d / distance) : radio * 0.7f;
    return v < 1.0f ? v : 1.0f;
}

bool audio_stream_active()
{
    return Now != nullptr;
}

void audio_stream_reset()
{
    stop("disconnected");
    PlayLogs = StopLogs = 0;
}

void audio_stream_test_threads(bool enabled)
{
    ThreadsOff = !enabled;
}

void audio_stream_process(uint32_t now)
{
    if (!Now)
        return;
    if (!Started)
    {
        if (!ThreadsOff && Workers >= MaxWorkers)
            return;
        Started = true;
        PlayTime = now;
        if (!ThreadsOff)
            start_worker();
    }
    // radio GTA tak boleh berbunyi sekali (PC: radio dihentikan setiap frame). Dalam menu GTA dibiar: pratonton stesen
    if (!game::menu_open())
        game::radio_silence();

    // Sumber kering: rangkaian lebih lambat dari lagu, format baru menunggu, atau fail habis
    const bool dry = Playing && !game::audio_out_playing();
    if (dry)
        Playing = false;

    bool done = false;
    int waiting = 0;
    {
        std::lock_guard<std::mutex> k(Now->lock);
        if (dry && Now->chunks.empty() && !Now->done)
        {
            NeedMs = RefillMs;
            if (++Underruns <= 5)
                mc_samp_log("audio stream: the network is slower than the music, filling up again");
        }
        while (!Now->chunks.empty())
        {
            const Chunk &c = Now->chunks.front();
            // satu sumber OpenAL = satu format: format baru tunggu yang lama habis dimainkan
            if ((c.rate != QueueRate || c.channels != QueueChannels) && game::audio_out_queued_ms() > 0)
                break;
            if (!game::audio_out_write(c.rate, c.channels, c.pcm.data(), (int)(c.pcm.size() / (size_t)c.channels)))
                break;  // giliran penuh
            QueueRate = c.rate;
            QueueChannels = c.channels;
            Now->decoded_ms -= c.ms();
            Now->chunks.pop_front();
        }
        done = Now->done;
        waiting = Now->decoded_ms;
    }
    Now->room.notify_all();

    const int queued = game::audio_out_queued_ms();
    game::audio_out_volume(current_volume());
    // waiting > 0 di sini = giliran OpenAL penuh atau format baru menunggu: jangan tunggu lagi
    if (!Playing && queued > 0 && (queued + waiting >= NeedMs || done || waiting > 0))
    {
        Playing = true;
        if (PlayTime)
        {
            mc_samp_log("audio stream: playing, %d Hz %s, %.1f s after the request", QueueRate,
                        QueueChannels == 2 ? "stereo" : "mono", (double)(now - PlayTime) / 1000.0);
            PlayTime = 0;
        }
        game::audio_out_play();
    }
    titles(now);
    if (done && waiting <= 0 && queued <= 0)
        stop("the end of the file, or it could not be played");
}
}  // namespace mcsamp
