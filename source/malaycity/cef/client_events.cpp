// C++17, source/malaycity/cef/client_events.cpp, semua platform. Lihat client_events.h.
#include "client_events.h"

#include "game.h"
#include "mc_samp.h"
#include "pages.h"
#include "script.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>

namespace
{
using namespace malaycity;
using mcsamp::game::HudPart;
using Clock = std::chrono::steady_clock;

constexpr uint32_t part(HudPart p)
{
    return 1u << (unsigned)p;
}

// Nama samp-cef
const struct
{
    const char *name;
    uint32_t parts;
} HudNames[] = {
    {"ammo", part(HudPart::Ammo)},
    {"weapon", part(HudPart::Weapon)},
    {"health", part(HudPart::Health)},
    {"breath", part(HudPart::Breath)},
    {"armour", part(HudPart::Armour)},
    {"money", part(HudPart::Money)},
    {"clock", part(HudPart::Clock)},
    {"wanted", part(HudPart::Wanted)},
    {"vital_stats", part(HudPart::VitalStats)},
    {"radar", part(HudPart::Radar)},
    {"radio", part(HudPart::Radio)},
    {"crosshair", part(HudPart::Crosshair)},
    {"area_name", part(HudPart::AreaName)},
    {"interface", part(HudPart::Ammo) | part(HudPart::Weapon) | part(HudPart::Health) | part(HudPart::Breath) | part(HudPart::Armour) |
                      part(HudPart::Money) | part(HudPart::Clock) | part(HudPart::Wanted) | part(HudPart::VitalStats)},
    {"vehicle_name", 0},  // dua yang terakhir tak pernah nampak dalam SA-MP
    {"help_text", 0},
};
uint32_t Hidden;

constexpr int FastestStats = 33;  // ms: setiap satu ialah JavaScript dalam setiap halaman
bool Polling, HudShown;
int Every;
Clock::time_point LastStats;

void tell_hud_shown()
{
    HudShown = mcsamp::game::hud_shown();
    event_to_pages("game:hud:newVisibleState", HudShown ? "true" : "false");
}

void show_part(const std::string &name, bool visible)
{
    for (const auto &known : HudNames)
        if (name == known.name)
        {
            Hidden = visible ? Hidden & ~known.parts : Hidden | known.parts;
            mcsamp::game::hud_hide_parts(Hidden);
            return;
        }
    mc_samp_log("cef: no part of the HUD is called \"%.40s\"", name.c_str());
}

void send_stats()
{
    mcsamp::game::HudNumbers n;
    if (!mcsamp::game::hud_numbers(n))
        return;
    std::string values;
    for (const float f : {n.health, n.max_health, n.armour, n.breath})
        values += script_number(f) + ',';
    for (const int32_t i : {n.wanted, n.weapon, n.clip, n.ammo, n.money})
        values += std::to_string(i) + ',';
    event_to_pages("game:data:playerStats", values + script_number(n.speed * 100.0f));
}
}  // namespace

namespace malaycity
{
bool client_event(const std::string &name, const std::string &values)
{
    const bool hud = name == "game:hud:setComponentVisible";
    if (!hud && name != "game:data:pollPlayerStats")
        return false;
    const size_t space = values.find(' ');
    if (space == std::string::npos || values.find(' ', space + 1) != std::string::npos)
        return true;  // samp-cef: tepat dua hujah, selain tu diabaikan
    const std::string first = values.substr(0, space), second = values.substr(space + 1);
    if (hud)
    {
        show_part(first, second == "1");
        return true;
    }
    Polling = first == "1";
    Every = std::max(atoi(second.c_str()), FastestStats);
    tell_hud_shown();
    return true;
}

void client_events_frame()
{
    if (!Polling)
        return;
    const Clock::time_point now = Clock::now();
    if (now - LastStats >= std::chrono::milliseconds(Every))
    {
        LastStats = now;
        send_stats();
    }
    if (mcsamp::game::hud_shown() != HudShown)
        tell_hud_shown();
}

void client_events_stop()
{
    Polling = false;
    if (Hidden)
        mcsamp::game::hud_hide_parts(Hidden = 0);
}
}  // namespace malaycity
