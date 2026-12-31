// C++, source/samp/core/hotkeys.cpp, semua platform
#include "hotkeys.h"

#include "game.h"
#include "local_player.h"
#include "mc_samp.h"
#include "object_edit.h"
#include "voice.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace mcsamp
{
namespace
{
constexpr uint32_t StepEvery = 250;  // ms: anak panah yang ditahan menukar kelas (R5)

enum Chat  // susunan F7 R5: biasa, tanpa garis tepi, tersembunyi (HUD GTA pun hilang), biasa ...
{
    ChatHidden,
    ChatPlain,
    ChatNormal
};
int ChatMode = ChatNormal;
bool KillFeed = true, Clean, PlayerList;

struct ClassKey
{
    bool held;
    bool used;  // ketukan ni sudah dikira
};
ClassKey Left, Right, Spawn;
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
    game::hud_off(ChatMode == ChatHidden || Clean || PlayerList);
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

bool class_key(ClassKey &k, bool down)
{
    if (down != k.held)
        k = ClassKey{down, false};
    return down && local_player_class_screen();
}
}  // namespace

bool hotkey(const char *name, bool down)
{
    if (!strcmp(name, "left"))
        return class_key(Left, down);
    if (!strcmp(name, "right"))
        return class_key(Right, down);
    if (!strcmp(name, "shift"))
        return class_key(Spawn, down);
    if (!strcmp(name, "f10"))
        clean_screen(down);
    else if (!strcmp(name, "list"))
    {
        PlayerList = down;
        show();
    }
    else if (!down)
        return false;
    else if (!strcmp(name, "f4"))
        local_player_change_class();
    else if (!strcmp(name, "f7"))
        next_chat_mode();
    else if (!strcmp(name, "f9"))
        toggle_kill_feed();
    return false;
}

void hotkey_ui(const char *args, const std::string &name)
{
    hotkey(name.c_str(), args && strstr(args, ",1"));
}

void hotkeys_process()
{
    if (!local_player_class_keys())
        return;
    if (Spawn.held)
    {
        if (!Spawn.used)
            local_player_button(SpawnButton::Spawn);
        Spawn.used = true;
        return;
    }
    if (Left.held == Right.held)
        return;
    // Ketukan dikira terus (jawapan server belum sampai: disimpan); yang ditahan menunggu jawapan setiap kelas
    ClassKey &k = Left.held ? Left : Right;
    const uint32_t now = now_ms();
    if (k.used && (now - StepTime <= StepEvery || !local_player_class_answered()))
        return;
    k.used = true;
    StepTime = now;
    local_player_button(Left.held ? SpawnButton::Prev : SpawnButton::Next);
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
    return mc_samp_active() && mcsamp::hotkey(name, down != 0);
}

extern "C" void mc_samp_pointer(float x, float y, int held)
{
    if (mc_samp_active())
        mcsamp::object_edit_pointer(x, y, held != 0);
}

extern "C" void mc_samp_voice_key(int code, int down)
{
    if (mc_samp_active() && code > 0 && code < 256)
        mcsamp::voice_keyboard_key((uint8_t)code, down != 0);
}
