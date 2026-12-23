// C++17, tools/net_test/fake_sound.cpp, Linux (CI / mesin pembangun).
// Bunyi olok-olok S17 untuk ujian tanpa GTA (game.h bahagian S17a + S17b): setiap arahan dilog "FAKE ...". Keluaran audio
// stream = giliran penimbal yang dimainkan ikut jam sebenar (macam OpenAL); nada, kuat dan panjang bunyi diukur dari
// sampel, jadi ujian boleh semak lagu yang betul sampai ("FAKE audio heard 5.0 s: tone 440 Hz").
#include "mc_samp.h"

#include "../../mc/samp/core/game.h"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <deque>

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
}  // namespace

namespace mcsamp
{
namespace game
{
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

double fake_audio_heard()
{
    advance();
    return A.heard;
}
