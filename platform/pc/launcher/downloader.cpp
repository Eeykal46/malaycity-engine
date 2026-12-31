// C++17, platform/pc/launcher/downloader.cpp, Windows (PC). Lihat downloader.h.
#include "downloader.h"

#include "file_fetch.h"
#include "https.h"
#include "ini_file.h"
#include "json.h"
#include "mc_system.h"

#include <windows.h>

#include <algorithm>
#include <set>
#include <thread>

namespace mcpc
{
namespace
{
constexpr int Parallel = 3;
constexpr int64_t SpaceMargin = 64ll * 1024 * 1024;  // ruang lebihan wajib selepas muat turun
const char *const IndexFile = ".mc_index.json";
const char *const ManifestFile = ".mc_manifest.json";
const char *const Gpu = "dxt";

std::string lower(std::string s)
{
    for (char &c : s)
        if (c >= 'A' && c <= 'Z')
            c += 32;
    return s;
}

bool starts(const std::string &s, const char *with)
{
    return s.rfind(with, 0) == 0;
}

bool has(const std::string &s, const char *part)
{
    return s.find(part) != std::string::npos;
}

bool ends(const std::string &s, const char *with)
{
    const size_t n = strlen(with);
    return s.size() >= n && !s.compare(s.size() - n, n, with);
}

// Alamat baseUrl manifest (relatif kepada manifest, atau penuh)
std::string resolve(const std::string &manifest, const std::string &base)
{
    if (has(base, "://"))
        return base;
    const size_t host = manifest.find('/', manifest.find("://") + 3);
    if (starts(base, "/"))
        return manifest.substr(0, host) + base;
    return manifest.substr(0, manifest.rfind('/') + 1) + base;
}

double seconds()
{
    return (double)GetTickCount64() / 1000.0;
}
}  // namespace

// ---- peraturan fail (GameFile.java, MCManifest.swift)

bool GameFile::safe_path(const std::string &p)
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
    return !ends(p, PartExt) && !starts(p, ".mc_");
}

bool GameFile::never_opened(const std::string &path)
{
    const std::string p = lower(path);
    if (!starts(p, "texdb/"))
        return false;
    if (has(p, ".unc.") || has(p, ".360.") || has(p, ".ps3.") || starts(p, "texdb/playerhi/"))
        return true;
    return (starts(p, "texdb/menu/") || starts(p, "texdb/player/")) && (has(p, ".dxt.") || has(p, ".etc."));
}

bool GameFile::wanted(const std::string &path, const std::string &declared, const std::string &gpu)
{
    if (never_opened(path))
        return false;
    const std::string p = lower(path);
    const std::string type = !declared.empty()   ? lower(declared)
                             : has(p, ".dxt.")   ? "dxt"
                             : has(p, ".etc.")   ? "etc"
                             : has(p, ".pvr.")   ? "pvr"
                                                 : "";
    if (type.empty() || gpu.empty() || type == gpu)
        return true;
    return type == "pvr" && (starts(p, "texdb/menu/") || starts(p, "texdb/player/"));
}

// ---- indeks

Downloader::Downloader(std::string root, std::string manifest_url, std::string fallback_url)
    : root_(std::move(root)), url_(std::move(manifest_url)), fallback_(std::move(fallback_url))
{
    load_index();
}

void Downloader::load_index()
{
    std::string text;
    Json o;
    if (!read_text(root_ + IndexFile, text))
        return;
    if (!Json::parse(text, o))
    {
        mc_log("download: index damaged, built again");
        return;
    }
    for (const auto &[path, key] : o.members())
        index_[path] = key.text();
}

void Downloader::save_index()
{
    std::string text = "{";
    {
        std::lock_guard<std::mutex> k(index_lock_);
        for (const auto &[path, key] : index_)
            text += (text.size() > 1 ? ",\n" : "\n") + Json::quote(path) + ":" + Json::quote(key);
    }
    std::lock_guard<std::mutex> k(save_lock_);
    if (!write_text(root_ + IndexFile, text + "\n}\n"))
        mc_log("download: saving the index failed");
}

bool Downloader::good(const GameFile &f)
{
    const int64_t size = file_size(full(f.path));
    if (size < 0)
        return false;
    if (f.keep)
        return true;
    std::lock_guard<std::mutex> k(index_lock_);
    const auto it = index_.find(f.path);
    return size == f.size && it != index_.end() && it->second == f.key();
}

std::vector<GameFile> Downloader::missing()
{
    std::vector<GameFile> out;
    for (const GameFile &f : files_)
        if (dev_active_ ? file_size(full(f.path)) < 0 : !good(f))
            out.push_back(f);
    return out;
}

int64_t Downloader::missing_bytes() const
{
    int64_t total = 0;
    for (const GameFile &f : need_)
        total += f.size;
    return total;
}

// Buang tekstur yang PC tak perlukan (folder data disalin dari telefon): ikut nama fail, dari senarai hosting dan indeks sahaja
void Downloader::tidy(const Json &manifest)
{
    std::set<std::string> spare;
    for (const Json &f : manifest["files"].items())
        if (!GameFile::wanted(f["path"].text(), f["gpu"].text(), Gpu))
            spare.insert(f["path"].text());
    for (const auto &entry : index_)
        if (!GameFile::wanted(entry.first, "", Gpu))
            spare.insert(entry.first);
    int count = 0;
    double bytes = 0;
    bool changed = false;
    for (const std::string &path : spare)
    {
        if (!GameFile::safe_path(path) || !starts(lower(path), "texdb/"))
            continue;
        changed = index_.erase(path) || changed;
        for (const std::string &name : {full(path), full(path) + PartExt})
        {
            const int64_t size = file_size(name);
            if (size < 0 || !DeleteFileA(name.c_str()))
                continue;
            ++count;
            bytes += (double)size;
        }
    }
    if (changed)
        save_index();
    if (count)
        mc_log("download: removed %d texture files a PC does not use, %.1f MB", count, bytes / 1048576.0);
}

// ---- mod pembangun

static std::string clean_id(const std::string &id)
{
    std::string out;
    for (const char c : lower(id))
        if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))
            out += c;
    return out;
}

void Downloader::developer(const std::string &id, bool wanted)
{
    dev_id_ = clean_id(id);
    dev_wanted_ = wanted;
}

// ---- manifest

bool Downloader::read_manifest(const Json &m, const std::string &base, std::string &error)
{
    std::vector<GameFile> files;
    for (const Json &f : m["files"].items())
    {
        GameFile g;
        g.path = f["path"].text();
        if (!GameFile::safe_path(g.path))
        {
            mc_log("download: path refused: %s", g.path.c_str());
            continue;
        }
        if (!GameFile::wanted(g.path, f["gpu"].text(), Gpu))
            continue;
        g.size = f["size"].number(-1);
        g.md5 = lower(f["md5"].text());
        g.keep = f["keep"].flag();
        g.url = base + web_path(g.path);
        if (g.size < 0)
            return error = "the file list is damaged", false;
        files.push_back(g);
    }
    if (files.empty())
        return error = "the file list is empty", false;
    files_ = std::move(files);
    dev_devices_.clear();
    for (const Json &id : m["devDevices"].items())
        dev_devices_.push_back(clean_id(id.text()));
    dev_allowed_ = dev_id_.size() >= 8 && std::find(dev_devices_.begin(), dev_devices_.end(), dev_id_) != dev_devices_.end();
    dev_active_ = dev_wanted_ && dev_allowed_;
    if (dev_active_)
        mc_log("download: DEVELOPER MODE - changed files are kept");
    return true;
}

// Untuk dibuka tanpa internet: fail PC sahaja, tanpa bahagian server
void Downloader::save_manifest(const std::string &base) const
{
    std::string text = "{\"baseUrl\":" + Json::quote(base) + ",\n\"devDevices\":[";
    for (size_t i = 0; i < dev_devices_.size(); ++i)
        text += (i ? "," : "") + Json::quote(dev_devices_[i]);
    text += "],\n\"files\":[";
    for (const GameFile &f : files_)
        text += (&f == files_.data() ? "\n" : ",\n") + ("{\"path\":" + Json::quote(f.path)) + ",\"size\":" + std::to_string(f.size) +
                ",\"md5\":" + Json::quote(f.md5) + (f.keep ? ",\"keep\":true}" : "}");
    if (!write_text(root_ + ManifestFile, text + "\n]}\n"))
        mc_log("download: saving the file list failed");
}

GameServer Downloader::server() const
{
    const std::lock_guard<std::mutex> k(server_lock_);
    return server_;
}

CheckResult Downloader::check()
{
    CheckResult r;
    std::string text, source;
    Json m;
    for (const std::string &url : {url_, fallback_})
    {
        if (url.empty())
            continue;
        std::string error;
        const bool answered = http_text(url, text, error);
        if (answered && Json::parse(text, m) && m["files"].type() == Json::Array)
        {
            source = url;
            break;
        }
        const bool refused = !answered && starts(error, "HTTP ");
        if (answered)
            error = "the answer is not the file list";
        mc_log("download: %s failed: %s", url.substr(url.rfind('/') + 1).c_str(), error.c_str());
        if (r.reason.empty())
        {
            r.reason = error;
            r.status = refused ? CheckResult::Error : CheckResult::Offline;
        }
    }

    std::string base, error;
    if (!source.empty())
    {
        base = resolve(source, m["baseUrl"].text("files/"));
        if (!read_manifest(m, base, r.reason))
            return r.status = CheckResult::Error, r;
        const Json &s = m["server"];
        {
            const std::lock_guard<std::mutex> k(server_lock_);
            server_ = {s["name"].text("MALAYCITY"), s["host"].text(), s["password"].text(), s["version"].text(), (int)s["port"].number(7777)};
        }
        save_manifest(base);
        if (!dev_active_)
            tidy(m);
    }
    else if (!read_text(root_ + ManifestFile, text) || !Json::parse(text, m) || !read_manifest(m, m["baseUrl"].text(), error))
        return r;

    need_ = missing();
    {
        const std::lock_guard<std::mutex> k(index_lock_);
        updating_ = !index_.empty();
    }
    mc_log("download: %u files for a PC, %u missing (%.1f MB)%s", (unsigned)files_.size(), (unsigned)need_.size(),
           (double)missing_bytes() / 1048576.0, source.empty() ? ", list from last time" : "");
    if (source.empty())
        r.can_play = need_.empty();
    else
        r.status = need_.empty() ? CheckResult::Complete : CheckResult::Need;
    return r;
}

bool Downloader::enough_space(int64_t &needed, int64_t &available) const
{
    needed = SpaceMargin;
    for (const GameFile &f : need_)  // hanya bait yang belum ada: fail yang saiznya betul mungkin cuma perlu disahkan
    {
        if (file_size(full(f.path)) == f.size)
            continue;
        const int64_t have = file_size(full(f.path) + PartExt);
        needed += f.size - (have > 0 && have < f.size ? have : 0);
    }
    make_folders(root_);
    ULARGE_INTEGER free;
    available = GetDiskFreeSpaceExA(root_.c_str(), &free, nullptr, nullptr) ? (int64_t)free.QuadPart : needed;
    return needed <= available;
}

// ---- muat turun

struct Downloader::Shared
{
    std::atomic<int64_t> done{0};
    std::atomic<size_t> next{0};
    std::atomic<int> saved{0};
    std::mutex lock;
    std::string file, failure;
    bool verifying = false;

    void now(const std::string &path, bool verify)
    {
        std::lock_guard<std::mutex> k(lock);
        file = path;
        verifying = verify;
    }
};

bool Downloader::run(bool verify_all, const std::function<void(const Progress &)> &report, std::string &error)
{
    error.clear();
    cancelled_ = false;
    if (verify_all)
    {
        {
            std::lock_guard<std::mutex> k(index_lock_);
            index_.clear();
        }
        save_index();
        need_.clear();
        for (const GameFile &f : files_)
            if (!f.keep || file_size(full(f.path)) < 0)
                need_.push_back(f);
    }
    if (need_.empty())
        return true;

    Shared s;
    const int64_t total = missing_bytes();
    mc_log("download started: %u files, %.1f MB, %d in parallel", (unsigned)need_.size(), (double)total / 1048576.0, Parallel);
    std::vector<std::thread> workers;
    std::atomic<int> alive{Parallel};
    for (int i = 0; i < Parallel; ++i)
        workers.emplace_back([&] {
            for (size_t n; !cancelled_ && (n = s.next++) < need_.size();)
            {
                const GameFile &f = need_[n];
                std::string why;
                if (fetch(f, s, why))
                {
                    {
                        std::lock_guard<std::mutex> k(index_lock_);
                        index_[f.path] = f.key();
                    }
                    if (++s.saved % 25 == 0)
                        save_index();
                    continue;
                }
                if (cancelled_)
                    break;
                mc_log("download failed: %s: %s", f.path.c_str(), why.c_str());
                std::lock_guard<std::mutex> k(s.lock);
                if (s.failure.empty())
                    s.failure = f.path + ": " + why;
                cancelled_ = true;  // satu fail gagal = hentikan yang lain, jangan muat turun berjam-jam sia-sia
            }
            --alive;
        });

    Progress p;
    p.total = total;
    double last = seconds(), logged = last, speed = 0;
    int64_t before = 0;
    while (alive > 0)
    {
        Sleep(300);
        const double now = seconds();
        const int64_t done = s.done;
        if (now > last)
        {
            const double current = (double)(done - before) / (now - last);
            speed = speed == 0 ? current : speed * 0.8 + current * 0.2;
        }
        last = now;
        before = done;
        {
            std::lock_guard<std::mutex> k(s.lock);
            p.file = s.file;
            p.verifying = s.verifying;
        }
        p.done = std::min(done, total);
        p.bytes_per_second = std::max(0.0, speed);
        if (report)
            report(p);
        if (now - logged > 10)
        {
            logged = now;
            mc_log("download: %.1f / %.1f MB, %.0f KB/s, %s", (double)done / 1048576.0, (double)total / 1048576.0,
                   p.bytes_per_second / 1024.0, p.file.c_str());
        }
    }
    for (std::thread &w : workers)
        w.join();
    save_index();
    mc_log("download finished: %.1f / %.1f MB%s%s", (double)s.done / 1048576.0, (double)total / 1048576.0, s.failure.empty() ? "" : ", failed: ",
           s.failure.c_str());
    if (!s.failure.empty())
        return error = s.failure, false;
    if (cancelled_)
        return error = "stopped", false;
    need_ = missing();
    if (!need_.empty())
        return error = "some files failed verification", false;
    return true;
}

bool Downloader::fetch(const GameFile &f, Shared &s, std::string &error)
{
    FileFetch one;
    one.url = f.url;
    one.target = full(f.path);
    one.hash = f.md5;
    one.size = f.size;
    one.moved = [&s](int64_t bytes) { s.done += bytes; };
    one.verifying = [&s, &f](bool yes) { s.now(f.path, yes); };
    one.stop = &cancelled_;
    return one.run(error);
}
}  // namespace mcpc
