// C++17, tools/files_check/files_check.cpp, Linux (sistem fail beza huruf besar / kecil, macam iPhone).
// Ujian platform/shared/files/mc_files.cpp: fail data dijumpai walaupun huruf folder di hosting lain ("samp/" lawan "SAMP/"), fail
// kembar (beza huruf sahaja) = yang terbaru, fail baru cipta foldernya, laluan pelik ditolak. Dijalankan oleh
// tools/net_test/offline_checks.sh. Keluar 1 kalau ada yang gagal.
#include "mc_files.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <utime.h>

#include <string>
#include <vector>

static std::vector<std::string> Lines;
static int Failed;

extern "C" void mc_log(const char *fmt, ...)
{
    char line[2048];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    Lines.push_back(line);
}

extern "C" void *mc_samp_platform_load_asset(const char *, size_t *)
{
    return nullptr;
}

static void check(bool ok, const char *what)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    Failed += !ok;
}

static std::string Root;

static void put(const std::string &relative, const std::string &text, long changed)
{
    const std::string path = Root + relative;
    for (size_t i = Root.size(); i < path.size(); i++)
        if (path[i] == '/')
            mkdir(path.substr(0, i).c_str(), 0755);
    FILE *f = fopen(path.c_str(), "wb");
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
    const utimbuf times = {changed, changed};
    utime(path.c_str(), &times);
}

static std::string text_of(const char *path)
{
    FILE *f = path ? fopen(path, "rb") : nullptr;
    if (!f)
        return "(none)";
    char text[64];
    const size_t n = fread(text, 1, sizeof(text), f);
    fclose(f);
    return std::string(text, n);
}

static std::string data_path(const char *relative)
{
    char path[1024];
    return mc_samp_platform_data_path(relative, path, sizeof(path)) ? path : "";
}

static bool folder(const char *relative)
{
    struct stat info;
    return stat((Root + relative).c_str(), &info) == 0 && S_ISDIR(info.st_mode);
}

int main()
{
    char name[] = "/tmp/mc_files_check_XXXXXX";
    Root = std::string(mkdtemp(name)) + "/";

    // 1. pasang baru: hosting ada "samp/" sahaja
    put("samp/fonts/gtaweap3.ttf", "weapon font", 1000);
    put("samp/SAMP.ide", "models", 1000);
    put("texdb/GTA3.IMG", "archive", 1000);
    mc_files_index("", Root.c_str());
    check(text_of(mc_files_data("SAMP\\samp.IDE")) == "models", "the game finds samp/SAMP.ide as SAMP\\samp.IDE");
    check(text_of(mc_files_data("TEXDB\\GTA3.IMG")) == "archive", "the game finds texdb/GTA3.IMG");
    check(text_of(data_path("SAMP/fonts/gtaweap3.ttf").c_str()) == "weapon font", "the kill feed font of samp/fonts/ is found as SAMP/fonts/");
    check(!folder("SAMP"), "looking for a file that exists creates no second folder");
    check(data_path("SAMP/fonts/webdings.ttf") == Root + "SAMP/fonts/webdings.ttf" && text_of(data_path("SAMP/fonts/webdings.ttf").c_str()) == "(none)",
          "a font nobody uploaded is not found");

    // 2. fail yang app tulis
    const std::string written = data_path("SAMP/chatlog.txt");
    FILE *f = fopen(written.c_str(), "w");
    check(f != nullptr, "a new file can be written, its folder is made");
    if (f)
        fclose(f);
    check(data_path("SAMP/../../etc/passwd").empty() && data_path("..").empty(), "a path with .. is refused");
    char tiny[8];
    check(!mc_samp_platform_data_path("SAMP/fonts/gtaweap3.ttf", tiny, sizeof(tiny)), "a buffer that is too small is refused");
    mc_files_clear();

    // 3. iPhone yang dah ada data lama: "SAMP/" lama + "samp/" baru
    put("SAMP/SAMP.ide", "old models", 500);
    put("SAMP/fonts/impact.ttf", "impact", 500);
    put("SAMP/sa-mp.cfg", "settings", 2000);
    mc_files_index("", Root.c_str());
    check(text_of(mc_files_data("samp/samp.ide")) == "models", "of two files that differ only in letter case, the newer one is used");
    check(text_of(data_path("SAMP/fonts/impact.ttf").c_str()) == "impact", "a file that only the old folder has is still found");
    check(data_path("SAMP/sa-mp.cfg") == Root + "SAMP/sa-mp.cfg", "the player's settings stay in their own file");
    put("SAMP/SAMP.ide", "newer models", 3000);
    mc_files_clear();
    mc_files_index("", Root.c_str());
    check(text_of(mc_files_data("samp/samp.ide")) == "newer models", "also when the newer one is in the other folder");
    Lines.clear();
    mc_files_report((Root + "files.txt").c_str());
    bool told = false;
    for (const std::string &line : Lines)
        told = told || (line.find("same: samp/samp.ide | used ") != std::string::npos && line.find("ignored " + Root + "samp/SAMP.ide") != std::string::npos);
    check(told, "the log names the file that is ignored");
    mc_files_clear();
    check(!mc_files_data("samp/samp.ide"), "nothing is found after the list is cleared");

    const std::string remove = "rm -r '" + Root + "'";  // folder sementara mkdtemp sahaja
    if (Root.compare(0, 20, "/tmp/mc_files_check_") == 0 && system(remove.c_str()) != 0)
        printf("temporary folder left: %s\n", Root.c_str());
    printf(Failed ? "%d checks failed\n" : "PASS files_check (0 failed)\n", Failed);
    return Failed != 0;
}
