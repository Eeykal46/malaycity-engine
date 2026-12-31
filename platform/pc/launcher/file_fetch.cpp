// C++17, platform/pc/launcher/file_fetch.cpp, Windows (PC). Lihat file_fetch.h.
#include "file_fetch.h"

#include "https.h"
#include "ini_file.h"
#include "mc_system.h"

#include <windows.h>

#include <bcrypt.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace mcpc
{
const char *const PartExt = ".mcpart";

namespace
{
constexpr int Retries = 4;

BCRYPT_ALG_HANDLE provider(Hash::Kind kind)
{
    static const auto open = [](const wchar_t *name) {
        BCRYPT_ALG_HANDLE h = nullptr;
        BCryptOpenAlgorithmProvider(&h, name, nullptr, 0);
        return h;
    };
    static const BCRYPT_ALG_HANDLE both[] = {open(BCRYPT_MD5_ALGORITHM), open(BCRYPT_SHA256_ALGORITHM)};
    return both[kind];
}
}  // namespace

Hash::~Hash()
{
    if (hash_)
        BCryptDestroyHash(hash_);
}

void Hash::reset()
{
    if (hash_)
        BCryptDestroyHash(hash_);
    hash_ = nullptr;
    BCryptCreateHash(provider(kind_), &hash_, nullptr, 0, nullptr, 0, 0);
}

void Hash::add(const void *data, size_t size)
{
    if (hash_)
        BCryptHashData(hash_, (PUCHAR)data, (ULONG)size, 0);
}

std::string Hash::hex()
{
    UCHAR sum[32];
    const ULONG size = kind_ == Md5 ? 16 : 32;
    if (!hash_ || BCryptFinishHash(hash_, sum, size, 0) != 0)
        return "?";
    std::string out;
    for (ULONG i = 0; i < size; ++i)
    {
        out += "0123456789abcdef"[sum[i] >> 4];
        out += "0123456789abcdef"[sum[i] & 15];
    }
    return out;
}

int64_t file_size(const std::string &path)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &a) || (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        return -1;
    return (int64_t)a.nFileSizeHigh << 32 | a.nFileSizeLow;
}

std::string web_path(const std::string &path)
{
    std::string out;
    for (const unsigned char c : path)
    {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || strchr("/-_.~", c))
            out += (char)c;
        else
        {
            char code[4];
            snprintf(code, sizeof(code), "%%%02X", c);
            out += code;
        }
    }
    return out;
}

bool safe_path(const std::string &p)
{
    if (p.empty() || p[0] == '/' || p.find_first_of("\\:*?\"<>|") != std::string::npos || p.find('\0') != std::string::npos)
        return false;
    for (size_t start = 0; start <= p.size();)
    {
        size_t end = p.find('/', start);
        if (end == std::string::npos)
            end = p.size();
        const std::string part = p.substr(start, end - start);
        // Windows buang titik dan ruang di hujung nama, jadi ".. " pun naik satu folder
        if (part.empty() || part.back() == '.' || part.back() == ' ')
            return false;
        start = end + 1;
    }
    return p.rfind(".mc_", 0) != 0 && (p.size() < strlen(PartExt) || p.compare(p.size() - strlen(PartExt), std::string::npos, PartExt) != 0);
}

std::string file_hash(const std::string &path, Hash::Kind kind)
{
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return "";
    Hash hash(kind);
    std::vector<char> block(1 << 16);
    size_t got;
    while ((got = fread(block.data(), 1, block.size(), f)) > 0)
        hash.add(block.data(), got);
    const bool bad = ferror(f) != 0;
    fclose(f);
    return bad ? "" : hash.hex();
}

// Bait fail ke dalam hash; -1 = tak dapat dibaca atau dihentikan
int64_t FileFetch::read(const std::string &path, Hash &hash) const
{
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return -1;
    std::vector<char> block(1 << 16);
    int64_t n = 0;
    size_t got;
    while (!stopped() && (got = fread(block.data(), 1, block.size(), f)) > 0)
    {
        hash.add(block.data(), got);
        n += (int64_t)got;
        moved((int64_t)got);
    }
    const bool bad = ferror(f) || stopped();
    fclose(f);
    if (bad)
    {
        moved(-n);
        return -1;
    }
    return n;
}

bool FileFetch::run(std::string &error) const
{
    make_folders(target);
    // fail penuh yang saiznya dah betul: sahkan sahaja, jangan muat turun semula
    if (file_size(target) == size && !hash.empty())
    {
        verifying(true);
        Hash there(kind);
        const int64_t n = read(target, there);
        if (n >= 0 && there.hex() == hash)
            return true;
        if (n > 0)
            moved(-n);
        if (!stopped())
            mc_log("download: corrupt, downloading again: %s", target.c_str());
    }
    error = "stopped";
    for (int attempt = 1; attempt <= Retries && !stopped(); ++attempt)
    {
        int64_t counted = 0;
        if (once(counted, error))
            return true;
        moved(-counted);  // bait kekal dalam .mcpart: cubaan seterusnya sambung dan kira semula
        if (stopped())
            break;
        mc_log("download: %s attempt %d: %s", target.c_str(), attempt, error.c_str());
        for (int i = 0; i < attempt * 10 && !stopped(); ++i)
            Sleep(100);
    }
    return false;
}

bool FileFetch::once(int64_t &counted, std::string &error) const
{
    const std::string part = target + PartExt;
    Hash sum(kind);
    int64_t have = std::max<int64_t>(0, file_size(part));
    if (have > size)  // sisa senarai lama
    {
        DeleteFileA(part.c_str());
        have = 0;
    }
    if (have > 0)
    {
        verifying(true);
        const int64_t n = read(part, sum);
        if (n != have)
            return error = "cannot read the unfinished file", false;
        counted += n;
    }
    verifying(false);

    if (have < size || file_size(part) < 0)
    {
        FILE *out = nullptr;
        std::string why;
        HttpRequest r;
        r.url = url;
        r.from = have;
        r.head = [&](int code, const std::string &range) {
            const bool append = have > 0 && code == 206 && (range.empty() || range.rfind("bytes " + std::to_string(have) + "-", 0) == 0);
            if (code == 416 || (code == 206 && have > 0 && !append))
            {
                DeleteFileA(part.c_str());  // fail separuh tak sepadan dengan fail hosting: mula semula
                return why = "HTTP " + std::to_string(code) + ", starting the file again", false;
            }
            if (code != 200 && code != 206)
                return why = "HTTP " + std::to_string(code), false;
            if (!append && have > 0)  // server abaikan Range: badan ialah fail penuh
            {
                moved(-counted);
                counted = have = 0;
                sum.reset();
            }
            out = fopen(part.c_str(), append ? "ab" : "wb");
            return out ? true : (why = "cannot write the file", false);
        };
        r.body = [&](const char *data, size_t n) {
            if (stopped())
                return why = "stopped", false;
            if ((have += (int64_t)n) > size)
                return why = "larger than the list says", false;
            if (fwrite(data, 1, n, out) != n)
                return why = "the disk is full or cannot be written", false;
            sum.add(data, n);
            counted += (int64_t)n;
            moved((int64_t)n);
            return true;
        };
        const bool received = http_get(r, error);
        if (out && fclose(out) != 0 && why.empty())
            why = "the disk is full or cannot be written";
        if (!why.empty())
            error = why;
        if (!received || !why.empty())
            return false;
    }
    if (file_size(part) != size)
        return error = "wrong size", false;
    if (!hash.empty() && sum.hex() != hash)
    {
        DeleteFileA(part.c_str());
        return error = kind == Hash::Md5 ? "MD5 mismatch" : "SHA-256 mismatch", false;
    }
    if (rename(part.c_str(), target.c_str()) != 0)
        return error = "cannot replace the old file (is the game running?)", false;
    return true;
}
}  // namespace mcpc
