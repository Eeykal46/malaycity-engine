// C++, source/samp/core/http_stream.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S17b: client HTTP kecil untuk audio stream (RPC 41): fail lagu dan radio internet (Shoutcast "ICY 200 OK", Icecast).
// Buat apa yang bass.dll buat untuk SA-MP PC: GET HTTP/1.1, User-Agent "SA-MP/0.3", Icy-MetaData: 1, redirect,
// Transfer-Encoding chunked, tajuk lagu dari metadata ICY, senarai main PLS / M3U. http:// dan https:// (S19c: TLS 1.2 /
// 1.3 dari source/samp/vendor/mbedtls, sijil server disemak dengan senarai akar Mozilla source/ui/mcui/ca/cacert.pem). Dipanggil
// dari thread audio stream sahaja (menyekat, tapi semak tanda henti setiap 100 ms). Tiada kod GTA.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace mcsamp
{
struct HttpUrl
{
    bool tls = false;        // https://
    std::string host;        // tanpa [ ] (IPv6)
    int port = 80;
    std::string path = "/";  // laluan + ?query, sedia untuk baris permintaan (ruang / aksara kawalan jadi %XX)
    std::string login;       // "nama:kata" dari http://nama:kata@host (Basic), atau kosong
};
// false + error kalau bukan http:// atau https:// yang sah ("ftp is not supported ...", "bad host")
bool parse_url(const std::string &text, HttpUrl &url, std::string &error);
// Rujukan (Location, baris M3U) relatif kepada url
std::string join_url(const HttpUrl &base, const std::string &reference);

// Satu sambungan (TCP atau TLS). Ujian ganti dengan sumber dalam memori.
class NetSource
{
public:
    static constexpr int Closed = 0, Failed = -1, Nothing = -2;
    virtual ~NetSource() {}
    // > 0 bait; Closed = pihak sana tutup; Failed = ralat; Nothing = tiada apa-apa dalam timeout_ms
    virtual int receive(uint8_t *data, int size, int timeout_ms) = 0;
    virtual const char *security() const { return ""; }  // "TLS 1.3", "" = http biasa
};
// Sambung ke url.host:url.port dan hantar request. nullptr + error kalau gagal atau stop.
using NetConnect = std::unique_ptr<NetSource> (*)(const HttpUrl &url, const std::string &request,
                                                  const std::atomic<bool> &stop, std::string &error);
extern NetConnect http_connect;  // soket sebenar; ujian (tools/stream_check, fuzz) tukar

class HttpStream
{
public:
    explicit HttpStream(const std::atomic<bool> &stop) : stop_(stop) {}

    // Buka url (redirect diikut). from > 0 = sambung fail dari bait tu (Range). false = error()
    bool open(const std::string &url, uint64_t from = 0);
    static constexpr int End = 0, Lost = -1;
    // Bait audio (tanpa bingkai HTTP dan tanpa metadata ICY): > 0; End = data habis; Lost = putus / stop, error()
    int read(uint8_t *out, int size);

    const std::string &error() const { return error_; }
    const HttpUrl &url() const { return url_; }        // selepas redirect
    const std::string &address() const { return address_; }  // url() sebagai teks (dengan nama:kata), untuk sambung semula
    const std::string &content_type() const { return type_; }
    const char *security() const { return net_ ? net_->security() : ""; }
    bool live() const { return live_; }                // radio (kepala icy-*): tiada hujung, sambung semula kalau putus
    int64_t length() const { return length_; }         // -1 = tak diketahui
    uint64_t position() const { return position_; }    // bait badan fail yang sudah dibaca (untuk Range)
    const std::string &station() const { return station_; }  // icy-name (bait asal server)
    bool take_title(std::string &title);               // tajuk ICY baru sejak panggilan lepas (bait asal server)

private:
    bool headers();
    void header_line(const std::string &line);
    int fill();
    int byte();
    int body(uint8_t *out, int size);
    bool chunk_header();
    void metadata(const std::string &text);
    void clear();

    const std::atomic<bool> &stop_;
    std::unique_ptr<NetSource> net_;
    HttpUrl url_;
    std::string address_;
    uint8_t buf_[8192];
    int at_ = 0, end_ = 0, wait_limit_ = 0;
    int status_ = 0;
    std::string error_, type_, location_, station_, title_;
    int64_t length_ = -1;
    uint64_t position_ = 0, body_read_ = 0;
    uint64_t chunk_left_ = 0;
    int meta_interval_ = 0, until_meta_ = 0;
    bool chunked_ = false, first_chunk_ = true, live_ = false, ended_ = false, title_new_ = false;
};

// "StreamTitle='...';" dalam satu blok metadata ICY; false = tiada
bool title_from_metadata(const std::string &text, std::string &title);

// Senarai main: PLS ([playlist] FileN=) atau M3U (satu URL setiap baris)
bool looks_like_playlist(const std::string &content_type, const std::string &path, const uint8_t *data, size_t size);
std::vector<std::string> playlist_entries(const std::string &text, const HttpUrl &base);
}  // namespace mcsamp
