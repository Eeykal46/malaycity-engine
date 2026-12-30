// C++17, tools/audio_out_check/audio_out_check.cpp, Linux (CI gta_code.yml). S17b: source/samp/game_mobile/audio_out.cpp
// sebenar atas OpenAL Soft sebenar game (openal_memory.c: campur ke memori), dengan pendengar yang sama macam GTA
// (AEAudioHardwarePC.cpp InitOpenALListener: gain 0.5, tiada jarak). Nada yang keluar diukur: frekuensi, kuat, kiri /
// kanan, sambungan antara penimbal, giliran penuh / kering, HRTF, tutup. run.sh bina + jalankan.
#include "../../source/samp/core/game.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <vector>

extern "C"
{
    typedef struct ALCdevice_struct ALCdevice;
    typedef struct ALCcontext_struct ALCcontext;
    ALCdevice *alcLoopbackOpenDeviceSOFT(const char *name);
    void alcRenderSamplesSOFT(ALCdevice *device, void *buffer, int samples);
    ALCcontext *alcCreateContext(ALCdevice *device, const int *attrlist);
    char alcMakeContextCurrent(ALCcontext *context);
    void alcDestroyContext(ALCcontext *context);
    char alcCloseDevice(ALCdevice *device);
    void alListenerf(int param, float value);
    void alListener3f(int param, float a, float b, float c);
    void alListenerfv(int param, const float *values);
    void alDistanceModel(int model);
    char alIsBuffer(unsigned buffer);
    char alIsSource(unsigned source);
    int alGetError(void);
    void AudioSetHRTF(ALCdevice *device, int value);

    void mc_samp_log(const char *fmt, ...)
    {
        va_list ap;
        va_start(ap, fmt);
        printf("[SAMP] ");
        vprintf(fmt, ap);
        printf("\n");
        va_end(ap);
    }
}

using namespace mcsamp::game;

namespace
{
constexpr int Out = 44100;
int Failed;
ALCdevice *Device;

void check(const char *what, bool ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += !ok;
}

struct Sound
{
    std::vector<int16_t> pcm;  // stereo
    int tone(int c) const
    {
        long up = 0;
        bool above = false;
        for (size_t i = (size_t)c; i < pcm.size(); i += 2)
            if (above ? pcm[i] < -200 : pcm[i] > 200)
            {
                up += above ? 0 : 1;
                above = !above;
            }
        return (int)std::lround((double)up * Out / (double)(pcm.size() / 2));
    }
    int peak(int c) const
    {
        int p = 0;
        for (size_t i = (size_t)c; i < pcm.size(); i += 2)
            p = std::max(p, std::abs((int)pcm[i]));
        return p;
    }
    int jump(int c) const  // beza terbesar dua sampel berjiran: bunyi "klik" di sambungan penimbal
    {
        int j = 0;
        for (size_t i = (size_t)c + 2; i < pcm.size(); i += 2)
            j = std::max(j, std::abs((int)pcm[i] - (int)pcm[i - 2]));
        return j;
    }
};

Sound render(double seconds)
{
    Sound s;
    s.pcm.resize((size_t)(seconds * Out) * 2);
    for (size_t at = 0; at < s.pcm.size(); at += 1024)
        alcRenderSamplesSOFT(Device, &s.pcm[at], (int)std::min((size_t)512, (s.pcm.size() - at) / 2));
    return s;
}

double Phase;
bool tone(int rate, int channels, int hz, double seconds, double left = 0.5, double right = 0.5)
{
    std::vector<int16_t> p;
    const int frames = (int)(rate * seconds);
    for (int i = 0; i < frames; ++i, Phase += 2.0 * M_PI * hz / rate)
    {
        p.push_back((int16_t)(std::sin(Phase) * left * 32767));
        if (channels == 2)
            p.push_back((int16_t)(std::sin(Phase) * right * 32767));
    }
    return audio_out_write(rate, channels, p.data(), frames);
}
bool near(double a, double b, double within) { return std::fabs(a - b) <= within; }

void device(bool hrtf)
{
    Device = alcLoopbackOpenDeviceSOFT(nullptr);
    const int attributes[] = {0x1007, Out, 0x1990, 0x1501, 0x1991, 0x1402, 0};  // 44100 Hz, stereo, 16-bit
    ALCcontext *c = alcCreateContext(Device, attributes);
    if (!Device || !c)
    {
        printf("no loopback device\n");
        exit(2);
    }
    alcMakeContextCurrent(c);
    alListenerf(0x100A, 0.5f);
    alListener3f(0x1004, 0, 0, 0);
    const float o[6] = {0, 1, 0, 0, 0, 1};
    alListenerfv(0x100F, o);
    alDistanceModel(0);
    AudioSetHRTF(Device, hrtf ? 1 : 0);
}
}  // namespace

int main()
{
    check("no sound device yet: refused, nothing breaks", !tone(44100, 2, 440, 0.1) && audio_out_queued_ms() == 0 && !audio_out_playing());
    audio_out_volume(1.0f);
    audio_out_close();

    for (int hrtf = 0; hrtf < 2; ++hrtf)
    {
        printf("--- positional sound (HRTF) %s\n", hrtf ? "on" : "off");
        device(hrtf);
        Phase = 0;
        audio_out_volume(0.7f);
        bool ok = true;
        for (int i = 0; i < 10; ++i)
            ok = ok && tone(44100, 2, 440, 0.1);
        check("ten buffers queued", ok && near(audio_out_queued_ms(), 1000, 2));
        check("silent until it is told to play", render(0.1).peak(0) == 0 && !audio_out_playing());
        audio_out_play();
        const Sound a = render(0.5);
        check("440 Hz on both sides", near(a.tone(0), 440, 3) && near(a.tone(1), 440, 3));
        // 0.5 (nada) x 0.7 (stream) x 0.5 (pendengar GTA) x 32767 = 5734
        check("level: volume 0.7 like SA-MP PC", near(a.peak(0), 5734, 60) && near(a.peak(1), 5734, 60));
        check("no clicks between buffers", a.jump(0) < 400);
        check("half a second later: half is left", near(audio_out_queued_ms(), 500, 25) && audio_out_playing());
        audio_out_volume(0.0f);
        render(0.05);
        check("volume 0 = silence, time goes on", render(0.1).peak(0) == 0 && near(audio_out_queued_ms(), 350, 25));
        audio_out_volume(2.0f);
        render(0.05);
        check("volume is limited to 1", near(render(0.1).peak(0), 8192, 90));
        render(0.5);
        check("dry: not playing, nothing queued", !audio_out_playing() && audio_out_queued_ms() == 0);
        check("goes on after it ran dry", tone(44100, 2, 440, 0.3) && (audio_out_play(), true) && audio_out_playing() && near(render(0.2).tone(0), 440, 6));
        check("another rate is refused while sound is queued", !tone(22050, 2, 440, 0.1));
        render(0.3);
        Phase = 0;
        check("22050 Hz mono plays at the right speed on both sides", tone(22050, 1, 660, 1.0) && (audio_out_play(), true));
        const Sound m = render(0.8);
        check("660 Hz", near(m.tone(0), 660, 4) && near(m.tone(1), 660, 4) && near(m.peak(0), 8192, 250));
        audio_out_close();
        check("closed: silent at once", render(0.1).peak(0) == 0 && !audio_out_playing() && audio_out_queued_ms() == 0);
        check("closed twice", (audio_out_close(), alGetError() == 0));

        audio_out_volume(1.0f);
        Phase = 0;
        tone(48000, 2, 500, 1.0, 0.8, 0.0);
        audio_out_play();
        const Sound l = render(0.5);
        check("left stays left", near(l.tone(0), 500, 4) && near(l.peak(0), 13107, 300) && l.peak(1) < 40);
        int queued = 0;
        while (queued < 200 && tone(48000, 2, 500, 0.1))
            ++queued;
        check("the queue has an end (4 to 6 s)", queued >= 40 && queued <= 60);
        render(1.5);
        check("room again after some was played", tone(48000, 2, 500, 0.1));
        int buffers = 0, sources = 0;
        for (unsigned i = 1; i < 2000; ++i)
        {
            buffers += alIsBuffer(i) ? 1 : 0;
            sources += alIsSource(i) ? 1 : 0;
        }
        check("played buffers are freed", buffers <= 48 && sources == 1);
        audio_out_close();
        buffers = sources = 0;
        for (unsigned i = 1; i < 2000; ++i)
        {
            buffers += alIsBuffer(i) ? 1 : 0;
            sources += alIsSource(i) ? 1 : 0;
        }
        check("closing frees everything", buffers == 0 && sources == 0);
        alcMakeContextCurrent(nullptr);
    }
    check("the game closed its sound device: refused, nothing breaks", !tone(44100, 2, 440, 0.1) && audio_out_queued_ms() == 0);
    audio_out_close();
    printf("%d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
