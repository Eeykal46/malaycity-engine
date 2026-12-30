// C++, source/samp/core/audio_decoder.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S17b: penyahkod audio internet (RPC 41 PlayAudioStream). Bait fail / radio masuk sedikit-sedikit (feed), sampel 16-bit
// mono / stereo keluar lewat AudioSink. Jenis dikenal dari kandungan, bukan nama fail: MP3 (MPEG 1 / 2 / 2.5 layer I-III,
// dr_mp3), Ogg Vorbis (libvorbis) dan WAV PCM. Dokumen PlayAudioStreamForPlayer (SA-MP / open.mp): format sah = mp3 dan
// ogg/vorbis. AAC, Opus, FLAC tak disokong: create_audio_decoder beri namanya untuk log. Tiada thread dan tiada kod GTA di sini.
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace mcsamp
{
class AudioSink
{
public:
    virtual ~AudioSink() {}
    // channels 1 (mono) atau 2 (kiri kanan berselang), frames = sampel setiap saluran
    virtual void pcm(int rate, int channels, const int16_t *samples, int frames) = 0;
    // Ogg: tag artist + title strim logik baru (setiap lagu dalam radio Ogg); UTF-8, boleh kosong
    virtual void tags(const char *artist, const char *title) = 0;
};

class AudioDecoder
{
public:
    virtual ~AudioDecoder() {}
    virtual const char *name() const = 0;
    // false = tak boleh diteruskan (data bukan jenis ni / rosak teruk)
    virtual bool feed(const uint8_t *data, size_t size, AudioSink &sink) = 0;
    virtual void finish(AudioSink &sink) = 0;  // tiada data lagi: baki frame dikeluarkan
};

// Bait pertama yang cukup untuk kenal jenis (kurang dari ni hanya kalau fail memang pendek)
constexpr size_t AudioSniffBytes = 64;

// Pilih penyahkod dari bait pertama + Content-Type. nullptr = tak disokong, why = sebab untuk log ("AAC", "a web page").
std::unique_ptr<AudioDecoder> create_audio_decoder(const uint8_t *data, size_t size, const std::string &content_type,
                                                   std::string &why);
}  // namespace mcsamp
