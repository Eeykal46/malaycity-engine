// C++, source/samp/core/voice_sound.cpp, semua platform. Lihat voice_sound.h.
// Kelakuan yang teras SampVoice Plus bergantung (AudioStream.cpp, CaptureEngine.cpp): aliran "push" 16-bit mono; DATA_AVAILABLE = bait
// yang belum dimainkan (teras cepatkan suara bila > 300 ms, buang bila > 800 ms); Play(TRUE) kosongkan giliran; data habis = STALLED
// dan terus main sendiri bila data baru masuk; kelajuan / kiri-kanan boleh bergerak perlahan (Slide).
#include "voice_sound.h"

#include "game.h"
#include "mc_samp.h"

#include "bass.h"  // source/samp/vendor/sampvoice/compat: jenis dan nombor sahaja

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <memory>
#include <mutex>
#include <vector>

namespace mcsamp
{
namespace
{
constexpr int Block = 64;                                       // kelajuan, kuat dan kiri / kanan dikira sekali setiap blok
constexpr int Chunk = 1024;                                     // kunci dilepaskan selepas setiap ketul
constexpr size_t QueueStart = 1 << 14, QueueLimit = 1 << 17;    // sampel: 0.34 s, paling banyak 2.7 s pada 48 kHz
constexpr size_t MaxVoices = 160;
constexpr float GainSeconds = 0.004f;                           // kuat baru dicapai perlahan-lahan
constexpr float TailSeconds = 0.002f;                           // suara yang putus dilenyapkan, bukan dipotong
constexpr DWORD Microphone = 0x40000000;                        // "pegangan" rakaman mikrofon
constexpr size_t MicrophoneLimit = 48000 / 2;                   // sampel menunggu teras, paling banyak 0.5 s
constexpr auto MicrophoneRetry = std::chrono::seconds(1);
constexpr auto MicrophoneAlive = std::chrono::milliseconds(1500);  // tiada permintaan baru selama ni = app di latar belakang

thread_local int LastError = BASS_OK;

int fail(int error)
{
    LastError = error;
    return 0;
}

int good()
{
    LastError = BASS_OK;
    return 1;
}

struct Slide
{
    float value, target, left;  // left = saat lagi

    explicit Slide(float v) : value(v), target(v), left(0.0f) {}
    void set(float v)
    {
        value = target = v;
        left = 0.0f;
    }
    void go(float v, uint32_t ms)
    {
        target = v;
        left = (float)ms / 1000.0f;
        if (!ms)
            value = v;
    }
    void advance(float seconds)
    {
        if (left <= 0.0f)
            return;
        value = seconds >= left ? target : value + (target - value) * seconds / left;
        left -= seconds;
    }
};

struct Queue  // gelang, saiz kuasa dua
{
    std::vector<int16_t> data;
    size_t head = 0, count = 0;

    bool push(const int16_t *samples, size_t n)
    {
        if (count + n > data.size())
        {
            size_t size = data.empty() ? QueueStart : data.size();
            while (size < count + n)
                size *= 2;
            if (size > QueueLimit)
                return false;
            std::vector<int16_t> bigger(size);
            for (size_t i = 0; i < count; ++i)
                bigger[i] = data[(head + i) & (data.size() - 1)];
            data.swap(bigger);
            head = 0;
        }
        const size_t at = (head + count) & (data.size() - 1), first = std::min(n, data.size() - at);
        memcpy(&data[at], samples, first * sizeof(int16_t));
        memcpy(data.data(), samples + first, (n - first) * sizeof(int16_t));
        count += n;
        return true;
    }
    float pop()
    {
        const float s = data[head];
        head = (head + 1) & (data.size() - 1);
        --count;
        return s;
    }
};

struct Voice
{
    DWORD handle = 0;
    enum
    {
        Stopped,
        Playing,
        Paused
    } state = Stopped;
    bool dry = false;           // peranti minta sampel, giliran kosong
    Queue queue;
    float window[4] = {};       // empat sampel di sekeliling tempat main (interpolasi)
    float at = 1.0f;            // tempat main antara window[1] dan window[2]
    Slide volume{1.0f}, pan{0.0f}, speed;
    float quality = 1.0f;       // atribut SRC: disimpan sahaja
    float left = 0.0f, right = 0.0f;            // kuat sekarang
    float last_left = 0.0f, last_right = 0.0f;  // sampel terakhir yang keluar

    explicit Voice(float rate) : speed(rate) {}
};

// Tak pernah dibuang: thread teras voice masih jalan masa app keluar
std::mutex &Lock = *new std::mutex;
std::vector<std::unique_ptr<Voice>> &Voices = *new std::vector<std::unique_ptr<Voice>>;
DWORD NextHandle = 1;
float TailLeft, TailRight;  // ekor suara yang sudah putus / dibuang
uint64_t MixedFrames;
int MixRate = 0;
std::atomic<bool> DeviceRunning{false};
std::atomic<int> Peak{0};

Voice *voice(DWORD handle)
{
    for (const auto &v : Voices)
        if (v->handle == handle)
            return v.get();
    return nullptr;
}

void silence(Voice &v)  // Lock dipegang
{
    TailLeft += v.last_left;
    TailRight += v.last_right;
    v.left = v.right = v.last_left = v.last_right = 0.0f;
}

void rewind(Voice &v)
{
    silence(v);
    v.queue.head = v.queue.count = 0;
    v.at = 1.0f;
    memset(v.window, 0, sizeof(v.window));
}

// Catmull-Rom antara sampel, sama baik dengan pencampur game untuk suara (<= 12 kHz). Pulang berapa sampel siap; kurang = data habis.
int resample(Voice &v, float *out, int n, float step)
{
    float *w = v.window;
    for (int i = 0; i < n; ++i)
    {
        while (v.at >= 1.0f)
        {
            if (!v.queue.count)
                return i;
            v.at -= 1.0f;
            w[0] = w[1];
            w[1] = w[2];
            w[2] = w[3];
            w[3] = v.queue.pop();
        }
        const float t = v.at;
        const float a = 0.5f * (w[3] - w[0]) + 1.5f * (w[1] - w[2]);
        const float b = w[0] - 2.5f * w[1] + 2.0f * w[2] - 0.5f * w[3];
        const float c = 0.5f * (w[2] - w[0]);
        out[i] = ((a * t + b) * t + c) * t + w[1];
        v.at += step;
    }
    return n;
}

void mix_voice(Voice &v, float *sum, int frames, int rate, float decay)
{
    float mono[Block];
    for (int start = 0; start < frames; start += Block)
    {
        const int n = std::min(Block, frames - start);
        const float seconds = (float)n / (float)rate;
        v.volume.advance(seconds);
        v.pan.advance(seconds);
        v.speed.advance(seconds);
        const int got = resample(v, mono, n, v.speed.value / (float)rate);
        const float pan = std::max(-1.0f, std::min(1.0f, v.pan.value)), near = 1.0f - std::exp(-seconds / GainSeconds);
        const float left = (v.volume.value * std::min(1.0f, 1.0f - pan) - v.left) * near / (float)n;
        const float right = (v.volume.value * std::min(1.0f, 1.0f + pan) - v.right) * near / (float)n;
        float *out = sum + start * 2;
        for (int i = 0; i < got; ++i, out += 2)
        {
            v.left += left;
            v.right += right;
            out[0] += v.last_left = mono[i] * v.left;
            out[1] += v.last_right = mono[i] * v.right;
        }
        MixedFrames += (uint64_t)got;
        if (got == n)
            continue;
        v.dry = true;
        for (int i = start + got; i < frames; ++i, out += 2)
        {
            out[0] += v.last_left *= decay;
            out[1] += v.last_right *= decay;
        }
        silence(v);
        return;
    }
}

bool mix_chunk(float *sum, int frames, int rate)  // false = tiada bunyi langsung
{
    std::lock_guard<std::mutex> hold(Lock);
    MixRate = rate;
    const float decay = std::exp(-1.0f / (TailSeconds * (float)rate));
    bool any = std::fabs(TailLeft) + std::fabs(TailRight) > 0.25f;
    for (const auto &v : Voices)
        any = any || (v->state == Voice::Playing && !(v->dry && !v->queue.count));
    if (!any)
    {
        TailLeft = TailRight = 0.0f;
        return false;
    }
    float left = TailLeft, right = TailRight;
    for (int i = 0; i < frames; ++i)
    {
        sum[i * 2] = left *= decay;
        sum[i * 2 + 1] = right *= decay;
    }
    TailLeft = left;
    TailRight = right;
    for (const auto &v : Voices)
        if (v->state == Voice::Playing)
            mix_voice(*v, sum, frames, rate, decay);
    return true;
}

// ---------------------------------------------------------------- mikrofon (thread bunyi teras sahaja, kecuali Wanted)

struct Recorder
{
    std::atomic<bool> wanted{false}, running{false};
    std::atomic<std::chrono::steady_clock::rep> asked{0};  // permintaan terakhir
    bool selected = false;  // teras sudah RecordStart
    std::vector<int16_t> waiting;
    std::chrono::steady_clock::time_point retry{};
    int failures = 0;       // berturut-turut
};
Recorder &Mic = *new Recorder;

void microphone_end()
{
    if (Mic.running.exchange(false))
        game::microphone_stop();
    Mic.waiting.clear();
}

void microphone_failed(const char *what)  // telefon yang tak dapat rakam (panggilan masuk): log tiga kali, kemudian sekali setiap 30 saat
{
    if (Mic.failures++ < 3 || Mic.failures % 30 == 0)
        mc_samp_log("voice warning: the microphone %s, trying again (%d)", what, Mic.failures);
    microphone_end();
}

void microphone_update()
{
    using Clock = std::chrono::steady_clock;
    const Clock::time_point now = Clock::now();
    if (!Mic.wanted || now - Clock::time_point(Clock::duration(Mic.asked.load())) > MicrophoneAlive)
    {
        microphone_end();
        return;
    }
    if (!Mic.running)
    {
        if (now < Mic.retry)
            return;
        Mic.retry = now + MicrophoneRetry;
        if (!game::microphone_start())
        {
            microphone_failed("did not start");
            return;
        }
        Mic.running = true;
    }
    int16_t part[960];
    for (int n; (n = game::microphone_read(part, 960)) != 0;)
    {
        if (n < 0)
        {
            microphone_failed("stopped");
            return;
        }
        Mic.failures = 0;
        if (Mic.waiting.size() + (size_t)n > MicrophoneLimit)
            Mic.waiting.clear();  // teras tersekat lama: suara lama tak berguna
        Mic.waiting.insert(Mic.waiting.end(), part, part + n);
    }
}

// ---------------------------------------------------------------- fungsi yang teras panggil

DWORD WINAPI version()
{
    return 0x02040000;
}

int WINAPI error_code()
{
    return LastError;
}

DWORD WINAPI device()
{
    if (!DeviceRunning.load(std::memory_order_acquire))
    {
        fail(BASS_ERROR_INIT);
        return (DWORD)-1;
    }
    good();
    return 1;
}

BOOL WINAPI set_config(DWORD, DWORD)
{
    return good();
}

DWORD WINAPI get_config(DWORD option)
{
    good();
    return option == BASS_CONFIG_BUFFER ? 200 : 0;
}

HSTREAM WINAPI stream_create(DWORD rate, DWORD channels, DWORD flags, STREAMPROC *source, void *)
{
    if (!DeviceRunning.load(std::memory_order_acquire))
        return (DWORD)fail(BASS_ERROR_INIT);
    if (channels != 1 || flags || source != STREAMPROC_PUSH)
        return (DWORD)fail(BASS_ERROR_FORMAT);
    if (rate < 100 || rate > 200000)
        return (DWORD)fail(BASS_ERROR_FREQ);
    std::lock_guard<std::mutex> hold(Lock);
    if (Voices.size() >= MaxVoices)
        return (DWORD)fail(BASS_ERROR_NOCHAN);
    std::unique_ptr<Voice> v(new Voice((float)rate));
    v->handle = NextHandle++;
    const HSTREAM handle = v->handle;
    Voices.push_back(std::move(v));
    good();
    return handle;
}

BOOL WINAPI stream_free(HSTREAM handle)
{
    std::lock_guard<std::mutex> hold(Lock);
    for (size_t i = 0; i < Voices.size(); ++i)
        if (Voices[i]->handle == handle)
        {
            silence(*Voices[i]);
            Voices.erase(Voices.begin() + (std::ptrdiff_t)i);
            return good();
        }
    return fail(BASS_ERROR_HANDLE);
}

DWORD WINAPI stream_put_data(HSTREAM handle, const void *data, DWORD length)
{
    std::lock_guard<std::mutex> hold(Lock);
    Voice *v = voice(handle);
    if (!v)
    {
        fail(BASS_ERROR_HANDLE);
        return (DWORD)-1;
    }
    const size_t samples = length / sizeof(int16_t);
    if (samples && (!data || !v->queue.push((const int16_t *)data, samples)))
    {
        fail(data ? BASS_ERROR_MEM : BASS_ERROR_ILLPARAM);
        return (DWORD)-1;
    }
    if (samples)
        v->dry = false;
    good();
    return (DWORD)(v->queue.count * sizeof(int16_t));
}

DWORD WINAPI channel_active(DWORD handle)
{
    if (handle == Microphone && Mic.selected)
    {
        good();
        return BASS_ACTIVE_PLAYING;
    }
    std::lock_guard<std::mutex> hold(Lock);
    const Voice *v = voice(handle);
    if (!v)
    {
        fail(BASS_ERROR_HANDLE);
        return BASS_ACTIVE_STOPPED;
    }
    good();
    if (v->state == Voice::Playing)
        return v->dry ? BASS_ACTIVE_STALLED : BASS_ACTIVE_PLAYING;
    return v->state == Voice::Paused ? BASS_ACTIVE_PAUSED : BASS_ACTIVE_STOPPED;
}

DWORD WINAPI channel_flags(DWORD handle, DWORD, DWORD)
{
    std::lock_guard<std::mutex> hold(Lock);
    if (!voice(handle))
    {
        fail(BASS_ERROR_HANDLE);
        return (DWORD)-1;
    }
    good();
    return 0;
}

BOOL WINAPI channel_play(DWORD handle, BOOL restart)
{
    std::lock_guard<std::mutex> hold(Lock);
    Voice *v = voice(handle);
    if (!v)
        return fail(BASS_ERROR_HANDLE);
    if (restart)
        rewind(*v);
    v->state = Voice::Playing;
    v->dry = false;
    return good();
}

BOOL WINAPI channel_stop(DWORD handle)
{
    if (handle == Microphone && Mic.selected)
    {
        microphone_end();
        Mic.selected = false;
        return good();
    }
    std::lock_guard<std::mutex> hold(Lock);
    Voice *v = voice(handle);
    if (!v)
        return fail(BASS_ERROR_HANDLE);
    rewind(*v);
    v->state = Voice::Stopped;
    return good();
}

BOOL WINAPI channel_pause(DWORD handle)
{
    std::lock_guard<std::mutex> hold(Lock);
    Voice *v = voice(handle);
    if (!v)
        return fail(BASS_ERROR_HANDLE);
    if (v->state != Voice::Playing)
        return fail(BASS_ERROR_NOPLAY);
    silence(*v);
    v->state = Voice::Paused;
    return good();
}

Slide *slide(Voice &v, DWORD attribute, float &value)
{
    switch (attribute)
    {
    case BASS_ATTRIB_VOL:
        value = std::max(0.0f, std::min(4.0f, value));
        return &v.volume;
    case BASS_ATTRIB_PAN:
        value = std::max(-1.0f, std::min(1.0f, value));
        return &v.pan;
    case BASS_ATTRIB_FREQ:
        value = std::max(100.0f, std::min(200000.0f, value));
        return &v.speed;
    default:
        return nullptr;
    }
}

BOOL WINAPI channel_set_attribute(DWORD handle, DWORD attribute, float value)
{
    std::lock_guard<std::mutex> hold(Lock);
    Voice *v = voice(handle);
    if (!v)
        return fail(BASS_ERROR_HANDLE);
    if (!std::isfinite(value))
        return fail(BASS_ERROR_ILLPARAM);
    if (attribute == BASS_ATTRIB_SRC)
    {
        v->quality = value;
        return good();
    }
    Slide *s = slide(*v, attribute, value);
    if (!s)
        return fail(BASS_ERROR_ILLTYPE);
    s->set(value);
    return good();
}

BOOL WINAPI channel_get_attribute(DWORD handle, DWORD attribute, float *value)
{
    std::lock_guard<std::mutex> hold(Lock);
    Voice *v = voice(handle);
    if (!v)
        return fail(BASS_ERROR_HANDLE);
    float unused = 0.0f;
    const Slide *s = slide(*v, attribute, unused);
    if (!value || (!s && attribute != BASS_ATTRIB_SRC))
        return fail(value ? BASS_ERROR_ILLTYPE : BASS_ERROR_ILLPARAM);
    *value = s ? s->value : v->quality;
    return good();
}

BOOL WINAPI channel_slide_attribute(DWORD handle, DWORD attribute, float value, DWORD ms)
{
    std::lock_guard<std::mutex> hold(Lock);
    Voice *v = voice(handle);
    if (!v)
        return fail(BASS_ERROR_HANDLE);
    Slide *s = std::isfinite(value) ? slide(*v, attribute, value) : nullptr;
    if (!s)
        return fail(BASS_ERROR_ILLTYPE);
    s->go(value, ms);
    return good();
}

DWORD WINAPI channel_get_data(DWORD handle, void *buffer, DWORD length)
{
    if (handle == Microphone && Mic.selected)
    {
        good();
        if (!buffer)
        {
            microphone_update();
            return (DWORD)(Mic.waiting.size() * sizeof(int16_t));
        }
        const size_t n = std::min<size_t>(Mic.waiting.size(), length / sizeof(int16_t));
        memcpy(buffer, Mic.waiting.data(), n * sizeof(int16_t));
        Mic.waiting.erase(Mic.waiting.begin(), Mic.waiting.begin() + (std::ptrdiff_t)n);
        return (DWORD)(n * sizeof(int16_t));
    }
    std::lock_guard<std::mutex> hold(Lock);
    const Voice *v = voice(handle);
    if (!v || buffer || length != BASS_DATA_AVAILABLE)
    {
        fail(v ? BASS_ERROR_NOTAVAIL : BASS_ERROR_HANDLE);
        return (DWORD)-1;
    }
    good();
    return (DWORD)(v->queue.count * sizeof(int16_t));
}

BOOL WINAPI record_device_info(DWORD index, BASS_DEVICEINFO *info)
{
    if (index || !info || !game::microphone_present())
        return fail(BASS_ERROR_DEVICE);
    info->name = "Microphone";
    info->driver = "";
    info->flags = BASS_DEVICE_ENABLED | BASS_DEVICE_DEFAULT;
    return good();
}

BOOL WINAPI record_init(int index)
{
    return index <= 0 && game::microphone_present() ? good() : fail(BASS_ERROR_DEVICE);
}

BOOL WINAPI record_free()
{
    microphone_end();
    Mic.selected = false;
    return good();
}

BOOL WINAPI record_set_device(DWORD index)
{
    return index ? fail(BASS_ERROR_DEVICE) : good();
}

DWORD WINAPI record_device()
{
    good();
    return 0;
}

HRECORD WINAPI record_start(DWORD rate, DWORD channels, DWORD flags, RECORDPROC *receiver, void *)
{
    if (!game::microphone_present())
        return (HRECORD)fail(BASS_ERROR_NOTAVAIL);
    if (rate != 48000 || channels != 1 || flags || receiver)
        return (HRECORD)fail(BASS_ERROR_FORMAT);
    Mic.selected = true;
    good();
    return Microphone;
}
}  // namespace

void *voice_sound_function(const char *name)
{
#define FUNCTION(f) reinterpret_cast<void *>(&f)
    static const struct
    {
        const char *name;
        void *function;
    } Table[] = {
        {"BASS_GetVersion", FUNCTION(version)},
        {"BASS_ErrorGetCode", FUNCTION(error_code)},
        {"BASS_GetDevice", FUNCTION(device)},
        {"BASS_SetConfig", FUNCTION(set_config)},
        {"BASS_GetConfig", FUNCTION(get_config)},
        {"BASS_StreamCreate", FUNCTION(stream_create)},
        {"BASS_StreamFree", FUNCTION(stream_free)},
        {"BASS_StreamPutData", FUNCTION(stream_put_data)},
        {"BASS_RecordGetDeviceInfo", FUNCTION(record_device_info)},
        {"BASS_RecordInit", FUNCTION(record_init)},
        {"BASS_RecordFree", FUNCTION(record_free)},
        {"BASS_RecordSetDevice", FUNCTION(record_set_device)},
        {"BASS_RecordGetDevice", FUNCTION(record_device)},
        {"BASS_RecordStart", FUNCTION(record_start)},
        {"BASS_ChannelIsActive", FUNCTION(channel_active)},
        {"BASS_ChannelFlags", FUNCTION(channel_flags)},
        {"BASS_ChannelPlay", FUNCTION(channel_play)},
        {"BASS_ChannelStop", FUNCTION(channel_stop)},
        {"BASS_ChannelPause", FUNCTION(channel_pause)},
        {"BASS_ChannelSetAttribute", FUNCTION(channel_set_attribute)},
        {"BASS_ChannelGetAttribute", FUNCTION(channel_get_attribute)},
        {"BASS_ChannelSlideAttribute", FUNCTION(channel_slide_attribute)},
        {"BASS_ChannelGetData", FUNCTION(channel_get_data)},
    };
#undef FUNCTION
    for (const auto &f : Table)
        if (name && !strcmp(f.name, name))
            return f.function;
    return nullptr;
}

void voice_sound_mix(int16_t *stereo, int frames, int rate)
{
    if (!stereo || frames <= 0 || rate <= 0)
        return;
    DeviceRunning.store(true, std::memory_order_release);
    float sum[Chunk * 2];
    for (int n; frames > 0; stereo += n * 2, frames -= n)
    {
        n = std::min(frames, Chunk);
        if (!mix_chunk(sum, n, rate))
            continue;
        int peak = 0;
        for (int i = 0; i < n * 2; ++i)
        {
            const int s = (int)std::max(-32768.0f, std::min(32767.0f, sum[i])), all = stereo[i] + s;
            peak = std::max(peak, s < 0 ? -s : s);
            stereo[i] = (int16_t)std::max(-32768, std::min(32767, all));
        }
        if (peak > Peak.load(std::memory_order_relaxed))
            Peak.store(peak, std::memory_order_relaxed);
    }
}

void voice_sound_microphone(bool on)
{
    if (on)
        Mic.asked = std::chrono::steady_clock::now().time_since_epoch().count();
    Mic.wanted = on;
}

VoiceSoundStatus voice_sound_status()
{
    VoiceSoundStatus s;
    s.microphone = Mic.running;
    s.peak = Peak.exchange(0);
    std::lock_guard<std::mutex> hold(Lock);
    s.voices = (int)Voices.size();
    for (const auto &v : Voices)
        s.playing += v->state == Voice::Playing && !v->dry ? 1 : 0;
    s.mixed_ms = MixRate ? (uint32_t)(MixedFrames * 1000 / (uint64_t)MixRate) : 0;
    return s;
}
}  // namespace mcsamp
