// C++17, tools/net_test/fake_sound.cpp, Linux (CI / mesin pembangun).
// Bunyi olok-olok S17 untuk ujian tanpa GTA (game.h bahagian S17a + S17b): setiap arahan dilog "FAKE ...". Keluaran audio
// stream = giliran penimbal yang dimainkan ikut jam sebenar (macam OpenAL); nada, kuat dan panjang bunyi diukur dari
// sampel, jadi ujian boleh semak lagu yang betul sampai ("FAKE audio heard 5.0 s: tone 440 Hz").
// M4 voice chat: peranti bunyi palsu (44100 Hz, 2048 sampel sekali, macam telefon) tarik campuran suara ikut jam sebenar; setiap kali
// suara berhenti dilog berapa lama, nada apa, dari mana dan berapa kali terputus ("FAKE voice heard 3.0 s: 440 Hz 99%, from the left").
// Mikrofon palsu (arg samp_test "mic:<nada>") = nada tu, ikut jam sebenar dari saat mikrofon dihidupkan.
#include "mc_samp.h"

#include "../../source/samp/core/game.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <thread>
#include <vector>

namespace
{
double seconds()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

constexpr size_t MaxBuffers = 48;  // sama dengan audio_out.cpp

struct Out
{
    std::deque<int> buffers;  // sampel setiap penimbal
    int rate = 0, channels = 0;
    double position = 0.0;    // sampel penimbal pertama yang sudah dimainkan
    double clock = 0.0;
    bool playing = false;
    float gain = -1.0f;
    // ukuran sampel yang diterima
    double heard = 0.0, reported = 0.0;  // saat dimainkan
    long samples = 0, crossings = 0;
    double sum = 0.0;
    bool above = false;
};
Out A;
float Radio = 1.0f;
bool Menu, RadioOff, RadioOn = true;
int MissionPolls = -1;

void advance()
{
    const double now = seconds();
    if (A.playing && A.rate > 0)
    {
        double play = (now - A.clock) * A.rate;
        while (play > 0.0 && !A.buffers.empty())
        {
            const double left = A.buffers.front() - A.position, n = play < left ? play : left;
            play -= n;
            A.position += n;
            A.heard += n / A.rate;
            if (A.position >= A.buffers.front())
            {
                A.buffers.pop_front();
                A.position = 0.0;
            }
        }
        if (A.buffers.empty())
        {
            A.playing = false;
            mc_samp_log("FAKE audio out ran dry after %.1f s", A.heard);
        }
    }
    A.clock = now;
    if (A.heard - A.reported >= 2.0 && A.samples > 0)
    {
        A.reported = A.heard;
        const double tone = (double)A.crossings * A.rate / (double)A.samples;
        // "(~440)" = dibundarkan ke 20 Hz: sambungan ulangan fail MP3 ada ~50 ms senyap
        mc_samp_log("FAKE audio heard %.1f s: tone %d Hz (~%d), level %d%%, gain %.2f", A.heard, (int)std::lround(tone),
                    (int)std::lround(tone / 20.0) * 20, (int)std::lround(std::sqrt(A.sum / (double)A.samples) / 327.67),
                    (double)A.gain);
        A.samples = A.crossings = 0;
        A.sum = 0.0;
    }
}

// ---- M4: peranti bunyi yang mendengar voice chat
constexpr int VoiceRate = 44100, VoiceFrames = 2048, VoiceStep = 441;  // diukur setiap 10 ms
constexpr double VoiceTones[] = {440.0, 660.0, 880.0};                 // nada bot ujian
constexpr double Silence = 60.0;                                      // RMS di bawah ni = senyap
constexpr int EndSteps = 60;                                          // 0.6 s senyap = cakap dah habis

struct Listener
{
    std::vector<double> mono;  // sampel sepanjang satu cakap (kiri + kanan)
    std::vector<double> left, right;  // tenaga setiap 10 ms
    int quiet = 0, gaps = 0, longest = 0;

    // kuat kiri + kanan (peratus) sepanjang satu bahagian cakap; pulang -1 kiri, 0 tengah, 1 kanan
    int side(size_t from, size_t to, int *percent = nullptr) const
    {
        double l = 0.0, r = 0.0;
        for (size_t i = from; i < to; ++i)
        {
            l += left[i];
            r += right[i];
        }
        l = std::sqrt(l / (double)((to - from) * VoiceStep));
        r = std::sqrt(r / (double)((to - from) * VoiceStep));
        if (percent)
        {
            percent[0] = (int)std::lround(l / 327.67);
            percent[1] = (int)std::lround(r / 327.67);
        }
        const double balance = (r - l) / (r + l + 1e-9);
        return balance < -0.1 ? -1 : balance > 0.1 ? 1 : 0;
    }

    void end()
    {
        const size_t n = mono.size() - (size_t)quiet * VoiceStep;
        double total = 1e-9;
        for (size_t i = 0; i < n; ++i)
            total += mono[i] * mono[i];
        std::string tones;
        for (double hz : VoiceTones)
        {
            // tenaga nada, diukur setiap 100 ms supaya fasa yang melompat (paket hilang) tak menghapuskan kiraan
            double energy = 0.0;
            for (size_t at = 0; at + 4410 <= n; at += 4410)
            {
                double re = 0.0, im = 0.0;
                for (size_t i = 0; i < 4410; ++i)
                {
                    const double a = 2.0 * M_PI * hz * (double)i / VoiceRate;
                    re += mono[at + i] * std::cos(a);
                    im += mono[at + i] * std::sin(a);
                }
                energy += 2.0 * (re * re + im * im) / 4410.0;
            }
            if (energy > 0.03 * total)
            {
                char t[40];
                snprintf(t, sizeof(t), " %d Hz %d%%,", (int)hz, (int)std::lround(100.0 * energy / total));
                tones += t;
            }
        }
        const size_t used = left.size() - (size_t)quiet;
        static const char *const Sides[] = {"from the left", "in the middle", "from the right"};
        int percent[2];
        const int all = side(0, used, percent), first = side(0, used / 4 + 1), last = side(used - used / 4 - 1, used);
        mc_samp_log("FAKE voice heard %.1f s:%s %s, level %d%% left %d%% right, %d gaps (longest %d ms)", (double)used * 0.01,
                    tones.empty() ? " NO TEST TONE," : tones.c_str(), first < 0 && last > 0 ? "moving from left to right" : Sides[all + 1], percent[0],
                    percent[1], gaps, longest * 10);
        *this = Listener();
    }

    void step(const int16_t *s)
    {
        double l = 0.0, r = 0.0;
        for (int i = 0; i < VoiceStep; ++i)
        {
            l += (double)s[i * 2] * s[i * 2];
            r += (double)s[i * 2 + 1] * s[i * 2 + 1];
        }
        const bool sound = std::sqrt(std::max(l, r) / VoiceStep) > Silence;
        if (left.empty())
        {
            if (!sound)
                return;
            // jam mesin: beza dengan "BOT talks at" client lain = lewat dari mulut ke telinga (+ penimbal peranti, ~46 ms)
            mc_samp_log("FAKE voice starts at %.3f", seconds());
        }
        left.push_back(l);
        right.push_back(r);
        for (int i = 0; i < VoiceStep; ++i)
            mono.push_back((s[i * 2] + s[i * 2 + 1]) / 2.0);
        if (!sound)
        {
            if (++quiet == EndSteps)
                end();
            return;
        }
        if (quiet)
        {
            ++gaps;
            longest = std::max(longest, quiet);
        }
        quiet = 0;
    }
};
std::atomic<double> MicrophoneTone{0.0};  // 0 = telefon tiada mikrofon
struct
{
    double started = -1.0;  // -1 = mati
    int64_t given = 0;
} Microphone;

std::atomic<mcsamp::game::SoundMixer> Mixer{nullptr};
std::atomic<bool> VoiceDeviceOff{false};

void voice_device()
{
    Listener listener;  // milik thread ni, yang tak pernah tamat
    std::vector<int16_t> samples;
    int16_t buffer[VoiceFrames * 2];
    auto due = std::chrono::steady_clock::now();
    for (;;)
    {
        due += std::chrono::nanoseconds(1000000000LL * VoiceFrames / VoiceRate);
        std::this_thread::sleep_until(due);
        if (VoiceDeviceOff)
            continue;
        std::memset(buffer, 0, sizeof(buffer));
        Mixer.load()(buffer, VoiceFrames, VoiceRate);
        samples.insert(samples.end(), buffer, buffer + VoiceFrames * 2);
        size_t at = 0;
        for (; at + VoiceStep * 2 <= samples.size(); at += VoiceStep * 2)
            listener.step(&samples[at]);
        samples.erase(samples.begin(), samples.begin() + (std::ptrdiff_t)at);
    }
}
struct
{
    bool wanted, yes;
    double asked;
} Asking;
}  // namespace

void fake_microphone_question(bool yes)
{
    Asking.wanted = true;
    Asking.yes = yes;
}

namespace mcsamp
{
namespace game
{
void voice_output(SoundMixer mix)
{
    if (!Mixer.exchange(mix))
        std::thread(voice_device).detach();
}

bool microphone_present()
{
    return MicrophoneTone > 0.0;
}

// "micask:yes" / "micask:no": pemain belum ditanya, dan jawab soalan telefon selepas 0.7 s
MicrophonePermission microphone_permission()
{
    if (!Asking.wanted)
        return MicrophonePermission::Allowed;
    if (Asking.asked == 0.0 || seconds() - Asking.asked < 0.7)
        return MicrophonePermission::NotAsked;
    return Asking.yes ? MicrophonePermission::Allowed : MicrophonePermission::Denied;
}

void microphone_ask()
{
    mc_samp_log("FAKE phone asks for the microphone");
    if (Asking.asked == 0.0)
        Asking.asked = seconds();
}

bool microphone_start()
{
    Microphone.started = seconds();
    Microphone.given = 0;
    mc_samp_log("FAKE microphone on");
    return true;
}

int microphone_read(int16_t *samples, int most)
{
    const int64_t due = (int64_t)((seconds() - Microphone.started) * 48000.0) - Microphone.given;
    const int n = (int)std::min<int64_t>(due, most);
    for (int i = 0; i < n; ++i)
        samples[i] = (int16_t)std::lround(12000.0 * std::sin(2.0 * M_PI * MicrophoneTone * (double)(Microphone.given + i) / 48000.0));
    Microphone.given += n;
    return n;
}

void microphone_stop()
{
    mc_samp_log("FAKE microphone off after %.1f s", seconds() - Microphone.started);
}

void sound_at(int32_t id, float x, float y, float z)
{
    mc_samp_log("FAKE sound %d at (%.1f, %.1f, %.1f)", (int)id, x, y, z);
}

void mission_track(int32_t id)
{
    if (id > 0)
        mc_samp_log("FAKE music track %d", (int)id);
    else
        mc_samp_log("FAKE music track stop");
}

bool mission_sound_load(int32_t id, float x, float y, float z)
{
    if (id < 2000 || id >= 45401)
        return false;
    MissionPolls = 0;
    mc_samp_log("FAKE mission sound %d loading, at (%.1f, %.1f, %.1f)", (int)id, x, y, z);
    return true;
}

bool mission_sound_ready()
{
    return MissionPolls >= 0 && ++MissionPolls >= 3;  // PC: 3 frame
}

void mission_sound_play()
{
    mc_samp_log("FAKE mission sound plays after %d polls", MissionPolls);
}

void mission_sound_clear()
{
    MissionPolls = -1;
    mc_samp_log("FAKE mission sound cleared");
}

bool crime_report(const CrimeReport &r)
{
    mc_samp_log("FAKE police radio: crime %d at (%.1f, %.1f, %.1f), vehicle model %d colour %d", (int)r.crime, r.x, r.y,
                r.z, (int)r.vehicle_model, (int)r.vehicle_colour);
    return true;
}

bool shop_name(const char *name)
{
    if (!name || std::strlen(name) > 7)
        return false;
    mc_samp_log("FAKE shop name \"%s\"", name);
    return true;
}

float radio_volume()
{
    return Radio;
}

float effects_volume()
{
    return 1.25f;
}

bool menu_open()
{
    return Menu;
}

void radio_silence()
{
    if (!RadioOn)
        return;
    RadioOn = false;
    RadioOff = true;
    mc_samp_log("FAKE vehicle radio off");
}

void radio_restore()
{
    if (!RadioOff)
        return;
    RadioOff = false;
    RadioOn = true;
    mc_samp_log("FAKE vehicle radio back");
}

bool audio_out_write(int rate, int channels, const int16_t *pcm, int frames)
{
    if (!pcm || frames <= 0 || rate <= 0 || channels < 1 || channels > 2)
    {
        mc_samp_log("FAKE audio out: BAD buffer %d Hz %d channels %d frames", rate, channels, frames);
        std::abort();
    }
    advance();
    if (A.buffers.size() >= MaxBuffers)
        return false;
    if (!A.buffers.empty() && (rate != A.rate))
    {
        mc_samp_log("FAKE audio out: rate %d while %d is queued", rate, A.rate);
        return false;
    }
    if (rate != A.rate || channels != A.channels)
        mc_samp_log("FAKE audio out: %d Hz %s", rate, channels == 2 ? "stereo" : "mono");
    A.rate = rate;
    A.channels = channels;
    A.buffers.push_back(frames);
    for (int i = 0; i < frames; ++i)
    {
        const double v = channels == 2 ? (pcm[i * 2] + pcm[i * 2 + 1]) / 2.0 : pcm[i];
        A.sum += v * v;
        ++A.samples;
        if (A.above ? v < -500.0 : v > 500.0)
        {
            A.crossings += A.above ? 0 : 1;
            A.above = !A.above;
        }
    }
    return true;
}

int audio_out_queued_ms()
{
    advance();
    double frames = -A.position;
    for (int n : A.buffers)
        frames += n;
    return A.rate > 0 && frames > 0.0 ? (int)std::ceil(frames * 1000.0 / A.rate) : 0;
}

bool audio_out_playing()
{
    advance();
    return A.playing;
}

void audio_out_play()
{
    advance();
    if (!A.playing)
        mc_samp_log("FAKE audio out plays (%d ms queued)", audio_out_queued_ms());
    A.playing = !A.buffers.empty();
}

void audio_out_volume(float gain)
{
    if (std::fabs(gain - A.gain) >= 0.01f || (gain == 0.0f) != (A.gain == 0.0f))
    {
        A.gain = gain;
        mc_samp_log("FAKE audio out gain %.2f", (double)gain);
    }
}

void audio_out_close()
{
    advance();
    if (A.rate)
        mc_samp_log("FAKE audio out closed, %.1f s heard", A.heard);
    A = Out();
}
}  // namespace game
}  // namespace mcsamp

// S17: pencetus samp_test "menu:1" / "menu:0" (menu GTA) dan "radio:<peratus>" (kuat radio dalam tetapan)
void fake_menu(bool open)
{
    Menu = open;
    mc_samp_log("FAKE GTA menu %s", open ? "open" : "closed");
}

void fake_radio_volume(float volume)
{
    Radio = volume;
    mc_samp_log("FAKE radio volume %.2f", (double)volume);
}

void fake_microphone(double tone)
{
    MicrophoneTone = tone;
}

void fake_voice_device(bool on)  // M4: peranti bunyi telefon berhenti (app di latar)
{
    VoiceDeviceOff = !on;
    mc_samp_log("FAKE sound device %s", on ? "running" : "stopped");
}

double fake_audio_heard()
{
    advance();
    return A.heard;
}
