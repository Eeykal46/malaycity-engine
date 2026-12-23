// C++, mc/samp/core/http_stream.cpp, semua platform. Lihat http_stream.h.
#include "http_stream.h"

#include "mc_samp.h"

#include "../vendor/mbedtls/mc_tls.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#define strncasecmp _strnicmp
#else
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace mcsamp
{
namespace
{
constexpr int ConnectMs = 10000;   // BASS_CONFIG_NET_TIMEOUT SA-MP PC
constexpr int AnswerMs = 10000;    // tunggu kepala jawapan
constexpr int StallMs = 15000;     // radio senyap selama ni = dianggap putus (rangkaian telefon bertukar WiFi / 4G)
constexpr int SliceMs = 100;       // semak tanda henti
constexpr int MaxRedirects = 8;
constexpr size_t MaxHead = 32768;  // kepala jawapan
constexpr size_t MaxEntries = 16;  // baris senarai main yang dicuba

int now_ms()
{
    return (int)(std::chrono::duration_cast<std::chrono::milliseconds>(
                     std::chrono::steady_clock::now().time_since_epoch())
                     .count() &
                 0x3FFFFFFF);
}

bool prefix(const std::string &text, const char *start)
{
    return strncasecmp(text.c_str(), start, strlen(start)) == 0;
}

std::string trim(const std::string &s)
{
    size_t a = 0, b = s.size();
    while (a < b && (uint8_t)s[a] <= ' ')
        ++a;
    while (b > a && (uint8_t)s[b - 1] <= ' ')
        --b;
    return s.substr(a, b - a);
}

int hex_digit(int c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

std::string percent_decode(const std::string &s)
{
    std::string out;
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == '%' && i + 2 < s.size() && hex_digit(s[i + 1]) >= 0 && hex_digit(s[i + 2]) >= 0)
        {
            out += (char)(hex_digit(s[i + 1]) << 4 | hex_digit(s[i + 2]));
            i += 2;
        }
        else
            out += s[i];
    return out;
}

std::string base64(const std::string &s)
{
    static const char Digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    for (size_t i = 0; i < s.size(); i += 3)
    {
        const uint32_t a = (uint8_t)s[i], b = i + 1 < s.size() ? (uint8_t)s[i + 1] : 0,
                       c = i + 2 < s.size() ? (uint8_t)s[i + 2] : 0, v = a << 16 | b << 8 | c;
        out += Digits[v >> 18];
        out += Digits[v >> 12 & 63];
        out += i + 1 < s.size() ? Digits[v >> 6 & 63] : '=';
        out += i + 2 < s.size() ? Digits[v & 63] : '=';
    }
    return out;
}

bool number(const std::string &text, uint64_t &value)
{
    size_t i = 0;
    value = 0;
    for (; i < text.size() && text[i] >= '0' && text[i] <= '9'; ++i)
    {
        if (value > (UINT64_MAX >> 8) / 10)
            return false;
        value = value * 10 + (uint64_t)(text[i] - '0');
    }
    return i > 0;
}

// ---------------------------------------------------------------- TCP

#ifdef _WIN32
using Socket = SOCKET;
const Socket NoSocket = INVALID_SOCKET;
void close_socket(Socket s) { closesocket(s); }
bool would_block() { return WSAGetLastError() == WSAEWOULDBLOCK || WSAGetLastError() == WSAEINPROGRESS; }
bool interrupted() { return false; }
bool set_nonblocking(Socket s)
{
    u_long on = 1;
    return ioctlsocket(s, FIONBIO, &on) == 0;
}
void network_ready()
{
    static bool done;  // SA-MP (RakNet) panggil WSAStartup sendiri; panggilan berganda dibenarkan
    if (!done)
    {
        WSADATA data;
        done = WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }
}
#define poll WSAPoll
#else
using Socket = int;
const Socket NoSocket = -1;
void close_socket(Socket s) { close(s); }
bool would_block() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS; }
bool interrupted() { return errno == EINTR; }
bool set_nonblocking(Socket s)
{
    const int flags = fcntl(s, F_GETFL, 0);
    return flags >= 0 && fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
}
void network_ready() {}
#endif

// 1 = sedia, 0 = tiada dalam timeout_ms, -1 = ralat
int wait_socket(Socket s, short events, int timeout_ms)
{
    pollfd p;
    memset(&p, 0, sizeof(p));
    p.fd = s;
    p.events = events;
    const int r = poll(&p, 1, timeout_ms);
    if (r < 0)
        return interrupted() ? 0 : -1;
    return r > 0 ? 1 : 0;
}

#ifdef MSG_NOSIGNAL
constexpr int SendFlags = MSG_NOSIGNAL;  // tanpa ni, server yang tutup sambungan = SIGPIPE = app mati
#else
constexpr int SendFlags = 0;  // Darwin: SO_NOSIGPIPE pada soket
#endif

class TcpSource : public NetSource
{
public:
    explicit TcpSource(Socket s) : socket_(s) {}
    ~TcpSource() override { close_socket(socket_); }
    bool send(const std::string &data, const std::atomic<bool> &stop)
    {
        size_t sent = 0;
        for (int waited = 0; sent < data.size() && !stop && waited < AnswerMs;)
        {
            const int n = (int)::send(socket_, data.data() + sent, data.size() - sent, SendFlags);
            if (n > 0)
                sent += (size_t)n;
            else if (would_block() || interrupted())
            {
                if (wait_socket(socket_, POLLOUT, SliceMs) < 0)
                    return false;
                waited += SliceMs;
            }
            else
                return false;
        }
        return sent == data.size();
    }
    int receive(uint8_t *data, int size, int timeout_ms) override
    {
        const int ready = wait_socket(socket_, POLLIN, timeout_ms);
        if (ready <= 0)
            return ready == 0 ? Nothing : Failed;
        const int n = (int)recv(socket_, (char *)data, (size_t)size, 0);
        if (n >= 0)
            return n;
        return would_block() || interrupted() ? Nothing : Failed;
    }

private:
    Socket socket_;
};

// ---------------------------------------------------------------- TLS (https)

// Mbed TLS dibina tanpa kunci thread sendiri: lagu lama yang tengah ditutup dan lagu baru boleh bertindih sekejap
std::mutex TlsLock;

// Senarai akar Mozilla, sekali sahaja (~140 sijil)
bool tls_roots()
{
    static int count;
    if (count)
        return count > 0;
    size_t size = 0;
    char *file = (char *)mc_samp_platform_load_asset("mcui/ca/cacert.pem", &size);
    const std::string pem(file ? file : "", file ? size : 0);
    free(file);
    count = mc_tls_set_roots((const unsigned char *)pem.c_str(), pem.size() + 1);
    mc_samp_log("https: %d trusted root certificates loaded", count > 0 ? count : 0);
    return count > 0;
}

class TlsSource : public NetSource
{
public:
    explicit TlsSource(Socket s) : socket_(s) {}
    ~TlsSource() override
    {
        {
            std::lock_guard<std::mutex> k(TlsLock);
            mc_tls_free(tls_);
        }
        close_socket(socket_);
    }
    bool open(const std::string &host, const std::atomic<bool> &stop, std::string &error)
    {
        {
            std::lock_guard<std::mutex> k(TlsLock);
            if (tls_roots())
                tls_ = mc_tls_new(host.c_str(), this, send_some, receive_some);
        }
        if (!tls_)
        {
            error = "https is not available: the root certificates are missing";
            return false;
        }
        const int r = repeat(ConnectMs, stop, [this] { return mc_tls_handshake(tls_); });
        if (r > 0)
            return true;
        char why[96] = "no answer";
        if (r == MC_TLS_FAILED)
            mc_tls_error(tls_, why, sizeof(why));
        error = "no secure connection to " + host + ": " + why;
        return false;
    }
    bool send(const std::string &data, const std::atomic<bool> &stop)
    {
        for (size_t sent = 0; sent < data.size();)
        {
            const int n = repeat(AnswerMs, stop, [&] {
                return mc_tls_write(tls_, (const unsigned char *)data.data() + sent, data.size() - sent);
            });
            if (n <= 0)
                return false;
            sent += (size_t)n;
        }
        return true;
    }
    int receive(uint8_t *data, int size, int timeout_ms) override
    {
        static const std::atomic<bool> never{false};
        const int n = repeat(timeout_ms, never, [&] { return mc_tls_read(tls_, data, (size_t)size); });
        return n == MC_TLS_WANT_READ || n == MC_TLS_WANT_WRITE ? Nothing : n;  // Closed + Failed sama nilai
    }
    const char *security() const override { return mc_tls_version(tls_); }

private:
    // Ulang panggilan TLS sampai siap, gagal, atau limit_ms habis (pulang MC_TLS_WANT_*)
    template <typename Call> int repeat(int limit_ms, const std::atomic<bool> &stop, Call call)
    {
        const int start = now_ms();
        for (;;)
        {
            int n;
            {
                std::lock_guard<std::mutex> k(TlsLock);
                n = call();
            }
            const int left = limit_ms - (now_ms() - start);
            if ((n != MC_TLS_WANT_READ && n != MC_TLS_WANT_WRITE) || left <= 0 || stop)
                return n;
            if (wait_socket(socket_, n == MC_TLS_WANT_WRITE ? POLLOUT : POLLIN, left < SliceMs ? left : SliceMs) < 0)
                return MC_TLS_FAILED;
        }
    }
    static int send_some(void *self, const unsigned char *data, size_t size)
    {
        const int n = (int)::send(((TlsSource *)self)->socket_, (const char *)data, size, SendFlags);
        return n > 0 ? n : would_block() || interrupted() ? MC_TLS_WANT_WRITE : MC_TLS_FAILED;
    }
    static int receive_some(void *self, unsigned char *data, size_t size)
    {
        const int n = (int)recv(((TlsSource *)self)->socket_, (char *)data, size, 0);
        return n >= 0 ? n : would_block() || interrupted() ? MC_TLS_WANT_READ : MC_TLS_FAILED;
    }

    Socket socket_;
    mc_tls *tls_ = nullptr;
};

bool connect_socket(Socket s, const addrinfo *a, int limit_ms, const std::atomic<bool> &stop)
{
    if (!set_nonblocking(s))
        return false;
    if (connect(s, a->ai_addr, (socklen_t)a->ai_addrlen) == 0)
        return true;
    if (!would_block())
        return false;
    for (int waited = 0; waited < limit_ms && !stop; waited += SliceMs)
    {
        const int ready = wait_socket(s, POLLOUT, SliceMs);
        if (ready < 0)
            return false;
        if (ready > 0)
        {
            int failed = 0;
            socklen_t size = sizeof(failed);
            return getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&failed, &size) == 0 && failed == 0;
        }
    }
    return false;
}

std::unique_ptr<NetSource> socket_connect(const HttpUrl &url, const std::string &request, const std::atomic<bool> &stop,
                                          std::string &error)
{
    network_ready();
    addrinfo hint;
    memset(&hint, 0, sizeof(hint));
    hint.ai_family = AF_UNSPEC;  // rangkaian telefon IPv6 sahaja (NAT64): getaddrinfo beri alamat IPv6
    hint.ai_socktype = SOCK_STREAM;
    char port[8];
    snprintf(port, sizeof(port), "%d", url.port);
    addrinfo *list = nullptr;
#ifdef AI_ADDRCONFIG
    hint.ai_flags = AI_ADDRCONFIG;
#endif
    int failed = getaddrinfo(url.host.c_str(), port, &hint, &list);
    if (failed && hint.ai_flags)
    {
        hint.ai_flags = 0;  // mesin tanpa rangkaian luar (server di mesin sama)
        failed = getaddrinfo(url.host.c_str(), port, &hint, &list);
    }
    if (failed || !list)
    {
        error = "host not found: " + url.host;
        return nullptr;
    }
    Socket s = NoSocket;
    const int start = now_ms();
    for (const addrinfo *a = list; a && !stop; a = a->ai_next)
    {
        const int left = ConnectMs - (now_ms() - start);
        if (left <= 0)
            break;
        s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (s == NoSocket)
            continue;
#ifdef SO_NOSIGPIPE
        int on = 1;
        setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, (char *)&on, sizeof(on));
#endif
        // alamat bukan yang terakhir: 4 s sahaja (IPv6 rosak tak boleh habiskan masa IPv4)
        if (connect_socket(s, a, a->ai_next && left > 4000 ? 4000 : left, stop))
            break;
        close_socket(s);
        s = NoSocket;
    }
    freeaddrinfo(list);
    if (s == NoSocket)
    {
        error = "cannot connect to " + url.host + ":" + port;
        return nullptr;
    }
    if (url.tls)
    {
        std::unique_ptr<TlsSource> source(new TlsSource(s));
        if (!source->open(url.host, stop, error))
            return nullptr;
        if (source->send(request, stop))
            return std::unique_ptr<NetSource>(source.release());
    }
    else
    {
        std::unique_ptr<TcpSource> source(new TcpSource(s));
        if (source->send(request, stop))
            return std::unique_ptr<NetSource>(source.release());
    }
    error = "cannot send the request to " + url.host;
    return nullptr;
}

int default_port(bool tls)
{
    return tls ? 443 : 80;
}

std::string make_request(const HttpUrl &url, uint64_t from)
{
    std::string host = url.host.find(':') == std::string::npos ? url.host : "[" + url.host + "]";
    if (url.port != default_port(url.tls))
        host += ":" + std::to_string(url.port);
    std::string r = "GET " + url.path + " HTTP/1.1\r\nHost: " + host +
                    "\r\nUser-Agent: SA-MP/0.3\r\nAccept: */*\r\nIcy-MetaData: 1\r\nConnection: close\r\n";
    if (!url.login.empty())
        r += "Authorization: Basic " + base64(url.login) + "\r\n";
    if (from)
        r += "Range: bytes=" + std::to_string(from) + "-\r\n";
    return r + "\r\n";
}
}  // namespace

NetConnect http_connect = socket_connect;

// ---------------------------------------------------------------- URL

bool parse_url(const std::string &input, HttpUrl &url, std::string &error)
{
    url = HttpUrl();
    std::string text = trim(input);
    const size_t scheme = text.find("://");
    if (scheme != std::string::npos && scheme <= 8 && text.find('/') > scheme)
    {
        url.tls = scheme == 5 && prefix(text, "https");
        if (!url.tls && !(scheme == 4 && prefix(text, "http")))
        {
            error = text.substr(0, scheme) + " is not supported (http and https only)";
            return false;
        }
        text.erase(0, scheme + 3);
    }
    url.port = default_port(url.tls);
    const size_t end = text.find_first_of("/?#");
    std::string where = text.substr(0, end), path = end == std::string::npos ? "" : text.substr(end);
    const size_t fragment = path.find('#');
    if (fragment != std::string::npos)
        path.erase(fragment);
    if (path.empty() || path[0] != '/')
        path.insert(path.begin(), '/');

    const size_t login = where.rfind('@');
    if (login != std::string::npos)
    {
        url.login = percent_decode(where.substr(0, login));
        where.erase(0, login + 1);
    }
    size_t colon = where.rfind(':');
    if (!where.empty() && where[0] == '[')  // IPv6
    {
        const size_t close = where.find(']');
        if (close == std::string::npos)
        {
            error = "bad host";
            return false;
        }
        url.host = where.substr(1, close - 1);
        colon = close + 1 < where.size() && where[close + 1] == ':' ? close + 1 : std::string::npos;
    }
    else
        url.host = where.substr(0, colon);
    if (colon != std::string::npos)
    {
        uint64_t port = 0;
        const std::string digits = where.substr(colon + 1);
        if (!digits.empty() && (!number(digits, port) || port < 1 || port > 65535))
        {
            error = "bad port";
            return false;
        }
        if (port)
            url.port = (int)port;
    }
    bool good = !url.host.empty() && url.host.size() <= 253;
    for (char c : url.host)
        good = good && ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' ||
                        c == '-' || c == '_' || (c == ':' && where[0] == '['));
    if (!good)
    {
        error = "bad host";
        return false;
    }
    url.path.clear();
    for (char ch : path)
    {
        const uint8_t c = (uint8_t)ch;
        if (c <= 0x20 || c >= 0x7F || c == '"' || c == '<' || c == '>')
        {
            char hex[4];
            snprintf(hex, sizeof(hex), "%%%02X", (unsigned)c);
            url.path += hex;
        }
        else
            url.path += ch;
    }
    return true;
}

std::string join_url(const HttpUrl &base, const std::string &reference)
{
    const std::string r = trim(reference);
    const size_t scheme = r.find("://");
    if (scheme != std::string::npos && scheme <= 8 && r.find('/') > scheme)
        return r;
    const std::string protocol = base.tls ? "https:" : "http:";
    if (r.compare(0, 2, "//") == 0)
        return protocol + r;
    std::string root = protocol + "//" + (base.host.find(':') == std::string::npos ? base.host : "[" + base.host + "]");
    if (base.port != default_port(base.tls))
        root += ":" + std::to_string(base.port);
    if (r.empty())
        return root + base.path;
    if (r[0] == '/')
        return root + r;
    std::string folder = base.path.substr(0, base.path.find('?'));
    if (r[0] == '?')
        return root + folder + r;
    return root + folder.substr(0, folder.rfind('/') + 1) + r;
}

// ---------------------------------------------------------------- jawapan

void HttpStream::clear()
{
    net_.reset();
    at_ = end_ = status_ = 0;
    type_.clear();
    location_.clear();
    length_ = -1;
    position_ = body_read_ = chunk_left_ = 0;
    meta_interval_ = until_meta_ = 0;
    chunked_ = live_ = ended_ = false;
    first_chunk_ = true;
}

bool HttpStream::open(const std::string &first, uint64_t from)
{
    std::string text = first;
    station_.clear();
    for (int hop = 0; hop <= MaxRedirects; ++hop)
    {
        clear();
        if (!parse_url(text, url_, error_))
            return false;
        address_ = text;
        error_.clear();
        net_ = http_connect(url_, make_request(url_, from), stop_, error_);
        if (!net_)
        {
            if (error_.empty())
                error_ = "cannot connect to " + url_.host;
            return false;
        }
        wait_limit_ = AnswerMs;
        if (!headers())
            return false;
        wait_limit_ = StallMs;
        if (status_ >= 300 && status_ < 400 && status_ != 304 && !location_.empty())
        {
            text = join_url(url_, location_);
            continue;
        }
        if (status_ != 200 && status_ != 206)
        {
            error_ = "HTTP " + std::to_string(status_) + " from " + url_.host;
            return false;
        }
        until_meta_ = meta_interval_;
        position_ = from;
        if (from && status_ == 200)  // server tak kenal Range: bait yang sudah dimainkan dibaca semula dan dibuang
        {
            uint8_t skip[2048];
            for (uint64_t left = from; left;)
            {
                const int n = body(skip, left < sizeof(skip) ? (int)left : (int)sizeof(skip));
                if (n <= 0)
                {
                    if (error_.empty())
                        error_ = "the file got shorter";
                    return false;
                }
                left -= (uint64_t)n;
            }
            position_ = from;
        }
        return true;
    }
    error_ = "too many redirects";
    return false;
}

bool HttpStream::headers()
{
    for (int answers = 0; answers < 4; ++answers)
    {
        std::string line;
        size_t total = 0;
        bool first = true;
        for (;;)
        {
            const int c = byte();
            if (c < 0)
            {
                if (error_.empty())
                    error_ = "no HTTP answer from " + url_.host;
                return false;
            }
            if (++total > MaxHead)
            {
                error_ = "the HTTP answer has no end";
                return false;
            }
            if (c != '\n')
            {
                line += (char)c;
                if (first && line.size() == 4 && line != "HTTP" && line != "ICY ")
                {
                    error_ = url_.host + " is not an HTTP server";
                    return false;
                }
                continue;
            }
            while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
                line.pop_back();
            if (line.empty())
            {
                if (first)
                    continue;  // baris kosong sebelum jawapan
                break;
            }
            if (first)
            {
                first = false;
                live_ = line.compare(0, 4, "ICY ") == 0;
                const size_t space = line.find(' ');
                status_ = space == std::string::npos ? 0 : atoi(line.c_str() + space + 1);
            }
            else
                header_line(line);
            line.clear();
        }
        if (status_ >= 200)
            return true;
        if (status_ < 100)
        {
            error_ = "bad HTTP answer from " + url_.host;
            return false;
        }
        // 1xx: jawapan sebenar menyusul
    }
    error_ = "bad HTTP answer from " + url_.host;
    return false;
}

void HttpStream::header_line(const std::string &line)
{
    const size_t colon = line.find(':');
    if (colon == std::string::npos)
        return;
    const std::string name = line.substr(0, colon), value = trim(line.substr(colon + 1));
    auto is = [&name](const char *n) { return name.size() == strlen(n) && prefix(name, n); };
    uint64_t v = 0;
    if (is("content-type"))
        type_ = value;
    else if (is("content-length"))
    {
        if (number(value, v))
            length_ = (int64_t)v;
    }
    else if (is("transfer-encoding"))
        chunked_ = value.size() >= 7 && prefix(value.substr(value.size() - 7), "chunked");
    else if (is("location"))
        location_ = value;
    else if (prefix(name, "icy-"))
    {
        live_ = true;
        if (is("icy-metaint"))
        {
            if (number(value, v) && v > 0 && v <= (1u << 24))
                meta_interval_ = (int)v;
        }
        else if (is("icy-name"))
            station_ = value;
    }
}

// Penimbal diisi semula: > 0 = ada bait, 0 = ditutup, -1 = ralat / stop / tiada data terlalu lama
int HttpStream::fill()
{
    at_ = end_ = 0;
    for (int waited = 0; !stop_ && net_;)
    {
        const int n = net_->receive(buf_, (int)sizeof(buf_), SliceMs);
        if (n > 0)
        {
            end_ = n;
            return n;
        }
        if (n == NetSource::Closed)
            return 0;
        if (n == NetSource::Failed)
        {
            error_ = "connection lost";
            return -1;
        }
        waited += SliceMs;
        if (waited >= wait_limit_)
        {
            error_ = "no data for " + std::to_string(wait_limit_ / 1000) + " s";
            return -1;
        }
    }
    error_ = "stopped";
    return -1;
}

int HttpStream::byte()
{
    if (at_ == end_ && fill() <= 0)
        return -1;
    return buf_[at_++];
}

// "\r\n" selepas chunk lepas, kemudian "1a2b[;...]\r\n". false = ralat, atau chunk 0 (ended_)
bool HttpStream::chunk_header()
{
    std::string line;
    for (int blank = 0;;)
    {
        const int c = byte();
        if (c < 0)
        {
            if (error_.empty())
                error_ = "connection lost";
            return false;
        }
        if (c == '\n')
        {
            if (!line.empty())
                break;
            if (++blank > (first_chunk_ ? 0 : 1))
            {
                error_ = "bad chunk";
                return false;
            }
        }
        else if (c != '\r' && line.size() < 64)
            line += (char)c;
    }
    first_chunk_ = false;
    uint64_t size = 0;
    size_t i = 0;
    for (; i < line.size() && hex_digit(line[i]) >= 0 && size <= (UINT32_MAX >> 1); ++i)
        size = size << 4 | (uint64_t)hex_digit(line[i]);
    if (i == 0 || size > (UINT32_MAX >> 1))
    {
        error_ = "bad chunk";
        return false;
    }
    chunk_left_ = size;
    ended_ = size == 0;
    return size != 0;
}

int HttpStream::body(uint8_t *out, int size)
{
    if (!chunked_ && length_ >= 0 && body_read_ >= (uint64_t)length_)
        ended_ = true;
    if (ended_)
        return End;
    if (size <= 0)
        return Lost;
    if (chunked_ && chunk_left_ == 0 && !chunk_header())
        return ended_ ? End : Lost;
    if (at_ == end_)
    {
        const int r = fill();
        if (r < 0)
            return Lost;
        if (r == 0)
        {
            // ditutup tanpa Content-Length / chunk = cara HTTP/1.0 tamatkan fail; radio dan fail separuh = putus
            if (!chunked_ && length_ < 0 && !live_)
            {
                ended_ = true;
                return End;
            }
            error_ = live_ ? "the radio closed the connection" : "connection lost";
            return Lost;
        }
    }
    uint64_t n = (uint64_t)(end_ - at_);
    if (n > (uint64_t)size)
        n = (uint64_t)size;
    if (chunked_)
        n = n > chunk_left_ ? chunk_left_ : n;
    else if (length_ >= 0 && n > (uint64_t)length_ - body_read_)
        n = (uint64_t)length_ - body_read_;
    memcpy(out, buf_ + at_, (size_t)n);
    at_ += (int)n;
    body_read_ += n;
    position_ += n;
    if (chunked_)
        chunk_left_ -= n;
    return (int)n;
}

int HttpStream::read(uint8_t *out, int size)
{
    if (!net_)
        return Lost;
    if (meta_interval_ <= 0)
        return body(out, size);
    for (;;)
    {
        if (until_meta_ > 0)
        {
            const int n = body(out, size < until_meta_ ? size : until_meta_);
            if (n > 0)
                until_meta_ -= n;
            return n;
        }
        uint8_t block[255 * 16];
        uint8_t units = 0;
        int n = body(&units, 1);
        if (n <= 0)
            return n;
        const int bytes = units * 16;
        for (int got = 0; got < bytes; got += n)
        {
            n = body(block + got, bytes - got);
            if (n <= 0)
                return n;
        }
        if (bytes)
            metadata(std::string((const char *)block, (size_t)bytes));
        until_meta_ = meta_interval_;
    }
}

void HttpStream::metadata(const std::string &text)
{
    std::string title;
    if (title_from_metadata(text, title) && title != title_)
    {
        title_ = title;
        title_new_ = true;
    }
}

bool HttpStream::take_title(std::string &title)
{
    if (!title_new_)
        return false;
    title_new_ = false;
    title = title_;
    return true;
}

namespace
{
// Medan seterusnya bermula di sini: StreamUrl='
bool field_starts(const std::string &text, size_t at)
{
    size_t n = at;
    while (n < text.size() && n - at < 32 && ((text[n] >= 'a' && text[n] <= 'z') || (text[n] >= 'A' && text[n] <= 'Z')))
        ++n;
    return n > at && text.compare(n, 2, "='") == 0;
}
}  // namespace

// PC potong pada ';' pertama; tajuk yang ada ';' atau petik dalamnya ("Rock 'n' Roll; Live") dibaca penuh di sini: hujung
// = "';" yang diikuti hujung blok atau medan seterusnya
bool title_from_metadata(const std::string &text, std::string &title)
{
    static const char Key[] = "StreamTitle='";
    const size_t at = text.find(Key);
    if (at == std::string::npos)
        return false;
    const size_t start = at + sizeof(Key) - 1, first = text.find("';", start);
    size_t end = first;
    while (end != std::string::npos && end + 2 < text.size() && text[end + 2] != '\0' && !field_starts(text, end + 2))
        end = text.find("';", end + 1);
    if (end == std::string::npos)
        end = first;
    if (end == std::string::npos)
        end = text.find('\0', start);
    if (end == std::string::npos)
        end = text.size();
    title = trim(text.substr(start, end - start));
    return true;
}

// ---------------------------------------------------------------- senarai main

namespace
{
const uint8_t *skip_bom(const uint8_t *data, size_t &size)
{
    if (size >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF)
    {
        data += 3;
        size -= 3;
    }
    while (size && (*data == ' ' || *data == '\r' || *data == '\n' || *data == '\t'))
    {
        ++data;
        --size;
    }
    return data;
}

bool ends_with(const std::string &s, const char *end)
{
    const size_t n = strlen(end);
    return s.size() >= n && prefix(s.substr(s.size() - n), end);
}
}  // namespace

bool looks_like_playlist(const std::string &type, const std::string &path, const uint8_t *data, size_t size)
{
    data = skip_bom(data, size);
    const std::string start((const char *)data, size < 16 ? size : 16);
    if (prefix(start, "[playlist]") || prefix(start, "#EXTM3U"))
        return true;
    for (size_t i = 0; i < size && i < 64; ++i)  // audio, bukan teks (server silap Content-Type)
        if (data[i] < 9 || data[i] >= 0x7F)
            return false;
    if (!size)
        return false;
    static const char *const Types[] = {"audio/x-scpls",       "audio/scpls",          "application/pls",
                                        "audio/x-mpegurl",     "audio/mpegurl",        "application/x-mpegurl",
                                        "application/mpegurl", "application/vnd.apple.mpegurl"};
    for (const char *t : Types)
        if (prefix(type, t))
            return true;
    const std::string file = path.substr(0, path.find('?'));
    return ends_with(file, ".pls") || ends_with(file, ".m3u") || ends_with(file, ".m3u8");
}

std::vector<std::string> playlist_entries(const std::string &text, const HttpUrl &base)
{
    std::vector<std::string> list;
    size_t size = text.size();
    const uint8_t *data = skip_bom((const uint8_t *)text.data(), size);
    const std::string body((const char *)data, size);
    const bool pls = prefix(body, "[playlist]");
    for (size_t at = 0; at < body.size() && list.size() < MaxEntries;)
    {
        size_t end = body.find_first_of("\r\n", at);
        if (end == std::string::npos)
            end = body.size();
        std::string line = trim(body.substr(at, end - at));
        at = end + 1;
        if (pls)
        {
            // FileN=URL
            const size_t equals = line.find('=');
            if (!prefix(line, "file") || equals == std::string::npos)
                continue;
            line = trim(line.substr(equals + 1));
        }
        else if (line.empty() || line[0] == '#')
            continue;
        if (!line.empty())
            list.push_back(join_url(base, line));
    }
    return list;
}
}  // namespace mcsamp
