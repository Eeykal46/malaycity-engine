// C++17, tools/cef_check/core_check.cpp, Linux (tanpa GTA, tanpa server, tanpa WebView).
// source/malaycity: sapaan plugin, mesej CEF dari server, arahan kepada platform, dan apa yang dibalas. Turutan rawak dibanding dengan model
// pengurus halaman samp-cef asal (client/src/browser/manager.rs), dan mesej rosak diberi di bawah AddressSanitizer.
//
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined -Wall -Wextra -Isource/malaycity/include -Isource/samp/core -Isource/samp/include
//       -o core_check tools/cef_check/core_check.cpp source/malaycity/core/*.cpp source/malaycity/cef/*.cpp && ./core_check
#include "../../source/malaycity/cef/messages.h"
#include "../../source/malaycity/core/message.h"

#include "extension.h"
#include "game.h"
#include "mc_malaycity.h"
#include "mc_samp.h"
#include "mc_web.h"

#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <limits>
#include <map>
#include <random>
#include <string>
#include <thread>
#include <vector>

using namespace malaycity;

namespace
{
using Bytes = std::vector<unsigned char>;

// ---- client SA-MP dan platform palsu
mcsamp::Extension Ours;
std::vector<Bytes> Sent;
std::vector<std::string> Log;
std::vector<std::string> Commands;
std::vector<std::string> Ui;
bool InputHeld, Active = true, PanelOpen;
uint32_t HiddenParts;
bool HudShown = true, HasPed = true;
float SoundEffects = 1.25f;  // slider 80, lalai GTA

struct Screen  // yang platform papar
{
    std::string address;
    bool shown = false, focused = false;
    std::vector<std::string> scripts;
};
std::map<int, Screen> Screens;
bool AllShown = true;
int Failed;

void check(const char *what, bool good)
{
    printf("%s %s\n", good ? "PASS" : "FAIL", what);
    Failed += !good;
    if (!good)
        for (const std::string &c : Commands)
            printf("      %s\n", c.c_str());
}
}  // namespace

namespace mcsamp
{
void extension_set(const Extension &extension) { Ours = extension; }
bool extension_send(const unsigned char *data, size_t size)
{
    Sent.emplace_back(data, data + size);
    return true;
}
void extension_holds_input(bool held) { InputHeld = held; }

namespace game
{
void hud_hide_parts(uint32_t parts) { HiddenParts = parts; }
bool hud_shown() { return HudShown; }
bool hud_numbers(HudNumbers &n)
{
    n = {87.5f, 176.0f, 0.0f, 0.5f, 3, 31, 30, 210, -5, 0.123f};
    return HasPed;
}
float effects_volume() { return SoundEffects; }
}  // namespace game
}  // namespace mcsamp

extern "C" int mc_samp_active(void)
{
    return Active;
}

extern "C" int mc_samp_panel_open(void)
{
    return PanelOpen || InputHeld;
}

extern "C" void mc_ui_send(const char *event, const char *json)
{
    Ui.push_back(std::string(event) + " " + json);
}

extern "C" void mc_samp_log(const char *format, ...)
{
    char text[700];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    Log.push_back(text);
}

extern "C" void mc_web_command(int command, int page, int value, const char *text)
{
    static const char *const names[] = {"?", "open", "close", "load", "show", "focus", "script", "all", "tools", "answer"};
    Commands.push_back(std::string(names[command]) + " " + std::to_string(page) + " " + (text ? text : std::to_string(value).c_str()));
    switch (command)
    {
    case MC_WEB_OPEN: Screens[page].address = text; break;
    case MC_WEB_CLOSE: Screens.erase(page); break;
    case MC_WEB_LOAD: Screens.at(page).address = text; break;
    case MC_WEB_SHOW: Screens.at(page).shown = value; break;
    case MC_WEB_FOCUS: Screens.at(page).focused = value; break;
    case MC_WEB_SCRIPT: Screens.at(page).scripts.push_back(text); break;
    case MC_WEB_SHOW_ALL: AllShown = value; break;
    }
}

namespace
{
void receive(const Bytes &b) { Ours.message(b.data(), b.size()); }
void receive(Writer &w) { receive(w.bytes()); }

void greet()
{
    Writer w(0, 1);
    w.u16(1);
    w.u32(2);
    receive(w);
}

Writer page_message(CefToApp what, uint32_t id)
{
    Writer w(1, what);
    w.u32(id);
    return w;
}

void open(uint32_t id, bool hidden, bool focused, const char *address = "http://a/b.html")
{
    Writer w = page_message(CefOpen, id);
    w.u8((uint8_t)(hidden | focused << 1));
    w.text16(address);
    receive(w);
}

void flag(CefToApp what, uint32_t id, bool on)
{
    Writer w = page_message(what, id);
    w.u8(on);
    receive(w);
}

void simple(CefToApp what, uint32_t id)
{
    Writer w = page_message(what, id);
    receive(w);
}

void load(uint32_t id, const char *address)
{
    Writer w = page_message(CefLoad, id);
    w.text16(address);
    receive(w);
}

bool sent(const Bytes &b)
{
    const bool good = std::find(Sent.begin(), Sent.end(), b) != Sent.end();
    Sent.clear();
    return good;
}

Bytes loaded(uint32_t id, int status)
{
    Writer w(1, CefLoaded);
    w.u32(id);
    w.i32(status);
    return w.bytes();
}

Bytes said(uint32_t id, const char *name, const char *text)
{
    Writer w(1, CefSaid);
    w.u32(id);
    w.text8(name);
    w.text16(text);
    return w.bytes();
}

int last_page() { return Screens.empty() ? 0 : Screens.rbegin()->first; }

int focused()
{
    int page = 0, count = 0;
    for (const auto &s : Screens)
        if (s.second.focused)
            page = s.first, ++count;
    return count > 1 ? -1 : page;
}

void forget()
{
    Sent.clear();
    Log.clear();
    Commands.clear();
    Ui.clear();
}

using Lines = std::vector<std::string>;

// ---- satu-satu

void greeting()
{
    printf("---- greeting\n");
    Active = false;
    mc_malaycity_start(MC_PLATFORM_IPHONE, 300);
    check("SA-MP is off: nothing is connected", !Ours.message);
    Active = true;
    mc_malaycity_start(MC_PLATFORM_IPHONE, 300);
    open(1, false, true);
    Ours.frame();
    check("a server that did not greet us gets no page and no answer", Screens.empty() && Sent.empty() && !InputHeld);
    greet();
    check("the answer: protocol 1, iPhone, build 300, CEF", Sent.size() == 1 && Sent[0] == Bytes({0, 1, 1, 0, 2, 44, 1, 2, 0, 0, 0}));
    Sent.clear();
}

void pages()
{
    printf("---- pages\n");
    forget();
    open(0xFFFFFFFF, false, true, "http://a/login.html");
    const int login = last_page();
    check("open: address, shown, focused", Screens[login].address == "http://a/login.html" && Screens[login].shown && Screens[login].focused && InputHeld);
    Writer hud(1, CefEvent);
    hud.text8("hud:set");
    hud.u8(5);
    hud.u8(CefText);
    hud.text16("\"</script>\\\n\xE2\x80\xA8\xC3\xA9");
    hud.u8(CefInteger);
    hud.i32(-5);
    hud.u8(CefReal);
    hud.f32(0.1f);
    hud.u8(CefReal);
    hud.f32(std::numeric_limits<float>::infinity());
    hud.u8(CefReal);
    hud.f32(16777216.0f);
    receive(hud);
    check("an event waits until the page is there", Screens[login].scripts.empty());
    mc_web_loaded(login, 200);
    check("nothing happens outside the game thread", Sent.empty());
    Ours.frame();
    check("the script hears that the page is there", sent(loaded(0xFFFFFFFF, 200)));
    check("the event as JavaScript",
          Screens[login].scripts == std::vector<std::string>{"window.__mcCef&&__mcCef(\"hud:set\",[\"\\\"\\u003c/script>\\\\\\u000a\\u2028\xC3\xA9\",-5,0.1,Infinity,16777216])"});
    receive(hud);
    check("the next one goes straight in", Screens[login].scripts.size() == 2);

    mc_web_said(login, "emit\nlogin:try\nAli\nsecret 1");
    Ours.frame();
    check("the page speaks to the script", sent(said(0xFFFFFFFF, "login:try", "Ali\nsecret 1")));
    mc_web_said(login, ("emit\n" + std::string(129, 'n') + "\nx").c_str());
    mc_web_said(login, ("emit\nbig\n" + std::string(16 * 1024 + 1, 'x')).c_str());
    mc_web_said(login, "emit\nno third line");
    mc_web_said(login, "nonsense\na\nb");
    mc_web_said(login, "");
    mc_web_said(login, nullptr);
    mc_web_said(login + 50, "emit\na\nb");
    mc_web_loaded(login + 50, 200);
    Ours.frame();
    check("what is too long or broken is not sent", Sent.empty());

    flag(CefHide, 0xFFFFFFFF, true);
    check("hidden: not shown, and the game has its input back", !Screens[login].shown && !InputHeld && focused() == 0);
    flag(CefHide, 0xFFFFFFFF, false);
    check("shown again with its focus", Screens[login].shown && InputHeld && focused() == login);
    mc_web_said(login, "focus\n0\n");
    Ours.frame();
    check("the page gives the focus back itself", !InputHeld && focused() == 0);
    mc_web_said(login, "focus\n1\n");
    mc_web_said(login, "hide\n1\n");
    Ours.frame();
    check("the page hides itself", !Screens[login].shown && !InputHeld);
    flag(CefHide, 0xFFFFFFFF, false);
    Ours.menu(true);
    check("the GTA menu is open", !AllShown);
    Ours.menu(false);
    check("the GTA menu is closed", AllShown);

    Commands.clear();
    load(0xFFFFFFFF, "https://a/two.html");
    check("another address in the same page", Commands == std::vector<std::string>{"load " + std::to_string(login) + " https://a/two.html"});
    receive(hud);
    check("the new page is not ready yet", Screens[login].scripts.size() == 2);
    mc_web_loaded(login, 404);
    Ours.frame();
    check("404 is a page, like in a browser", sent(loaded(0xFFFFFFFF, 404)) && InputHeld && Screens[login].scripts.size() == 3);
    load(0xFFFFFFFF, "https://a/three.html");
    mc_web_loaded(login, 0);
    Ours.frame();
    check("a page that could not be loaded does not hold the player", sent(loaded(0xFFFFFFFF, 0)) && !InputHeld);
    open(8, false, true);
    check("nor the page that waits behind it", focused() == last_page() && InputHeld);
    simple(CefClose, 8);

    for (const char *bad : {"file:///data/data/x", "javascript:alert(1)", "intent://x", "login/index.html", "", "httpx://a", "htt"})
    {
        open(7, false, true, bad);
        mc_web_loaded(last_page(), 200);
        Ours.frame();
        check(("not opened: " + std::string(bad)).c_str(), Screens[last_page()].address == "about:blank" && sent(loaded(7, 0)) && !InputHeld);
    }
    load(7, "HTTP://A/good.html");
    mc_web_loaded(last_page(), 200);
    Ours.frame();
    check("and then a good address in the same page", Screens[last_page()].address == "HTTP://A/good.html" && sent(loaded(7, 200)) && InputHeld);

    const int old = last_page();
    open(7, false, true, "http://a/new.html");
    mc_web_loaded(old, 200);
    mc_web_said(old, "emit\nlate\n1");
    Ours.frame();
    check("the same number again replaces the page, late words of the old one are lost", !Screens.count(old) && Sent.empty() && focused() == last_page());

    simple(CefClose, 7);
    simple(CefClose, 7);
    simple(CefClose, 0xFFFFFFFF);
    check("closed", Screens.empty() && !InputHeld);

    for (uint32_t i = 0; i < 40; ++i)
        open(i, true, false);
    check("no more than 32 pages", Screens.size() == 32);
    Ours.server_gone(true);
    check("the gamemode starts again: every page is gone", Screens.empty());
    open(1, false, false);
    check("and the same server may go on", Screens.size() == 1);
    Ours.server_gone(false);
    open(1, false, false);
    check("another server has to greet us first", Screens.empty());
    greet();
}

int ready_page(uint32_t id, bool focused)
{
    open(id, false, focused);
    mc_web_loaded(last_page(), 200);
    Ours.frame();
    return last_page();
}

std::string js(const std::string &name, const std::string &values)
{
    return "window.__mcCef&&__mcCef(\"" + name + "\",[" + values + "])";
}

Lines new_scripts(int page)
{
    Lines out;
    out.swap(Screens[page].scripts);
    return out;
}

void client_events()
{
    printf("---- events that the app answers itself\n");
    const int page = ready_page(1, false);
    const auto say = [&](const char *text) {
        mc_web_said(page, text);
        Ours.frame();
    };
    forget();
    say("emit\ngame:hud:setComponentVisible\nradar 0");
    using mcsamp::game::HudPart;
    const auto bit = [](HudPart p) { return 1u << (int)p; };
    const uint32_t interface = bit(HudPart::Radar) - 1;  // sembilan bahagian di depan Radar
    check("the radar is hidden, the server hears nothing", HiddenParts == bit(HudPart::Radar) && Sent.empty());
    say("emit\ngame:hud:setComponentVisible\ninterface 0");
    check("a group of parts", HiddenParts == (interface | bit(HudPart::Radar)));
    say("emit\ngame:hud:setComponentVisible\nhealth 1");
    say("emit\ngame:hud:setComponentVisible\nradar 1");
    check("one part back", HiddenParts == (interface & ~bit(HudPart::Health)));
    for (const char *wrong : {"radar", "radar 0 1", "", "nothing 0", "vehicle_name 0", "help_text 0"})
        say((std::string("emit\ngame:hud:setComponentVisible\n") + wrong).c_str());
    check("anything else changes nothing", HiddenParts == (interface & ~bit(HudPart::Health)) && Sent.empty());
    say("emit\ngame:hud:setComponentVisible2\nradar 0");
    check("another name is for the server", sent(said(1, "game:hud:setComponentVisible2", "radar 0")));
    Ours.server_gone(true);
    check("the server is gone: the whole HUD is back", HiddenParts == 0);

    const int p = ready_page(1, false), q = ready_page(2, false);
    open(3, false, false);
    const int late = last_page();
    forget();
    mc_web_said(p, "emit\ngame:data:pollPlayerStats\n1 60");
    Ours.frame();
    const std::string shown = js("game:hud:newVisibleState", "true"), gone = js("game:hud:newVisibleState", "false"),
                      stats = js("game:data:playerStats", "87.5,176,0,0.5,3,31,30,210,-5,12.3");
    check("every page that is there hears the numbers at once", new_scripts(p) == Lines{shown, stats} && new_scripts(q) == Lines{shown, stats} && Sent.empty());
    for (int i = 0; i < 5; ++i)
        Ours.frame();
    check("not in every frame", new_scripts(p).empty());
    HudShown = false;
    Ours.frame();
    check("the HUD goes away", new_scripts(p) == Lines{gone});
    std::this_thread::sleep_for(std::chrono::milliseconds(65));
    Ours.frame();
    check("the next numbers", new_scripts(p) == Lines{stats});
    HasPed = false;
    std::this_thread::sleep_for(std::chrono::milliseconds(65));
    Ours.frame();
    check("no player yet: no numbers", new_scripts(p).empty());
    HasPed = HudShown = true;
    mc_web_said(p, "emit\ngame:data:pollPlayerStats\n0 60");
    Ours.frame();
    std::this_thread::sleep_for(std::chrono::milliseconds(65));
    Ours.frame();
    check("stopped", new_scripts(p) == Lines{shown});
    mc_web_loaded(late, 200);
    Ours.frame();
    check("a page that was still loading has nothing waiting", new_scripts(late).empty());
    Ours.server_gone(true);
}

void sound()
{
    printf("---- the volume of GTA\n");
    SoundEffects = 1.25f;
    const int page = ready_page(1, false);
    mc_web_said(page, "start\n\n");
    Ours.frame();
    check("full: the page is not touched", new_scripts(page).empty());
    SoundEffects = 0.5f;
    Ours.frame();
    Ours.frame();
    check("the slider moves: told once", new_scripts(page) == Lines{"window.__mcCef&&__mcCef.volume(50/100)"});
    mc_web_said(page, "start\n\n");
    Ours.frame();
    check("the page opens another address itself: told again", new_scripts(page) == Lines{"window.__mcCef&&__mcCef.volume(50/100)"});
    SoundEffects = 0.0f;
    Ours.frame();
    SoundEffects = 3.0f;
    Ours.frame();
    check("never more than full", new_scripts(page) == Lines{"window.__mcCef&&__mcCef.volume(0/100)", "window.__mcCef&&__mcCef.volume(100/100)"});
    Ours.server_gone(true);
}

void keys_and_tools()
{
    printf("---- keys for pages without the controls, developer tools\n");
    const int page = ready_page(1, false), deaf = ready_page(2, false);
    const auto press = [&](int scancode, uint32_t symbol, int held, bool down, bool repeat = false) {
        Ours.key({(uint16_t)scancode, symbol, (uint8_t)held, down, repeat});
        Lines now = new_scripts(page);
        if (!new_scripts(deaf).empty() || now.size() > 1)
            return std::string("wrong");
        return now.empty() ? std::string() : now[0].substr(strlen("window.__mcCef&&__mcCef.key("));
    };
    check("nobody listens", press(4, 'a', 0, true).empty() && press(4, 'a', 0, false).empty());
    flag(CefKeys, 1, true);
    const struct
    {
        const char *what;
        int scancode;
        uint32_t symbol;
        int held;
        const char *key;
    } all[] = {
        {"a", 4, 'a', 0, "\"a\",\"KeyA\",65,0,0)"},
        {"SHIFT + a", 4, 'a', MC_HELD_SHIFT, "\"A\",\"KeyA\",65,1,0)"},
        {"CAPS LOCK + a", 4, 'a', MC_HELD_CAPS, "\"A\",\"KeyA\",65,16,0)"},
        {"CAPS LOCK + SHIFT + a", 4, 'a', MC_HELD_CAPS | MC_HELD_SHIFT, "\"a\",\"KeyA\",65,17,0)"},
        {"a French keyboard", 20, 'a', 0, "\"a\",\"KeyQ\",65,0,0)"},
        {"a Russian keyboard", 4, 0x444, 0, "\"\xD1\x84\",\"KeyA\",65,0,0)"},
        {"2", 31, '2', 0, "\"2\",\"Digit2\",50,0,0)"},
        {"SHIFT + 0", 39, '0', MC_HELD_SHIFT, "\")\",\"Digit0\",48,1,0)"},
        {"ENTER", 40, 13, 0, "\"Enter\",\"Enter\",13,0,0)"},
        {"SPACE", 44, 32, 0, "\" \",\"Space\",32,0,0)"},
        {"left ALT", 226, 0, MC_HELD_ALT, "\"Alt\",\"AltLeft\",18,4,0)"},
        {"F11", 68, 0, 0, "\"F11\",\"F11\",122,0,0)"},
        {"F13", 104, 0, 0, "\"F13\",\"F13\",124,0,0)"},
        {"arrow up", 82, 0, 0, "\"ArrowUp\",\"ArrowUp\",38,0,0)"},
        {"number pad 7", 95, 0, MC_HELD_NUM, "\"7\",\"Numpad7\",103,32,0)"},
        {"number pad 7 without NUM LOCK", 95, 0, 0, "\"Home\",\"Numpad7\",36,0,0)"},
        {"number pad 0", 98, 0, MC_HELD_NUM, "\"0\",\"Numpad0\",96,32,0)"},
        {"number pad point", 99, 0, MC_HELD_NUM, "\".\",\"NumpadDecimal\",110,32,0)"},
        {"a quote", 52, '\'', MC_HELD_SHIFT, "\"\\\"\",\"Quote\",222,1,0)"},
        {"<", 54, ',', MC_HELD_SHIFT, "\"\\u003c\",\"Comma\",188,1,0)"},
    };
    for (const auto &k : all)
    {
        const std::string down = press(k.scancode, k.symbol, k.held, true), up = press(k.scancode, k.symbol, k.held, false);
        check(k.what, down == std::string("1,") + k.key && up == std::string("0,") + k.key);
        if (down != std::string("1,") + k.key)
            printf("      %s\n", down.c_str());
    }
    check("held", press(4, 'a', 0, true) == "1,\"a\",\"KeyA\",65,0,0)" && press(4, 'a', 0, true, true) == "1,\"a\",\"KeyA\",65,0,1)");
    PanelOpen = true;
    check("a chat is opened: no more letters, but the key that was held is released", press(5, 'b', 0, true).empty() && press(5, 'b', 0, false).empty() &&
                                                                                          press(4, 'a', 0, false) == "0,\"a\",\"KeyA\",65,0,0)");
    PanelOpen = false;
    Ours.menu(true);
    check("the GTA menu is open", press(5, 'b', 0, true).empty() && press(5, 'b', 0, false).empty());
    Ours.menu(false);
    flag(CefFocus, 2, true);
    check("another page has the controls: it gets the real keys", press(5, 'b', 0, true).empty());
    flag(CefFocus, 2, false);
    check("unknown keys", press(500, 0, 0, true).empty() && press(511, 0, 0, true).empty() && press(600, 0, 0, true).empty() && press(0, 0, 0, true).empty());
    flag(CefKeys, 1, false);
    check("the script switches it off", press(4, 'a', 0, true).empty());
    Commands.clear();
    flag(CefTools, 1, true);
    flag(CefTools, 1, false);
    flag(CefTools, 77, true);
    check("developer tools", Commands == Lines{"tools " + std::to_string(page) + " 1", "tools " + std::to_string(page) + " 0"});
    Ours.server_gone(true);
}

void questions()
{
    printf("---- a page wants the microphone\n");
    const int a = ready_page(1, true), b = ready_page(2, false);
    forget();
    const auto ask = [](int page, const char *what, const char *site) {
        mc_web_said(page, (std::string("ask\n") + what + '\n' + site).c_str());
        Ours.frame();
    };
    const auto commands = [] {
        Lines out;
        out.swap(Commands);
        return out;
    };
    const auto ui = [] {
        Lines out;
        out.swap(Ui);
        return out;
    };
    const auto line = [](int page, int yes) { return "answer " + std::to_string(page) + " " + std::to_string(yes); };
    ask(a, "camera", "https://malaycity.com");
    check("only the microphone", commands() == Lines{line(a, 0)} && ui().empty());
    ask(a, "microphone", "https://malaycity.com/");
    ask(a, "microphone", "https://malaycity.com/");
    ask(b, "microphone", "https://malaycity.com/");
    ask(b, "microphone", "https://b.example:8443");
    check("the player is asked once", ui() == Lines{"web_ask {\"site\":\"malaycity.com\"}"} && commands().empty());
    check("the interface starts again: asked again", !Ours.ui("ready", "") && ui() == Lines{"web_ask {\"site\":\"malaycity.com\"}"});
    check("yes: for every page of that site, then the next question", Ours.ui("web_ask", "[1]") && commands() == Lines{line(a, 1), line(b, 1)} &&
                                                                          ui() == Lines{"web_ask {\"site\":\"b.example:8443\"}"});
    check("no", Ours.ui("web_ask", "[0]") && commands() == Lines{line(b, 0)} && ui() == Lines{"web_ask null"});
    ask(b, "microphone", "https://malaycity.com/");
    ask(b, "microphone", "https://b.example:8443");
    check("the answers are remembered", commands() == Lines{line(b, 1), line(b, 0)} && ui().empty());
    check("an answer that nobody waits for", Ours.ui("web_ask", "[1]") && commands().empty() && ui().empty());
    check("something else from the interface", !Ours.ui("other", "[1]"));
    ask(a, "microphone", "https://c.example");
    ask(b, "microphone", "https://d.example");
    ui();
    simple(CefClose, 1);
    check("the page that asked is closed: the next question", ui() == Lines{"web_ask {\"site\":\"d.example\"}"});
    load(2, "https://e.example");
    check("the other one goes to another address: no question", ui() == Lines{"web_ask null"});
    ask(b, "microphone", "https://e.example");
    ui();
    mc_web_said(b, "start\n\n");
    Ours.frame();
    check("it goes there itself", ui() == Lines{"web_ask null"});
    ask(b, "microphone", "https://e.example");
    ui();
    Ours.server_gone(false);
    check("the server is gone", ui() == Lines{"web_ask null"});
    greet();
    Sent.clear();
}

// ---- model samp-cef: clients, focused, focused_queue

struct Original
{
    struct Client
    {
        bool hidden;
        std::string address;
    };
    std::map<uint32_t, Client> clients;
    bool any = false;
    uint32_t holder = 0;
    std::deque<uint32_t> queue;

    void next()
    {
        any = !queue.empty();
        if (any)
        {
            holder = queue.front();
            queue.pop_front();
        }
    }
    void focus(uint32_t id, bool on)
    {
        if (!clients.count(id))
            return;
        const auto at = std::find(queue.begin(), queue.end(), id);
        if (on)
        {
            if (!any)
                any = true, holder = id;
            else if (holder != id && at == queue.end())  // asal: halaman yang meminta dua kali beratur dua kali
                queue.push_back(id);
        }
        else if (any && holder == id)
            next();
        else if (at != queue.end())
            queue.erase(at);
    }
    void open(uint32_t id, bool hidden, bool focused, const std::string &address)
    {
        clients[id] = Client{hidden, address};
        focus(id, focused);
    }
    void close(uint32_t id)
    {
        focus(id, false);
        clients.erase(id);
    }
};

void random_orders()
{
    printf("---- random orders against the page manager of samp-cef\n");
    std::mt19937 random(7);
    const auto roll = [&](unsigned n) { return (unsigned)(random() % n); };
    unsigned different = 0;
    for (int game = 0; game < 400; ++game)
    {
        Ours.server_gone(true);
        Original original;
        for (int step = 0; step < 120; ++step)
        {
            const uint32_t id = roll(5);
            const bool on = roll(2);
            const std::string address = "http://a/" + std::to_string(roll(1000));
            switch (roll(6))
            {
            case 0:
            {
                const bool hidden = roll(4) == 0;
                open(id, hidden, on, address.c_str());
                original.open(id, hidden, on, address);
                break;
            }
            case 1:
                simple(CefClose, id);
                original.close(id);
                break;
            case 2:
                flag(CefHide, id, on);
                if (original.clients.count(id))
                    original.clients[id].hidden = on;
                break;
            case 3:
            case 4:
                flag(CefFocus, id, on);
                original.focus(id, on);
                break;
            case 5:
                load(id, address.c_str());
                if (original.clients.count(id))
                    original.clients[id].address = address;
                break;
            }
            // halaman yang sama nampak, dan yang sama memegang input; beza yang disengajakan: giliran halaman yang tersorok dilangkau
            std::multimap<std::string, bool> theirs, ours;
            for (const auto &c : original.clients)
                theirs.emplace(c.second.address, !c.second.hidden);
            for (const auto &s : Screens)
                ours.emplace(s.second.address, s.second.shown);
            std::vector<std::pair<std::string, bool>> a(theirs.begin(), theirs.end()), b(ours.begin(), ours.end());
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            std::deque<uint32_t> turn = original.queue;
            if (original.any)
                turn.push_front(original.holder);
            const auto holder = std::find_if(turn.begin(), turn.end(), [&](uint32_t i) { return !original.clients[i].hidden; });
            const bool holds = holder != turn.end();
            const int now = focused();
            different += a != b || holds != InputHeld || holds != (now > 0) || now < 0 || (holds && Screens[now].address != original.clients[*holder].address);
        }
    }
    check("48000 steps: the same pages shown, the same one holds the input", different == 0);
}

void broken_messages()
{
    printf("---- broken messages\n");
    std::mt19937 random(11);
    for (int i = 0; i < 300000; ++i)
    {
        Bytes b(random() % 40);
        for (unsigned char &c : b)
            c = (unsigned char)(random() % 3 ? random() % 8 : random());
        if (b.size() > 1 && random() % 8)
            b[0] = 1;
        receive(b);
        if (i % 16 == 0)
        {
            Ours.frame();
            Sent.clear();
            Log.clear();
            Commands.clear();
            Ui.clear();
        }
    }
    check("300000 broken messages", true);
    Ours.server_gone(false);
    check("nothing is left", Screens.empty() && !InputHeld);
}
}  // namespace

int main()
{
    greeting();
    pages();
    client_events();
    sound();
    keys_and_tools();
    questions();
    random_orders();
    broken_messages();
    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
