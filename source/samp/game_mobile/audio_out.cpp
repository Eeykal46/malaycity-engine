// C++, source/samp/game_mobile/audio_out.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S17b: keluaran audio stream (game.h audio_out_*): satu sumber OpenAL stereo dalam peranti + konteks OpenAL game
// (CAEAudioHardware::InitOpenALListener), jadi jeda app, sesi iOS dan kuat bunyi telefon ikut bunyi game. Hanya fail ni
// dan AL/al.h: tiada kelas GTA, supaya boleh diuji di Linux dengan OpenAL Soft game (tools/audio_out_check). Thread game
// sahaja.
#include "../core/game.h"

#include "mc_samp.h"

#include "OSWrapper/OAL/Soft/AL/al.h"
#include "OSWrapper/OAL/Soft/AL/alc.h"

#include <vector>

// Tiada dalam header separa game; nilai + prototaip OpenAL 1.1 / OpenAL Soft
#ifndef AL_SOURCE_RELATIVE
#define AL_SOURCE_RELATIVE 0x202
#endif
#ifndef AL_SAMPLE_OFFSET
#define AL_SAMPLE_OFFSET 0x1025
#endif
#ifndef AL_DIRECT_CHANNELS_SOFT
#define AL_DIRECT_CHANNELS_SOFT 0x1033
#endif
extern "C" ALenum alGetError(void);
extern "C" ALCcontext *alcGetCurrentContext(void);

namespace
{
constexpr int MaxBuffers = 48;  // ~100 ms setiap satu: 4-5 s, lebih lama dari skrin muat / LoadScene GTA

struct Queued
{
    ALuint id;
    int frames;
};
std::vector<Queued> Queue;  // turutan main
ALuint Source;
int Rate;
float Gain = 1.0f;
bool ErrorLogged;

bool failed(const char *what)
{
    const ALenum e = alGetError();
    if (!e)
        return false;
    if (!ErrorLogged)
        mc_samp_log("audio stream: the sound device refused %s (OpenAL error 0x%X)", what, (unsigned)e);
    ErrorLogged = true;
    return true;
}

// Penimbal yang habis dimainkan dibuang
void collect()
{
    ALint done = 0;
    alGetSourcei(Source, AL_BUFFERS_PROCESSED, &done);
    while (done-- > 0 && !Queue.empty())
    {
        ALuint id = 0;
        alSourceUnqueueBuffers(Source, 1, &id);
        if (!id)
            break;
        alDeleteBuffers(1, &id);
        for (size_t i = 0; i < Queue.size(); ++i)
            if (Queue[i].id == id)
            {
                Queue.erase(Queue.begin() + (long)i);
                break;
            }
    }
}

bool open()
{
    alGenSources(1, &Source);
    if (failed("a new source") || !Source)
    {
        Source = 0;
        return false;
    }
    alSourcei(Source, AL_SOURCE_RELATIVE, 1);
    alSource3f(Source, AL_POSITION, 0.0f, 0.0f, 0.0f);
    alSourcef(Source, AL_GAIN, Gain);
    alSourcei(Source, AL_DIRECT_CHANNELS_SOFT, 1);  // kiri -> kiri, kanan -> kanan; tanpa HRTF "Positional sound"
    alGetError();
    return true;
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool audio_out_write(int rate, int channels, const int16_t *pcm, int frames)
{
    if (!pcm || frames <= 0 || rate <= 0 || channels < 1 || channels > 2 || !alcGetCurrentContext())
        return false;
    alGetError();
    if (!Source && !open())
        return false;
    collect();
    if ((int)Queue.size() >= MaxBuffers || (!Queue.empty() && rate != Rate))
        return false;
    std::vector<int16_t> stereo;
    if (channels == 1)
    {
        stereo.resize((size_t)frames * 2);
        for (int i = 0; i < frames; ++i)
            stereo[(size_t)i * 2] = stereo[(size_t)i * 2 + 1] = pcm[i];
        pcm = stereo.data();
    }
    Queued q = {0, frames};
    alGenBuffers(1, &q.id);
    if (failed("a new buffer") || !q.id)
        return false;
    alBufferData(q.id, AL_FORMAT_STEREO16, pcm, frames * 4, rate);
    if (!failed("the sound data"))
    {
        alSourceQueueBuffers(Source, 1, &q.id);
        if (!failed("a queued buffer"))
        {
            Queue.push_back(q);
            Rate = rate;
            return true;
        }
    }
    alDeleteBuffers(1, &q.id);
    alGetError();
    return false;
}

int audio_out_queued_ms()
{
    if (!Source || Queue.empty() || !alcGetCurrentContext())
        return 0;
    collect();
    int64_t frames = 0;
    for (const Queued &q : Queue)
        frames += q.frames;
    ALint offset = 0;
    alGetSourcei(Source, AL_SAMPLE_OFFSET, &offset);
    frames -= offset;
    return frames > 0 && Rate > 0 ? (int)((frames * 1000 + Rate - 1) / Rate) : 0;  // 0 hanya bila betul-betul kosong
}

bool audio_out_playing()
{
    if (!Source || !alcGetCurrentContext())
        return false;
    ALint state = 0;
    alGetSourcei(Source, AL_SOURCE_STATE, &state);
    return state == AL_PLAYING;
}

void audio_out_play()
{
    if (Source && alcGetCurrentContext())
        alSourcePlay(Source);
}

void audio_out_volume(float gain)
{
    if (!(gain > 0.0f))
        gain = 0.0f;
    if (gain > 1.0f)
        gain = 1.0f;
    if (gain == Gain)
        return;
    Gain = gain;
    if (Source && alcGetCurrentContext())
        alSourcef(Source, AL_GAIN, Gain);
}

void audio_out_close()
{
    if (Source && alcGetCurrentContext())
    {
        alSourceStop(Source);
        alSourcei(Source, AL_BUFFER, 0);
        alDeleteSources(1, &Source);
        for (const Queued &q : Queue)
            alDeleteBuffers(1, &q.id);
        alGetError();
    }
    Source = 0;
    Queue.clear();
    ErrorLogged = false;
}
}  // namespace game
}  // namespace mcsamp
