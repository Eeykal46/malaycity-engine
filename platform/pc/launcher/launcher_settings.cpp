// C++17, platform/pc/launcher/launcher_settings.cpp, Windows (PC). Lihat launcher_settings.h.
#include "launcher_settings.h"

#include "mc_system.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace mcpc
{
namespace
{
const char *const Section = "launcher", *const KeySection = "keys";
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
    WindowSize::parse(ini_.get(Section, "picture", ""), picture);
    const auto number = [this](const char *key, int missing, int least, int most) {
        const std::string *value = ini_.get(Section, key);
        return value && !value->empty() ? std::clamp(atoi(value->c_str()), least, most) : missing;
    };
    draw_distance = number("drawdistance", draw_distance, 0, 100);
    antialiasing = number("antialiasing", antialiasing, 0, 4) & ~1;
    mouse = number("mouse", mouse, 1, 100);
    fly_with_mouse = number("flywithmouse", fly_with_mouse, 0, 1) != 0;
    steer_with_mouse = number("steerwithmouse", steer_with_mouse, 0, 1) != 0;
    Keys chosen = keys;
    for (auto &k : chosen)
        k.second = ini_.get(KeySection, k.first.c_str(), k.second.c_str());
    if (valid_keys(chosen))
        keys = chosen;
    else
        mc_log("settings: the keys in malaycity.ini are not valid, the usual ones are used");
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
    put("picture", picture.width ? picture.text() : "", false);
    put("drawdistance", std::to_string(draw_distance));
    put("antialiasing", std::to_string(antialiasing));
    put("mouse", std::to_string(mouse));
    put("flywithmouse", fly_with_mouse ? "1" : "0");
    put("steerwithmouse", steer_with_mouse ? "1" : "0");
    put("data", data, false);
    put("developer", developer ? "1" : "", false);
    put("device", device, false);
    put("microphone", microphone, false);
    for (const auto &k : usual_keys())  // yang ditukar sahaja
        if (keys.at(k.first) != k.second)
            ini_.put(KeySection, k.first.c_str(), keys.at(k.first));
        else
            ini_.remove(KeySection, k.first.c_str());
    const bool good = write_text(path_, ini_.write());
    if (!good)
        mc_log("settings: malaycity.ini could not be saved");
    first_time_ = first_time_ && !good;
    return good;
}
}  // namespace mcpc
