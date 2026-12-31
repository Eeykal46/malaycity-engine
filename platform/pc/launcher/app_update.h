// C++17, platform/pc/launcher/app_update.h, Windows (PC). Kemas kini app sendiri (malaycity.exe, DLL, assets) dari hosting:
//  - version.json (dibuat oleh platform/pc/hosting.py) = nombor build terbaru, build paling rendah yang masih boleh main, dan senarai fail
//    {path, size, sha256} untuk x64 dan x86. Fail duduk dalam <folder>/<x64|x86>/ sebelah version.json
//  - hanya fail yang berbeza dimuat turun, ke update.tmp/ dalam folder app. Selagi semuanya belum sampai dan disahkan, app tak disentuh
//  - Windows tak benarkan fail yang sedang dipakai ditimpa, tapi benarkan namanya ditukar: yang lama jadi <fail>.old, yang baru ambil
//    tempatnya. Gagal di tengah = semuanya dikembalikan
//  - program dibuka semula oleh pemanggil; clean() membuang .old pada permulaan tu
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mcpc
{
class AppUpdate
{
public:
    enum class State
    {
        Current,
        Available,
        Required,  // build ni dah terlalu lama untuk server
        Unknown    // hosting tak menjawab, atau belum ada version.json
    };
    // Alamat version.json bagi senarai fail game ni: folder pc_app sebelah foldernya (https://.../mobile/manifest.php -> https://.../pc_app/...)
    static std::string address(const std::string &manifest);
    // app = folder malaycity.exe, dengan '/' di hujung. build = nombor build program ni; 0 (dibina sendiri) = tak pernah dikemas kini
    AppUpdate(std::string app, std::string version_url, int build);

    State check();
    int newest() const { return newest_; }
    size_t files() const { return changed_.size(); }
    int64_t bytes() const;

    // Selepas check(). true = buka semula program sekarang
    bool run(std::string &error);

    static void clean(const std::string &app);

private:
    struct File
    {
        std::string path, url, sha256;
        int64_t size = 0;
    };
    bool exchange(std::string &error);

    const std::string app_, room_, url_;
    const int build_;
    int newest_ = 0;
    std::vector<File> changed_;
};
}  // namespace mcpc
