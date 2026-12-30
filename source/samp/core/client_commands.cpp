// C++, source/samp/core/client_commands.cpp, semua platform (tiada kod GTA)
// Arahan client (client_commands.h). Balasan = teks SA-MP PC sebagai baris chat sendiri; /timestamp, /dl, /ctd dan
// /hudscalefix tiada balasan di PC juga.
#include "client_commands.h"

#include "chat.h"
#include "client_settings.h"
#include "debug_text.h"
#include "game.h"
#include "kill_feed.h"
#include "local_player.h"
#include "mc_samp.h"
#include "network.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace mcsamp
{
namespace
{
constexpr uint32_t LocalColor = 0xBEBEBEFF;  // mesej client sendiri (client lama addDebugMessage)

void reply(const char *text)
{
    chat_local(LocalColor, text);
}

int number(const char *text)
{
    const long v = strtol(text, nullptr, 10);
    return v > 1000000 ? 1000000 : v < -1000000 ? -1000000 : (int)v;
}

// /save, /rs (client lama MC_SavePos, format PC): savedpositions.txt (AddPlayerClass / AddStaticVehicle),
// rawpositions.txt / rawvehicles.txt dalam folder data SAMP/
void save_position(bool raw, const char *comment)
{
    game::Place p;
    if (!game::local_place(p))
    {
        reply("Cannot save position: player actor is unavailable.");
        return;
    }
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
    {
        reply("Cannot save position: invalid player state.");
        return;
    }
    float heading = std::isfinite(p.heading) ? p.heading : 0.0f;
    if (heading < 0.0f)
        heading += 360.0f;
    char cm[160];
    snprintf(cm, sizeof(cm), "%s", comment);
    for (char *c = cm; *c; ++c)
        if (*c == '\r' || *c == '\n')
            *c = ' ';
    const char *file = raw ? (p.vehicle ? "rawvehicles.txt" : "rawpositions.txt") : "savedpositions.txt";
    char relative[64], path[1024];
    snprintf(relative, sizeof(relative), "SAMP/%s", file);
    FILE *f = mc_samp_platform_data_path(relative, path, sizeof(path)) ? fopen(path, "a") : nullptr;
    if (!f)
    {
        char t[96];
        snprintf(t, sizeof(t), "I can't open the %s file for append.", file);
        reply(t);
        mc_samp_log("/%s: cannot open %s", raw ? "rs" : "save", relative);
        return;
    }
    int w;
    if (!raw && p.vehicle)
        w = fprintf(f, "AddStaticVehicle(%d,%.4f,%.4f,%.4f,%.4f,%d,%d); // %s\n", (int)p.model, p.x, p.y, p.z, heading,
                    (int)p.color1, (int)p.color2, cm);
    else if (!raw)
        w = fprintf(f, "AddPlayerClass(%d,%.4f,%.4f,%.4f,%.4f,0,0,0,0,0,0); // %s\n", (int)p.model, p.x, p.y, p.z,
                    heading, cm);
    else if (p.vehicle)
        w = fprintf(f, "%d,%.4f,%.4f,%.4f,%.4f,%d,%d ; %s\n", (int)p.model, p.x, p.y, p.z, heading, (int)p.color1,
                    (int)p.color2, cm);
    else
        w = fprintf(f, "%.4f,%.4f,%.4f,%.4f ; %s\n", p.x, p.y, p.z, heading, cm);
    const int closed = fclose(f);
    if (w < 0 || closed != 0)
    {
        reply(raw ? "Cannot write raw position file." : "Cannot write savedpositions.txt.");
        return;
    }
    reply(p.vehicle ? "-> InCar position saved" : "-> OnFoot position saved");
    mc_samp_log("/%s %s model %d pos %.2f %.2f %.2f heading %.1f -> %s", raw ? "rs" : "save",
                p.vehicle ? "vehicle" : "on foot", (int)p.model, p.x, p.y, p.z, heading, relative);
}

void quit(const char *)
{
    mc_samp_log("/quit: leaving the server and closing the app");
    quit_server();
    mc_samp_platform_quit();
}

void save(const char *comment)
{
    save_position(false, comment);
}

void save_raw(const char *comment)
{
    save_position(true, comment);
}

void interior(const char *)
{
    char t[48];
    snprintf(t, sizeof(t), "Current Interior: %u", (unsigned)game::interior());
    reply(t);
}

void memory(const char *)
{
    char t[48];
    snprintf(t, sizeof(t), "Memory: %u", (unsigned)game::streaming_memory());
    reply(t);
}

void head_move(const char *)
{
    const bool on = !client_settings().head_move;
    client_setting_change("disableheadmove", !on);
    reply(on ? "-> Head movements enabled" : "-> Head movements disabled");
}

void timestamp(const char *)
{
    client_setting_change("timestamp", !client_settings().timestamp);
}

void page_size(const char *args)
{
    char t[48];
    snprintf(t, sizeof(t), "pagesize [%d-%d] (lines)", MinPage, MaxPage);
    if (!client_setting_change("pagesize", number(args)))
        reply(t);
}

void fps_limit(const char *args)
{
    char t[64];
    if (client_setting_change("fpslimit", number(args)))
        snprintf(t, sizeof(t), "-> Frame Limiter: %d", client_settings().fps_limit);
    else
        snprintf(t, sizeof(t), "-> Frame Limiter: valid amounts are %d-%d", MinFps, MaxFps);
    reply(t);
}

void font_size(const char *args)
{
    if (!*args || !client_setting_change("fontsize", number(args)))
        reply("Valid fontsize: -3 to 5");
}

void nametag_status(const char *)
{
    const bool on = !client_settings().nametag_status;
    client_setting_change("nonametagstatus", !on);
    reply(on ? "NameTag Player Status: ON" : "NameTag Player Status: OFF");
}

void audio_messages(const char *)
{
    const bool on = !client_settings().audio_messages;
    client_setting_change("audiomsgoff", !on);
    reply(on ? "Audio messages: On" : "Audio messages: Off");
}

void vehicle_labels(const char *)
{
    mc_samp_log("/dl: vehicle labels %s", debug_vehicles_toggle() ? "on" : "off");
}

void target_labels(const char *)
{
    mc_samp_log("/ctd: camera target labels %s", debug_targets_toggle() ? "on" : "off");
}

void test_kill_feed(const char *)
{
    kill_feed_test();
}

void hud_scale_fix(const char *)
{
    mc_samp_log("/hudscalefix: nothing to change, the mobile HUD already fits the screen");
}

void class_after_death(const char *)
{
    local_player_change_class();
}

struct Command
{
    const char *name;
    void (*run)(const char *args);
};
const Command Commands[] = {
    {"q", quit},
    {"quit", quit},
    {"save", save},
    {"savepos", save},
    {"rs", save_raw},
    {"interior", interior},
    {"mem", memory},
    {"headmove", head_move},
    {"timestamp", timestamp},
    {"fontsize", font_size},
    {"pagesize", page_size},
    {"fpslimit", fps_limit},
    {"f4", class_after_death},
    {"nametagstatus", nametag_status},
    {"audiomsg", audio_messages},
    {"dl", vehicle_labels},
    {"ctd", target_labels},
    {"testdw", test_kill_feed},
    {"hudscalefix", hud_scale_fix},
};
}  // namespace

bool command_is(const char *s, const char *name, const char **args)
{
    const size_t n = strlen(name);
    if (s[0] != '/' || strncasecmp(s + 1, name, n) != 0)
        return false;
    const char c = s[1 + n];
    if (c != '\0' && c != ' ')
        return false;
    const char *a = s + 1 + n;
    while (*a == ' ')
        ++a;
    if (args)
        *args = a;
    return true;
}

bool client_command(const char *line)
{
    const char *args = nullptr;
    for (const Command &c : Commands)
        if (command_is(line, c.name, &args))
        {
            c.run(args);
            return true;
        }
    return false;
}
}  // namespace mcsamp
