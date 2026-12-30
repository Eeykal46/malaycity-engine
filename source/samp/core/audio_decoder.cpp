// C++, source/samp/core/audio_decoder.cpp, semua platform. Lihat audio_decoder.h.
#include "audio_decoder.h"

#include "../vendor/xiph/mc_vorbis.h"

#include <cstring>
#include <vector>

#ifdef _WIN32
#define strncasecmp _strnicmp
#else
#include <strings.h>
#endif

#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#define DRMP3_API static
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "../vendor/dr_mp3/dr_mp3.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace mcsamp
{
namespace
{
bool starts(const uint8_t *data, size_t size, const char *text, size_t length)
{
    return size >= length && memcmp(data, text, length) == 0;
}

// Tag ID3v2 di depan fail MP3 (gambar album boleh beratus KB): jumlah bait yang mesti dilangkau, 0 = tiada
size_t id3v2_size(const uint8_t *d, size_t size)
{
    if (size < 10 || memcmp(d, "ID3", 3) != 0 || ((d[6] | d[7] | d[8] | d[9]) & 0x80))
        return 0;
    const size_t body = (size_t)d[6] << 21 | (size_t)d[7] << 14 | (size_t)d[8] << 7 | d[9];
    return 10 + body + (d[5] & 0x10 ? 10 : 0);
}

class Mp3Decoder : public AudioDecoder
{
public:
    Mp3Decoder() { drmp3dec_init(&dec_); }
    const char *name() const override { return "MP3"; }

    bool feed(const uint8_t *data, size_t size, AudioSink &sink) override
    {
        if (skip_)  // baki tag ID3v2
        {
            const size_t n = size < skip_ ? size : skip_;
            skip_ -= n;
            data += n;
            size -= n;
        }
        buffer_.insert(buffer_.end(), data, data + size);
        if (!started_)
        {
            if (buffer_.size() < 10)
                return true;
            started_ = true;
            const size_t tag = id3v2_size(buffer_.data(), buffer_.size());
            const size_t n = tag < buffer_.size() ? tag : buffer_.size();
            skip_ = tag - n;
            buffer_.erase(buffer_.begin(), buffer_.begin() + (ptrdiff_t)n);
        }
        decode(sink, false);
        return decoded_ || skipped_ < GiveUpBytes;
    }

    void finish(AudioSink &sink) override { decode(sink, true); }

private:
    // Sebelum frame pertama: cari 10 kepala frame berturut (minimp3 minta >= 16 KB). Lepas tu cukup satu frame + kepala
    // frame seterusnya (frame terbesar 2304 bait), supaya radio 32 kbit/s tak lambat bermula.
    static constexpr size_t SyncBytes = 16384, FrameBytes = 2 * DRMP3_MAX_FREE_FORMAT_FRAME_SIZE + 16;
    static constexpr size_t GiveUpBytes = 256 * 1024;  // tiada satu frame pun dalam bait sebanyak ni = bukan MP3

    void decode(AudioSink &sink, bool last)
    {
        size_t at = 0;
        while (at < buffer_.size())
        {
            const size_t left = buffer_.size() - at;
            if (!last && left < (synced_ ? FrameBytes : SyncBytes))
                break;
            drmp3dec_frame_info info;
            memset(&info, 0, sizeof(info));
            const int frames = drmp3dec_decode_frame(&dec_, buffer_.data() + at,
                                                     (int)(left < MaxCall ? left : MaxCall), pcm_, &info);
            if (info.frame_bytes <= 0)
                break;
            size_t used = (size_t)info.frame_bytes;
            if (frames <= 0 && info.layer == 0 && !last)
            {
                // tiada frame sah: decoder langkau semua bait yang dilihat. Simpan hujungnya, mungkin separuh frame.
                synced_ = false;
                if (used + FrameBytes > left)
                    used = left > FrameBytes ? left - FrameBytes : 0;
                if (!used)
                    break;
            }
            at += used < left ? used : left;
            if (frames > 0 && info.channels > 0 && info.sample_rate > 0)
            {
                synced_ = decoded_ = true;
                sink.pcm(info.sample_rate, info.channels, pcm_, frames);
            }
            else
                skipped_ += used;
        }
        buffer_.erase(buffer_.begin(), buffer_.begin() + (ptrdiff_t)at);
    }

    static constexpr size_t MaxCall = 1 << 20;
    drmp3dec dec_;
    std::vector<uint8_t> buffer_;
    int16_t pcm_[DRMP3_MAX_SAMPLES_PER_FRAME];
    size_t skip_ = 0, skipped_ = 0;
    bool started_ = false, synced_ = false, decoded_ = false;
};

class VorbisDecoder : public AudioDecoder
{
public:
    VorbisDecoder() : v_(mc_vorbis_new(on_pcm, on_tags, this)) {}
    ~VorbisDecoder() override { mc_vorbis_delete(v_); }
    const char *name() const override { return "Ogg Vorbis"; }
    bool feed(const uint8_t *data, size_t size, AudioSink &sink) override
    {
        if (!v_)
            return false;
        sink_ = &sink;
        bool ok = true;
        while (ok && size)
        {
            const size_t n = size < 65536 ? size : 65536;
            ok = mc_vorbis_feed(v_, data, (int)n) == 0;
            data += n;
            size -= n;
            fed_ += n;
        }
        sink_ = nullptr;
        return ok && (decoded_ || fed_ < GiveUpBytes);
    }
    void finish(AudioSink &) override {}

private:
    static constexpr size_t GiveUpBytes = 1024 * 1024;
    static void on_pcm(void *user, int rate, int channels, const short *pcm, int frames)
    {
        VorbisDecoder *d = (VorbisDecoder *)user;
        d->decoded_ = true;
        if (d->sink_)
            d->sink_->pcm(rate, channels, pcm, frames);
    }
    static void on_tags(void *user, const char *artist, const char *title)
    {
        VorbisDecoder *d = (VorbisDecoder *)user;
        if (d->sink_)
            d->sink_->tags(artist, title);
    }
    mc_vorbis *v_;
    AudioSink *sink_ = nullptr;
    size_t fed_ = 0;
    bool decoded_ = false;
};

// WAV: PCM 8 / 16 / 24 / 32 bit + float 32 bit, 1..8 saluran (dua pertama dipakai)
class WavDecoder : public AudioDecoder
{
public:
    const char *name() const override { return "WAV"; }

    bool feed(const uint8_t *data, size_t size, AudioSink &sink) override
    {
        buffer_.insert(buffer_.end(), data, data + size);
        size_t at = 0;
        while (!in_data_)
        {
            const uint8_t *p = buffer_.data() + at;
            const size_t left = buffer_.size() - at;
            if (skip_)
            {
                const size_t n = left < skip_ ? left : (size_t)skip_;
                skip_ -= n;
                at += n;
                if (skip_)
                    break;
                continue;
            }
            if (!riff_)
            {
                if (left < 12)
                    break;
                if (memcmp(p, "RIFF", 4) != 0 || memcmp(p + 8, "WAVE", 4) != 0)
                    return false;
                riff_ = true;
                at += 12;
                continue;
            }
            if (left < 8)
                break;
            const uint32_t length = u32(p + 4);
            if (memcmp(p, "fmt ", 4) == 0)
            {
                if (length < 16 || length > 4096)
                    return false;
                if (left < 8 + (size_t)length)
                    break;
                if (!format(p + 8, length))
                    return false;
                at += 8 + length + (length & 1);
                if (at > buffer_.size())  // bait pelapik belum sampai
                {
                    skip_ = at - buffer_.size();
                    at = buffer_.size();
                }
            }
            else if (memcmp(p, "data", 4) == 0)
            {
                if (!rate_)
                    return false;
                in_data_ = true;
                // 0 atau 0xFFFFFFFF = panjang tak diketahui (strim): sampai habis
                data_left_ = length == 0 || length == 0xFFFFFFFFu ? UINT64_MAX : length;
                at += 8;
            }
            else
            {
                at += 8;
                skip_ = (uint64_t)length + (length & 1);
            }
        }
        if (in_data_)
            at += samples(buffer_.data() + at, buffer_.size() - at, sink);
        buffer_.erase(buffer_.begin(), buffer_.begin() + (ptrdiff_t)at);
        return true;
    }
    void finish(AudioSink &) override {}

private:
    static uint32_t u32(const uint8_t *p)
    {
        return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
    }
    static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

    bool format(const uint8_t *p, uint32_t length)
    {
        uint16_t tag = u16(p);
        channels_ = u16(p + 2);
        rate_ = (int)u32(p + 4);
        bits_ = u16(p + 14);
        if (tag == 0xFFFE && length >= 26)  // WAVE_FORMAT_EXTENSIBLE: jenis sebenar = 2 bait pertama GUID
            tag = u16(p + 24);
        is_float_ = tag == 3;
        const bool known = (tag == 1 && (bits_ == 8 || bits_ == 16 || bits_ == 24 || bits_ == 32)) ||
                           (tag == 3 && bits_ == 32);
        if (!known || channels_ < 1 || channels_ > 8 || rate_ < 4000 || rate_ > 192000)
        {
            rate_ = 0;
            return false;
        }
        return true;
    }

    int16_t sample(const uint8_t *p) const
    {
        if (is_float_)
        {
            float f;
            const uint32_t v = u32(p);
            memcpy(&f, &v, 4);
            f *= 32767.0f;
            return !(f > -32768.0f) ? (int16_t)-32768 : !(f < 32767.0f) ? (int16_t)32767 : (int16_t)f;
        }
        switch (bits_)
        {
        case 8:
            return (int16_t)(((int)p[0] - 128) * 256);
        case 16:
            return (int16_t)u16(p);
        case 24:
            return (int16_t)u16(p + 1);
        default:
            return (int16_t)u16(p + 2);
        }
    }

    size_t samples(const uint8_t *p, size_t size, AudioSink &sink)
    {
        const size_t width = (size_t)bits_ / 8, block = width * (size_t)channels_;
        const int out = channels_ == 1 ? 1 : 2;
        size_t used = 0;
        int16_t pcm[1024];
        while (size - used >= block && data_left_ >= block)
        {
            int frames = 0;
            while (frames < 1024 / out && size - used >= block && data_left_ >= block)
            {
                for (int c = 0; c < out; ++c)
                    pcm[frames * out + c] = sample(p + used + width * (size_t)c);
                ++frames;
                used += block;
                if (data_left_ != UINT64_MAX)
                    data_left_ -= block;
            }
            sink.pcm(rate_, out, pcm, frames);
        }
        return data_left_ < block ? size : used;  // chunk selepas data (LIST ...) dibuang
    }

    std::vector<uint8_t> buffer_;
    uint64_t skip_ = 0, data_left_ = 0;
    int rate_ = 0, channels_ = 0, bits_ = 0;
    bool riff_ = false, in_data_ = false, is_float_ = false;
};

bool type_is(const std::string &type, const char *prefix)
{
    return strncasecmp(type.c_str(), prefix, strlen(prefix)) == 0;
}
}  // namespace

std::unique_ptr<AudioDecoder> create_audio_decoder(const uint8_t *d, size_t size, const std::string &type,
                                                   std::string &why)
{
    if (starts(d, size, "OggS", 4))
    {
        // halaman pertama: kepala 27 bait + jadual segmen, kemudian paket pertama codec
        const size_t body = size > 26 ? 27 + (size_t)d[26] : size;
        if (body < size && starts(d + body, size - body, "OpusHead", 8))
        {
            why = "Opus";
            return nullptr;
        }
        if (body < size && starts(d + body, size - body, "\x7F" "FLAC", 5))
        {
            why = "FLAC";
            return nullptr;
        }
        return std::unique_ptr<AudioDecoder>(new VorbisDecoder());
    }
    if (starts(d, size, "RIFF", 4) && size >= 12 && memcmp(d + 8, "WAVE", 4) == 0)
        return std::unique_ptr<AudioDecoder>(new WavDecoder());
    if (starts(d, size, "fLaC", 4))
        why = "FLAC";
    else if (size >= 8 && memcmp(d + 4, "ftyp", 4) == 0)
        why = "MP4 / AAC";
    else if (type_is(type, "audio/aac") || type_is(type, "audio/x-aac") || type_is(type, "audio/mp4") ||
             (size >= 2 && d[0] == 0xFF && (d[1] & 0xF6) == 0xF0))
        why = "AAC";
    else if (type_is(type, "text/") || type_is(type, "application/json") || type_is(type, "image/") ||
             type_is(type, "video/"))
        why = "not audio (" + type.substr(0, 40) + ")";
    else if (size == 0)
        why = "no data";
    if (!why.empty())
        return nullptr;
    return std::unique_ptr<AudioDecoder>(new Mp3Decoder());
}
}  // namespace mcsamp
