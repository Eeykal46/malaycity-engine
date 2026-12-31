// C++17, platform/pc/launcher/launcher_settings.cpp, Windows (PC). Lihat launcher_settings.h.
#include "launcher_settings.h"

#include "mc_system.h"

#include <cstdio>
#include <cstring>

namespace mcpc
{
namespace
{
const char *const Section = "launcher";
}

bool WindowSize::parse(const std::string &text, WindowSize &out)
{
    WindowSize size;
    char rest;
    if (sscanf(text.c_str(), "%dx%d%c", &size.width, &size.height, &rest) != 2 || size.width < 0 || size.height < 0 || size.width > 16384 ||
        size.height > 16384)
        return false;
    out = size;
    return true;
}

bool Settings::valid_name(const std::string &name)
{
    if (name.size() < 3 || name.size() > 20)
        return false;
    for (const char c : name)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || strchr("_[]().$@=", c)))
            return false;
    return true;
}

Settings::Settings(const std::string &path) : path_(path)
{
    std::string text;
    first_time_ = !read_text(path, text) || text.empty();
    ini_ = IniFile::parse(text);
    name = ini_.get(Section, "name", "");
    address = ini_.get(Section, "address", "");
    data = ini_.get(Section, "data", "");
    device = ini_.get(Section, "device", "");
    microphone = ini_.get(Section, "microphone", "");
    samp = ini_.get(Section, "samp", "1") != "0";
    developer = ini_.get(Section, "developer", "0") == "1";
    WindowSize size;
    const bool given = WindowSize::parse(ini_.get(Section, "window", ""), size) && size.width >= 320 && size.height >= 240;
    if (given)
        window = size;
    full_screen = ini_.get(Section, "fullscreen", given ? "0" : "1") != "0";
}

bool Settings::save()
{
    const auto put = [this](const char *key, const std::string &value, bool always = true) {
        if (always || !value.empty())
            ini_.put(Section, key, value);
        else
            ini_.remove(Section, key);
    };
    put("name", name);
    put("samp", samp ? "1" : "0");
    put("address", address);
    put("fullscreen", full_screen ? "1" : "0");
    put("window", window.text());
    put("data", data, false);
    put("developer", developer ? "1" : "", false);
    put("device", device, false);
    put("microphone", microphone, false);
    const bool good = write_text(path_, ini_.write());
    if (!good)
        mc_log("settings: malaycity.ini could not be saved");
    first_time_ = first_time_ && !good;
    return good;
}
}  // namespace mcpc
