// C++, source/samp/core/samp_core.cpp, semua platform.
// Teras client SA-MP tanpa kod GTA: suis ON/OFF, log [SAMP], senarai fail SAMP/, baris gilir mesej UI mcui.
// Rangkaian (RakNet, RPC): network.cpp.
#include "crash_trace.h"
#include "samp_core.h"

#include "chat.h"
#include "client_settings.h"
#include "dialogs.h"
#include "extension.h"
#include "hotkeys.h"
#include "keys.h"
#include "kill_feed.h"
#include "special_action.h"
#include "local_player.h"
#include "menus.h"
#include "net_stats.h"
#include "network.h"
#include "object_edit.h"
#include "passenger_button.h"
#include "text.h"
#include "textdraws.h"
#include "voice.h"

#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>

namespace
{
std::atomic<int> Active{0};

// Keluar dari server diminta oleh thread lain (mc_samp_leave)
enum Leaving
{
    LeaveNothing,
    LeaveAsked,
    LeaveTaken,
    LeaveDone
};
std::atomic<int> Leave{LeaveNothing};
std::atomic<std::thread::id> GameThread;  // yang menjalankan frame SA-MP
std::atomic<bool> PanelOpen{false}, MenuOpen{false};
char PlayerName[32];

struct UiMessage
{
    std::string ev, args;
    std::chrono::steady_clock::time_point at = std::chrono::steady_clock::now();
};

void put_utf8(std::string &s, uint32_t c)
{
    if (c < 0x80)
        s += (char)c;
    else if (c < 0x800)
    {
        s += (char)(0xC0 | c >> 6);
        s += (char)(0x80 | (c & 0x3F));
    }
    else if (c < 0x10000)
    {
        s += (char)(0xE0 | c >> 12);
        s += (char)(0x80 | (c >> 6 & 0x3F));
        s += (char)(0x80 | (c & 0x3F));
    }
    else
    {
        s += (char)(0xF0 | c >> 18);
        s += (char)(0x80 | (c >> 12 & 0x3F));
        s += (char)(0x80 | (c >> 6 & 0x3F));
        s += (char)(0x80 | (c & 0x3F));
    }
}

unsigned hex4(const char *p)
{
    unsigned v = 0;
    for (int i = 0; i < 4; i++)
    {
        const char c = p[i];
        v = v << 4 | (unsigned)(c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 :
                                c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0);
    }
    return v;
}

// rentetan JSON pertama dalam hujah mcui (["teks"]) -> UTF-8 (\uXXXX termasuk pasangan pengganti)
std::string first_json_string(const std::string &args)
{
    std::string out;
    size_t i = args.find('"');
    if (i == std::string::npos)
        return out;
    for (++i; i < args.size() && args[i] != '"'; ++i)
    {
        if (args[i] != '\\' || i + 1 >= args.size())
        {
            out += args[i];
            continue;
        }
        const char e = args[++i];
        switch (e)
        {
        case 'n':
            out += '\n';
            break;
        case 't':
            out += '\t';
            break;
        case 'r':
        case 'b':
        case 'f':
            break;
        case 'u':
            if (i + 4 < args.size())
            {
                uint32_t c = hex4(&args[i + 1]);
                i += 4;
                if (c >= 0xD800 && c < 0xDC00 && i + 6 < args.size() && args[i + 1] == '\\' && args[i + 2] == 'u')
                {
                    const uint32_t lo = hex4(&args[i + 3]);
                    if (lo >= 0xDC00 && lo < 0xE000)
                    {
                        c = 0x10000 + ((c - 0xD800) << 10) + (lo - 0xDC00);
                        i += 6;
                    }
                }
                put_utf8(out, c);
            }
            break;
        default:
            out += e;  // \" \\ \/
        }
    }
    return out;
}
std::mutex UiLock;
std::deque<UiMessage> UiQueue;
const size_t UiQueueMax = 256;

// Fail yang client Android lama alih ke SAMP/ (hooks.cpp, NvFOpen). name_only: banding nama fail tanpa folder.
struct Redirect
{
    const char *from;
    const char *to;
    bool name_only;
};
const Redirect RedirectList[] = {
    {"mainv1.scm", "SAMP/main.scm", true},
    {"scriptv1.img", "SAMP/script.img", true},
    {"data/peds.ide", "SAMP/peds.ide", false},
    {"data/vehicles.ide", "SAMP/vehicles.ide", false},
    {"data/gta.dat", "SAMP/gta.dat", false},
    {"data/handling.cfg", "SAMP/handling.cfg", false},
    {"data/weapon.dat", "SAMP/weapon.dat", false},
};
}  // namespace

extern "C" void mc_samp_log(const char *fmt, ...)
{
    char line[512] = "[SAMP] ";
    const size_t prefix_len = strlen(line);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line + prefix_len, sizeof(line) - prefix_len, fmt, ap);
    va_end(ap);
    mcsamp::trace_log_line(line);  // pengesan crash: 12 baris terakhir
    mc_samp_platform_log(line);
}

extern "C" void mc_samp_setup(int active, const char *name)
{
    Active.store(active ? 1 : 0);
    snprintf(PlayerName, sizeof(PlayerName), "%s", name ? name : "");
    mc_samp_log("SA-MP client MALAYCITY phase %s: switch %s%s, player name \"%s\"", MC_SAMP_PHASE, active ? "ON" : "OFF",
                active ? "" : " (original GTA, no SA-MP)", PlayerName);
    if (active)
        mcsamp::client_settings_load();
}

extern "C" int mc_samp_active(void)
{
    return Active.load(std::memory_order_relaxed);
}

extern "C" void mc_samp_app_left(void)
{
    if (mc_samp_active())
        mcsamp::local_player_app_left();
}

extern "C" int mc_samp_data_first(void)
{
    return mc_samp_active();
}

extern "C" int mc_samp_redirect_file(const char *name, char *out, size_t size)
{
    if (!mc_samp_active() || !name || !out || size == 0)
        return 0;

    char key[256];
    size_t n = strlen(name);
    if (n >= sizeof(key))
        return 0;
    for (size_t i = 0; i <= n; i++)
    {
        char c = name[i];
        if (c == '\\')
            c = '/';
        if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
        key[i] = c;
    }
    const char *start = key;
    while (start[0] == '.' && start[1] == '/')
        start += 2;
    while (start[0] == '/')
        start++;
    const char *slash = strrchr(start, '/');
    const char *file_name = slash ? slash + 1 : start;

    for (const Redirect &a : RedirectList)
    {
        if (strcmp(a.name_only ? file_name : start, a.from) != 0)
            continue;
        if (strlen(a.to) >= size)
            return 0;
        strcpy(out, a.to);
        return 1;
    }
    return 0;
}

extern "C" void mc_ui_receive(const char *ev, const char *args)
{
    if (!ev || !mc_samp_active())
        return;
    if (!strcmp(ev, "panel"))  // [1] terbuka, [0] tertutup: terus, papan kekunci tak menunggu frame seterusnya
    {
        PanelOpen = args && strchr(args, '1');
        return;
    }
    std::lock_guard<std::mutex> key(UiLock);
    if (UiQueue.size() >= UiQueueMax)
        UiQueue.pop_front();
    UiQueue.push_back(UiMessage{ev, args ? args : "[]"});
}

extern "C" int mc_samp_panel_open(void)
{
    return (PanelOpen || mcsamp::extension_input_held()) && !MenuOpen;
}

// Mesej server dibaca dalam thread game pada masa yang sama: sambungan hanya ditutup di situ. Selepas sesaat tanpa frame (GTA sedang memuat), tiada
// siapa lagi memakainya
extern "C" void mc_samp_leave(void)
{
    if (!mc_samp_active())
        return;
    const std::thread::id game = GameThread;
    if (game == std::thread::id() || game == std::this_thread::get_id())
        return mcsamp::quit_server();
    Leave = LeaveAsked;
    for (int wait = 0; wait < 200 && Leave != LeaveDone; ++wait)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    int still = LeaveAsked;
    if (Leave.compare_exchange_strong(still, LeaveDone))
        mcsamp::quit_server();
}

extern "C" void mc_samp_note(const char *text, const char *more)
{
    if (mc_samp_active())
        mcsamp::ui_note("ok", text, more ? more : "", 4000);
}

namespace mcsamp
{
void gta_menu(bool open)
{
    MenuOpen = open;
    extension_menu(open);
}

const char *player_name()
{
    return PlayerName;
}

void ui_note(const char *kind, const char *title, const char *more, int ms)
{
    // note_srv mcui: rentetan JSON dalam JSON
    const std::string j = std::string("{\"k\":\"") + kind + "\",\"t\":" + json_utf8(title) + ",\"s\":" + json_utf8(more) +
                          ",\"ms\":" + std::to_string(ms) + "}";
    mc_ui_send("note_srv", json_utf8(j.c_str(), 1000).c_str());
}

void send_ui_state()
{
    // kad "Menyambung ke server..." (host:port + status) atau pulau bilangan pemain bila tersambung (network.cpp)
    ui_state();
}

void process_ui()
{
    GameThread = std::this_thread::get_id();
    int asked = LeaveAsked;
    if (Leave.compare_exchange_strong(asked, LeaveTaken))
    {
        quit_server();
        Leave = LeaveDone;
    }
    hotkeys_process();
    net_stats_process();
    menus_process();
    std::deque<UiMessage> line;
    {
        std::lock_guard<std::mutex> key(UiLock);
        if (UiQueue.empty())
            return;
        line.swap(UiQueue);
    }
    for (const UiMessage &m : line)
    {
        if (m.ev == "ready")
        {
            mc_samp_log("mcui ready (transparent WebView), sending state: %s", state_name(state()));
            send_ui_state();
            special_resend_ui();     // S5b: panel kekunci + petunjuk F
            passenger_button_resend_ui();  // S6c: butang penumpang
            kill_feed_resend_ui();   // S9c: fon ikon senjata gtaweap3.ttf dari data
            dialogs_resend_ui();     // S10: dialog yang masih menunggu jawapan
            textdraws_resend_ui();   // S11c: mod pilih TextDraw (ESC panel kekunci + lapisan sentuh)
            object_edit_resend_ui();  // S13: bar editor objek + mod pilih objek
            menus_resend_ui();        // S18b: menu server yang sedang dipapar
            client_settings_send_ui();  // S19b + S20: rupa log chat
            voice_resend_ui();          // M4: siapa sedang bercakap, butang TALK
            hotkeys_resend_ui();        // P4: mod chat, kill feed
            extension_ui("ready", {});
        }
        else if (m.ev == "sb_open" || m.ev == "sb_close")
            scoreboard(m.ev == "sb_open");  // senarai pemain + skor/ping (RPC 155) bila papan skor terbuka
        else if (m.ev == "sb_click")
            scoreboard_ui_click(m.args.c_str());  // S10: ketik pemain dalam senarai = RPC 23 ClickPlayer
        else if (m.ev == "dlg_resp")
            dialog_ui_response(m.args.c_str(), first_json_string(m.args));  // S10: jawapan dialog = RPC 62
        else if (m.ev == "sp_prev")
            local_player_button(SpawnButton::Prev);  // skrin pilih kelas (S2)
        else if (m.ev == "sp_next")
            local_player_button(SpawnButton::Next);
        else if (m.ev == "sp_spawn")
            local_player_button(SpawnButton::Spawn);
        else if (m.ev == "chat_send")
            chat_send(first_json_string(m.args).c_str());  // S4: bar chat (chat, arahan, arahan tempatan)
        else if (m.ev == "chat_open" || m.ev == "chat_close" || m.ev == "chat_bar")
            continue;  // keadaan bar chat (UI sahaja)
        else if (m.ev == "key")
            key_press(first_json_string(m.args).c_str());  // S5b: panel kekunci (ALT F H Y N 2)
        else if (m.ev == "hotkey")
            hotkey_ui(m.args.c_str(), first_json_string(m.args));  // P4 PC: kekunci F semasa panel memegang papan kekunci
        else if (m.ev == "vkey")
        {
            int code = 0, down = 0;
            if (sscanf(m.args.c_str(), "[%d,%d", &code, &down) == 2 && code > 0 && code < 256)
                voice_keyboard_key((uint8_t)code, down != 0);  // P4 PC: kekunci voice semasa panel memegang papan kekunci
        }
        else if (m.ev == "talk")
            // M4b: jari pada butang TALK [1] / diangkat [0], dan berapa lama dulu
            voice_talk(m.args.find('1') != std::string::npos,
                       (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m.at).count());
        else if (m.ev == "kp_open" || m.ev == "kp_close")
            continue;  // panel kekunci dibuka / ditutup (UI sahaja)
        else if (m.ev == "pseat")
            passenger_button_pressed();  // S6c: butang penumpang ditekan (= kekunci G)
        else if (m.ev == "td_touch")
            textdraws_ui_touch(m.args.c_str());  // S11c: sentuhan lapisan #tds [fasa, x, y] = hover / klik TextDraw
        else if (m.ev == "td_cancel")
            textdraws_cancel();  // S11c: kekunci ESC panel kekunci = batal pilih (RPC 83 65535)
        else if (m.ev == "oe_btn")
            object_edit_ui_button(m.args.c_str());  // S13: bar editor objek [0 batal, 1 alih, 2 putar, 3 skala, 4 simpan]
        else if (m.ev == "so_cancel")
            object_select_ui_cancel();  // S13: kekunci ESC panel kekunci = keluar mod pilih objek (tiada RPC)
        else if (m.ev == "menu_at")
            menu_ui_at(m.args.c_str());  // S18b: baris ditanda dengan jari / tetikus
        else if (m.ev == "menu_row")
            menu_ui_select(m.args.c_str());  // S18b: baris menu server dipilih = RPC 132
        else if (m.ev == "menu_exit")
            menu_ui_exit(m.args.c_str());  // S18b: RPC 140
        else if (m.ev == "wfont_ok" || m.ev == "wfont_err")
            kill_feed_ui_event(m.ev, m.args);  // S9c: fon ikon senjata dimuat / gagal dalam mcui (log)
        else if (!extension_ui(m.ev.c_str(), m.args))
            mc_samp_log("mcui: %s %s (no handler yet in phase %s)", m.ev.c_str(), m.args.c_str(), MC_SAMP_PHASE);
    }
}
}  // namespace mcsamp
