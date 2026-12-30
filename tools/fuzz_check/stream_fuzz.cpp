// C++17, tools/fuzz_check/stream_fuzz.cpp, Linux (clang libFuzzer; g++ dengan -DMC_FUZZ_REPLAY untuk ulang fail sahaja).
// Ujian fuzz audio stream S17: apa sahaja yang server radio di internet boleh hantar. Bait pertama pilih cara:
//   0 / 1 = data terus ke penyahkod (0 sekali gus, 1 dalam kepingan ikut bait kedua)
//   2     = jawapan HTTP mentah: baki input ialah bait dari server (dibahagi "\xFF\xFE\xFD" untuk setiap sambungan:
//           redirect, senarai main, Range), kemudian kenal jenis + nyahkod macam thread audio stream
#include "../../source/samp/core/audio_decoder.h"
#include "../../source/samp/core/http_stream.h"
#include "../../source/samp/core/text.h"

#include "mc_samp.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>

using namespace mcsamp;

// sambungan sebenar (soket, TLS + akar sijil) tak pernah dibuka di sini
extern "C" void mc_samp_log(const char *, ...)
{
}

extern "C" void *mc_samp_platform_load_asset(const char *, size_t *)
{
    return nullptr;
}

namespace
{
std::deque<std::string> Answers;

class MemorySource : public NetSource
{
public:
    explicit MemorySource(std::string d) : data_(std::move(d)) {}
    int receive(uint8_t *out, int size, int) override
    {
        if (at_ >= data_.size())
            return at_ % 3 == 0 ? Closed : Failed;
        size_t n = 1 + (uint8_t)data_[at_] * 7u;  // kepingan tak sekata macam TCP
        n = n < data_.size() - at_ ? n : data_.size() - at_;
        n = n < (size_t)size ? n : (size_t)size;
        memcpy(out, data_.data() + at_, n);
        at_ += n;
        return (int)n;
    }

private:
    std::string data_;
    size_t at_ = 0;
};

std::unique_ptr<NetSource> connect_memory(const HttpUrl &url, const std::string &request, const std::atomic<bool> &,
                                          std::string &error)
{
    // apa pun URL dari server: baris permintaan mesti satu baris, tiada kepala tambahan
    const size_t line = request.find("\r\n");
    if (request.compare(0, 5, "GET /") != 0 || request.substr(0, line).find_first_of("\r\n\t") != std::string::npos ||
        request.find("\r\n\r\n") != request.size() - 4 || url.port < 1 || url.port > 65535)
        abort();
    size_t lines = 0;
    for (size_t i = 0; (i = request.find('\n', i)) != std::string::npos; ++i)
        ++lines;
    if (lines != 7 + (url.login.empty() ? 0 : 1) + (request.find("\r\nRange: ") != std::string::npos ? 1 : 0))
        abort();
    if (Answers.empty())
    {
        error = "nobody there";
        return nullptr;
    }
    std::unique_ptr<NetSource> s(new MemorySource(std::move(Answers.front())));
    Answers.pop_front();
    return s;
}

struct Count : AudioSink
{
    uint64_t frames = 0, sum = 0;
    void pcm(int rate, int channels, const int16_t *p, int n) override
    {
        if (rate < 1 || channels < 1 || channels > 2 || n < 1 || n > 100000)
            abort();
        for (int i = 0; i < n * channels; ++i)
            sum += (uint16_t)p[i];  // sampel yang tak diisi = MemorySanitizer / nilai rawak
        frames += (uint64_t)n;
    }
    void tags(const char *a, const char *t) override { sum += strlen(a) + strlen(t) + json_utf8(t, 160).size(); }
};

void decode(const uint8_t *d, size_t size, size_t step, const std::string &type)
{
    std::string why;
    std::unique_ptr<AudioDecoder> dec = create_audio_decoder(d, size < 512 ? size : 512, type, why);
    Count c;
    if (!dec)
        return;
    for (size_t at = 0; at < size; at += step)
        if (!dec->feed(d + at, step < size - at ? step : size - at, c))
            return;
    dec->finish(c);
}

void pipeline(int depth)
{
    static const std::atomic<bool> Stop{false};
    HttpStream h(Stop);
    if (!h.open("http://me:pw@radio.test:8000/live", depth ? 100 : 0))
        return;
    std::string all;
    uint8_t b[700];
    int n;
    std::string title;
    while (all.size() < 300000 && (n = h.read(b, sizeof(b))) > 0)
    {
        all.append((const char *)b, (size_t)n);
        if (h.take_title(title))
            json_utf8(title.c_str(), 160);
    }
    if (looks_like_playlist(h.content_type(), h.url().path, (const uint8_t *)all.data(), all.size()))
    {
        for (const std::string &e : playlist_entries(all, h.url()))
        {
            HttpUrl u;
            std::string error;
            if (parse_url(e, u, error))
                for (char c : u.host + u.path)
                    if ((uint8_t)c <= 0x20 || (uint8_t)c >= 0x7F)
                        abort();
        }
        if (depth < 3)
            pipeline(depth + 1);
        return;
    }
    decode((const uint8_t *)all.data(), all.size(), 4096, h.content_type());
}
}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    http_connect = connect_memory;
    if (size < 2)
        return 0;
    if (data[0] % 3 == 0)
        decode(data + 2, size - 2, size, "");
    else if (data[0] % 3 == 1)
        decode(data + 2, size - 2, 1 + data[1] * 5u, "");
    else
    {
        Answers.clear();
        const std::string all((const char *)data + 2, size - 2);
        for (size_t at = 0;;)
        {
            const size_t end = all.find("\xFF\xFE\xFD", at);
            Answers.push_back(all.substr(at, end == std::string::npos ? std::string::npos : end - at));
            if (end == std::string::npos)
                break;
            at = end + 3;
        }
        pipeline(0);
    }
    return 0;
}

#ifdef MC_FUZZ_REPLAY
int main(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i)
    {
        FILE *f = fopen(argv[i], "rb");
        if (!f)
            continue;
        std::string s;
        char b[4096];
        size_t n;
        while ((n = fread(b, 1, sizeof(b), f)) > 0)
            s.append(b, n);
        fclose(f);
        LLVMFuzzerTestOneInput((const uint8_t *)s.data(), s.size());
    }
    printf("%d files, no problem\n", argc - 1);
}
#endif
