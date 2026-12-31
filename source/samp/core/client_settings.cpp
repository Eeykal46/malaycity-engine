// C++, source/samp/core/client_settings.cpp, semua platform (tiada kod GTA)
#include "client_settings.h"

#include "config_file.h"
#include "mc_samp.h"

#include <cstdio>
#include <cstring>

namespace mcsamp
{
namespace
{
constexpr char FileName[] = "SAMP/sa-mp.cfg";
ConfigFile File;

struct Key
{
    const char *name;
    int low, high;
    int (*get)(const ClientSettings &);
    void (*set)(ClientSettings &, int);
};
const Key Keys[] = {
    {"fpslimit", MinFps, MaxFps, [](const ClientSettings &s) { return s.fps_limit; }, [](ClientSettings &s, int v) { s.fps_limit = v; }},
    {"pagesize", MinPage, MaxPage, [](const ClientSettings &s) { return s.page_size; }, [](ClientSettings &s, int v) { s.page_size = v; }},
    {"timestamp", 0, 1, [](const ClientSettings &s) { return (int)s.timestamp; }, [](ClientSettings &s, int v) { s.timestamp = v != 0; }},
    {"fontsize", -3, 5, [](const ClientSettings &s) { return s.font_size; }, [](ClientSettings &s, int v) { s.font_size = v; }},
    {"nonametagstatus", 0, 1, [](const ClientSettings &s) { return (int)!s.nametag_status; },
     [](ClientSettings &s, int v) { s.nametag_status = v == 0; }},
    {"audiomsgoff", 0, 1, [](const ClientSettings &s) { return (int)!s.audio_messages; },
     [](ClientSettings &s, int v) { s.audio_messages = v == 0; }},
    {"disableheadmove", 0, 1, [](const ClientSettings &s) { return (int)!s.head_move; }, [](ClientSettings &s, int v) { s.head_move = v == 0; }},
    {"voicechat", 0, 1, [](const ClientSettings &s) { return (int)s.voice_chat; }, [](ClientSettings &s, int v) { s.voice_chat = v != 0; }},
    {"voicevolume", 0, 100, [](const ClientSettings &s) { return s.voices_volume; }, [](ClientSettings &s, int v) { s.voices_volume = v; }},
    {"micvolume", 0, 200, [](const ClientSettings &s) { return s.microphone_volume; }, [](ClientSettings &s, int v) { s.microphone_volume = v; }},
};

const Key *key_of(const char *name)
{
    for (const Key &k : Keys)
        if (strcmp(k.name, name) == 0)
            return &k;
    return nullptr;
}

void store()
{
    char path[1024];
    if (!mc_samp_platform_data_path(FileName, path, sizeof(path)) || !File.save(path))
        mc_samp_log("sa-mp.cfg: cannot be written, the settings are lost when the app closes");
}

// Nama fon masuk CSS mcui: huruf, nombor, ruang, "-" dan "_" sahaja
std::string safe_face(const std::string &face)
{
    std::string out;
    for (char c : face)
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_')
            out += c;
    return out.size() <= 31 ? out : std::string();  // LOGFONT PC: 31 aksara
}
}  // namespace

ClientSettings &client_settings()
{
    static ClientSettings settings;
    return settings;
}

void client_settings_load()
{
    ClientSettings &s = client_settings();
    s = ClientSettings();
    char path[1024];
    if (!mc_samp_platform_data_path(FileName, path, sizeof(path)))
    {
        mc_samp_log("sa-mp.cfg: no data folder, default settings");
        return;
    }
    const bool found = File.load(path);
    for (const Key &k : Keys)
    {
        const int v = File.number(k.name, k.get(s));
        if (k.low == 0 && k.high == 1)
            k.set(s, v != 0);
        else if (v >= k.low && v <= k.high)
            k.set(s, v);
        else
            mc_samp_log("sa-mp.cfg: %s=%d is outside %d to %d, %d is used", k.name, v, k.low, k.high, k.get(s));
    }
    s.font_normal = File.number("fontweight", 0) == 1;
    s.font_face = safe_face(File.string("fontface"));
    if (File.number("fpslimit", 0) == 0)  // PC: tiada atau 0 = nilai lalai ditulis
    {
        File.set("fpslimit", s.fps_limit);
        store();
    }
    mc_samp_log("sa-mp.cfg %s: fpslimit %d, pagesize %d, fontsize %d, timestamp %d, idle icon %d, audio messages %d, head move %d%s%s",
                found ? "read" : "created", s.fps_limit, s.page_size, s.font_size, s.timestamp, s.nametag_status, s.audio_messages,
                s.head_move, s.font_face.empty() ? "" : ", fontface ", s.font_face.c_str());
}

bool client_setting_change(const char *name, int value)
{
    const Key *k = key_of(name);
    if (!k || value < k->low || value > k->high)
        return false;
    k->set(client_settings(), value);
    File.set(name, value);
    store();
    mc_samp_log("setting %s=%d", name, value);
    client_settings_send_ui();
    return true;
}

void client_settings_send_ui()
{
    const ClientSettings &s = client_settings();
    char json[320];
    snprintf(json, sizeof(json), "{\"ts\":%d,\"fs\":%d,\"ps\":%d,\"fw\":%d,\"ff\":\"%s\"}", s.timestamp ? 1 : 0, s.font_size, s.page_size,
             s.font_normal ? 400 : 700, s.font_face.c_str());
    mc_ui_send("chat_opts", json);
}
}  // namespace mcsamp

// ---------------------------------------------------------------- launcher (sebelum game mula)

extern "C" int mc_samp_config_get(const char *path, const char *key, int missing)
{
    mcsamp::ConfigFile file;
    if (!path || !key || !file.load(path))
        return missing;
    return file.number(key, missing);
}

extern "C" int mc_samp_config_set(const char *path, const char *key, int value)
{
    const mcsamp::Key *k = key ? mcsamp::key_of(key) : nullptr;
    if (!path || !k || value < k->low || value > k->high)
        return 0;
    mcsamp::ConfigFile file;
    file.load(path);
    file.set(key, value);
    return file.save(path) ? 1 : 0;
}
