// C++, source/samp/core/hotkeys.cpp, semua platform
#include "hotkeys.h"

#include "extension.h"
#include "game.h"
#include "local_player.h"
#include "mc_samp.h"
#include "net_stats.h"
#include "object_edit.h"
#include "voice.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace mcsamp
{
namespace
{
// Kekunci dan tetikus PC datang dari thread tetingkap, sedangkan SA-MP jalan dalam thread game: ia beratur di sini sampai frame berikutnya
struct Input
{
    enum Kind
    {
        Hotkey,
        VoiceKey,
        Pointer,
        Keyboard
    } kind;
    std::string name;
    int code;
    bool down;
    float x, y;
    ExtensionKey key;
};
constexpr size_t MostInputs = 1024;  // GTA yang sedang memuat tak menjalankan frame
std::mutex InputLock;
std::vector<Input> Inputs;

void later(Input input)
{
    const std::lock_guard<std::mutex> hold(InputLock);
    if (Inputs.size() < MostInputs)
        Inputs.push_back(std::move(input));
}

constexpr uint32_t StepEvery = 250;  // ms: anak panah yang ditahan menukar kelas (R5)

enum Chat  // susunan F7 R5: biasa, tanpa garis tepi, tersembunyi (HUD GTA pun hilang), biasa ...
{
    ChatHidden,
    ChatPlain,
    ChatNormal
};
int ChatMode = ChatNormal;
bool KillFeed = true, Clean, PlayerList, Statistics;

struct ClassKey
{
    bool held;
    bool waiting;  // tekan yang belum dikira; kekal walaupun kekuncinya sudah dilepaskan dalam frame yang sama
    SpawnButton button;
};
ClassKey Keys[] = {{false, false, SpawnButton::Spawn}, {false, false, SpawnButton::Prev}, {false, false, SpawnButton::Next}};
ClassKey &Spawn = Keys[0], &Left = Keys[1], &Right = Keys[2];
uint32_t StepTime;

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void send_number(const char *event, int value)
{
    char json[12];
    snprintf(json, sizeof(json), "%d", value);
    mc_ui_send(event, json);
}

void show()
{
    game::hud_off(ChatMode == ChatHidden || Clean || PlayerList || Statistics);
}

void next_chat_mode()
{
    ChatMode = ChatMode == ChatHidden ? ChatNormal : ChatMode - 1;
    send_number("chat_mode", ChatMode);
    show();
    mc_samp_log("F7: chat %s", ChatMode == ChatNormal ? "normal" : ChatMode == ChatPlain ? "without outline" : "and GTA HUD hidden");
}

void toggle_kill_feed()
{
    KillFeed = !KillFeed;
    send_number("kf_on", KillFeed);
    mc_samp_log("F9: kill feed %s", KillFeed ? "on" : "off");
}

void clean_screen(bool on)
{
    if (on == Clean)
        return;
    Clean = on;
    send_number("clean", Clean);
    show();
}

bool class_key(const char *name)
{
    return !strcmp(name, "left") || !strcmp(name, "right") || !strcmp(name, "shift");
}

void hotkey(const char *name, bool down)
{
    if (class_key(name))
    {
        ClassKey &k = *name == 'l' ? Left : *name == 'r' ? Right : Spawn;
        k.waiting = k.waiting || (down && !k.held);
        k.held = down;
    }
    else if (!strcmp(name, "f10"))
        clean_screen(down);
    else if (!strcmp(name, "f5"))
    {
        Statistics = down;
        net_stats_show(down);
        show();
    }
    else if (!strcmp(name, "graph"))
        net_stats_keep_ping(down);
    else if (!strcmp(name, "list"))
    {
        PlayerList = down;
        show();
    }
    else if (!down)
        return;
    else if (!strcmp(name, "f4"))
        local_player_change_class();
    else if (!strcmp(name, "f7"))
        next_chat_mode();
    else if (!strcmp(name, "f9"))
        toggle_kill_feed();
}
}  // namespace

void hotkey_ui(const char *args, const std::string &name)
{
    hotkey(name.c_str(), args && strstr(args, ",1"));
}

void hotkeys_process()
{
    std::vector<Input> inputs;
    {
        const std::lock_guard<std::mutex> hold(InputLock);
        inputs.swap(Inputs);
    }
    for (const Input &i : inputs)
    {
        if (i.kind == Input::Hotkey)
            hotkey(i.name.c_str(), i.down);
        else if (i.kind == Input::VoiceKey)
            voice_keyboard_key((uint8_t)i.code, i.down);
        else if (i.kind == Input::Keyboard)
            extension_key(i.key);
        else
            object_edit_pointer(i.x, i.y, i.down);
    }

    if (!local_player_class_keys())
    {
        for (ClassKey &k : Keys)
            k.waiting = k.waiting && k.held;  // yang masih ditahan dikira bila masanya sampai
        return;
    }
    const uint32_t now = now_ms();
    for (ClassKey &k : Keys)
    {
        // Ketukan dikira terus (jawapan server belum sampai: disimpan); anak panah yang ditahan menunggu jawapan setiap kelas
        const bool again = k.held && !Spawn.held && Left.held != Right.held && now - StepTime > StepEvery && local_player_class_answered();
        if (!k.waiting && !again)
            continue;
        k.waiting = false;
        StepTime = now;
        local_player_button(k.button);
    }
}

void hotkeys_resend_ui()
{
    if (PlayerList)  // halaman baru: senarainya tertutup
        hotkey("list", false);
    if (ChatMode != ChatNormal)
        send_number("chat_mode", ChatMode);
    if (!KillFeed)
        send_number("kf_on", KillFeed);
    if (Clean)
        send_number("clean", Clean);
}
}  // namespace mcsamp

extern "C" int mc_samp_key(const char *name, int down)
{
    if (!mc_samp_active())
        return 0;
    mcsamp::later({mcsamp::Input::Hotkey, name, 0, down != 0, 0, 0, {}});
    return down && mcsamp::class_key(name) && mcsamp::local_player_class_screen();
}

extern "C" void mc_samp_pointer(float x, float y, int held)
{
    if (mc_samp_active())
        mcsamp::later({mcsamp::Input::Pointer, {}, 0, held != 0, x, y, {}});
}

extern "C" void mc_samp_keyboard(int scancode, int symbol, int held, int down, int repeat)
{
    if (mc_samp_active())
        mcsamp::later({mcsamp::Input::Keyboard, {}, 0, false, 0, 0, {(uint16_t)scancode, (uint32_t)symbol, (uint8_t)held, down != 0, repeat != 0}});
}

extern "C" void mc_samp_voice_key(int code, int down)
{
    if (mc_samp_active() && code > 0 && code < 256)
        mcsamp::later({mcsamp::Input::VoiceKey, {}, code, down != 0, 0, 0, {}});
}
