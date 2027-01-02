// C++17, tools/cef_check/phone_steps.h: ujian halaman CEF di telefon tanpa enjin GTA dan tanpa server. Dipakai oleh app ujian iPhone (ios/page_app.mm)
// dan Android (android/app/src/main/cpp/page_app.cpp): lapisan halaman + mcui yang SEBENAR, source/malaycity yang sebenar, cef.js yang sebenar.
// Plugin server dipalsukan di sini, dalam thread "game": ia memberi mesej yang sama bentuk dan membaca jawapan app. Halaman: site.py di mesin yang
// menjalankan simulator / emulator. Setiap langkah mencetak PASS / FAIL; baris terakhir "... checks failed".
#pragma once

#include "../../source/malaycity/cef/messages.h"
#include "../../source/malaycity/core/message.h"

#include "extension.h"
#include "mc_malaycity.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

extern "C" void mc_ui_send(const char *ev, const char *json);

// ---- disediakan oleh app ujian

struct Look  // apa yang ada di satu titik (pecahan skrin)
{
    int r = 0, g = 0, b = 0;
    std::string owner;  // siapa dapat sentuhan: page, interface, game
};
Look look(double x, double y);
void write_line(const char *line);
void end_web_process();                           // proses WebView halaman dibunuh
bool can_touch();                                 // jari dan papan kekunci sebenar boleh dipalsukan (Android)
void tap(double x, double y);
void type_text(const char *text);
void press_back();
double keyboard_height();                         // pecahan skrin
int game_taps();                                  // sentuhan yang sampai ke game
void screen_points(int &width, int &height);      // saiz skrin dalam piksel CSS
bool page_is_muted_inside();                      // cef.js yang menyenyapkan halaman (iPhone, WebView Android lama), bukan WebView sendiri

namespace
{
using namespace malaycity;

mcsamp::Extension Systems;
std::mutex Lock;
std::vector<std::string> Told;  // "loaded 1 200", "click 1 1"
bool InputHeld;
int Failed;
std::string Site;  // http://.../

void say(const char *format, ...) __attribute__((format(printf, 1, 2)));
void say(const char *format, ...)
{
    char line[1500];
    va_list a;
    va_start(a, format);
    vsnprintf(line, sizeof(line), format, a);
    va_end(a);
    write_line(line);
}

void check(bool good, const char *what, const std::string &seen = "")
{
    Failed += !good;
    say("%s %s%s%s", good ? "PASS" : "FAIL", what, good || seen.empty() ? "" : ": ", good ? "" : seen.c_str());
}

// ---- thread game: satu pusingan setiap 16 ms, macam GTA

bool wait_for(const std::function<bool()> &what, double seconds = 8)
{
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds((int)(seconds * 1000));
    do
    {
        Systems.frame();
        if (what())
            return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    } while (std::chrono::steady_clock::now() < end);
    return false;
}

void rest(double seconds)
{
    wait_for([] { return false; }, seconds);
}

bool told(const std::string &what)
{
    const std::lock_guard<std::mutex> k(Lock);
    return std::find(Told.begin(), Told.end(), what) != Told.end();
}

std::string all_told()
{
    const std::lock_guard<std::mutex> k(Lock);
    std::string out;
    for (const std::string &t : Told)
        out += (out.empty() ? "" : " | ") + t;
    return out;
}

void forget()
{
    const std::lock_guard<std::mutex> k(Lock);
    Told.clear();
}

void server(Writer &w)
{
    Systems.message(w.bytes().data(), w.bytes().size());
}

Writer to_page(CefToApp what, uint32_t page)
{
    Writer w(1, what);
    w.u32(page);
    return w;
}

void open_page(uint32_t page, const std::string &address, bool hidden, bool focused)
{
    Writer w = to_page(CefOpen, page);
    w.u8((uint8_t)(hidden | focused << 1));
    w.text16(address);
    server(w);
}

void flag(CefToApp what, uint32_t page, bool on)
{
    Writer w = to_page(what, page);
    w.u8(on);
    server(w);
}

void close_page(uint32_t page)
{
    Writer w = to_page(CefClose, page);
    server(w);
}

void event(const char *name, const char *word = nullptr)
{
    Writer w(1, CefEvent);
    w.text8(name);
    w.u8(word ? 1 : 0);
    if (word)
    {
        w.u8(CefText);
        w.text16(word);
    }
    server(w);
}

std::string text(const Look &l)
{
    return std::to_string(l.r) + " " + std::to_string(l.g) + " " + std::to_string(l.b) + ", touches: " + l.owner;
}

struct Colour
{
    int r, g, b;
};
const Colour Game = {51, 89, 77}, Pink = {255, 46, 120}, Blue = {20, 90, 220};

// Gambar pertama satu WebView boleh ambil belasan saat di simulator iPhone GitHub: yang lambat ditulis, bukan dikira salah
void on_screen(const char *what, double x, double y, const Colour &c, const char *owner)
{
    Look last;
    const auto start = std::chrono::steady_clock::now();
    const bool good = wait_for([&] {
        last = look(x, y);
        return abs(last.r - c.r) < 12 && abs(last.g - c.g) < 12 && abs(last.b - c.b) < 12 && last.owner == owner;
    }, 40);
    check(good, what, text(last));
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    if (good && seconds > 2)
        say("     after %.1f s", seconds);
}

// "size <halaman> <lebar> <tinggi>"; -1 = tak dikatakan
void said_size(int page, int &width, int &height)
{
    const std::lock_guard<std::mutex> k(Lock);
    width = height = -1;
    for (const std::string &t : Told)
        sscanf(t.c_str(), ("size " + std::to_string(page) + " %d %d").c_str(), &width, &height);
}

void touches()
{
    int taps = game_taps();
    forget();
    tap(.2, .28);
    check(wait_for([] { return told("click 1 1"); }, 5), "a finger on its button", all_told());
    tap(.9, .9);
    rest(.5);
    check(game_taps() == taps, "a finger beside it does not reach the game");
    tap(.3, .6);  // kotak teks
    check(wait_for([] { return keyboard_height() > .2; }, 8), "the text box opens the keyboard", std::to_string(keyboard_height()));
    type_text("Hello 12");
    check(wait_for([] { return told("typed 1 Hello 12"); }, 6), "typing", all_told());
    const double clear = 1 - keyboard_height();
    check(wait_for([&] {
        for (double y = .02; y < clear; y += .02)
            if (look(.3, y).r > 245 && look(.3, y).b > 245)  // kotak putih
                return true;
        return false;
    }, 6), "the box being typed in stands above the keyboard");
    forget();
    press_back();  // menutup papan kekunci dahulu
    wait_for([] { return keyboard_height() < .05; }, 5);
    check(wait_for([] { return told("left 1 "); }, 5), "the keyboard is closed: the box is left, so it does not open again by itself", all_told());
    forget();
    press_back();
    check(wait_for([] { return told("key 1 Escape"); }, 5), "Back is Escape for the page", all_told());
    event("loose");
    check(wait_for([] { return !InputHeld; }), "the page gives the input back");
    rest(.3);
    taps = game_taps();
    tap(.2, .28);
    check(wait_for([&] { return game_taps() > taps; }, 3), "fingers reach the game through a page that is only shown");
    flag(CefFocus, 1, true);
    rest(.5);
}

void test()
{
    Writer hello(0, 1);
    hello.u16(1);
    hello.u32(2);
    server(hello);
    check(told("answer 1") || told("answer 2"), "the app answers the plugin", all_told());

    open_page(1, Site + "first", false, true);
    check(wait_for([] { return told("loaded 1 200"); }, 40), "a page from a web server opens over http", all_told());
    check(InputHeld, "it holds the input");
    on_screen("it is on the screen and takes the touches", .3, .5, Pink, "page");
    on_screen("the game behind its empty parts, the touches are still the page's", .9, .9, Game, "page");
    event("say", "hello \"a\" <b>");
    check(wait_for([] { return told("heard 1 hello \"a\" <b>"); }), "an event of the script comes back from the page", all_told());
    event("size");
    int width, height;
    screen_points(width, height);
    check(wait_for([&] {
        int w, h;
        said_size(1, w, h);
        return abs(w - width) <= 1 && abs(h - height) <= 1;  // 411.4 titik: dibundarkan ke atas atau ke bawah
    }), ("a page made for phones has the size of the phone, " + std::to_string(width) + " " + std::to_string(height)).c_str(), all_told());
    check(wait_for([] { return told("inner 1 yes"); }), "an iframe of another site has cef too", all_told());
    if (can_touch())
        touches();

    // panel mcui di atas halaman
    mc_ui_send("dlg", "{\"id\":7,\"st\":1,\"t\":\"Password\",\"m\":\"Type it:\",\"b1\":\"OK\",\"b2\":\"Cancel\"}");
    Look last;
    check(wait_for([&] { return (last = look(.3, .5)).owner == "interface"; }, 8), "a dialog of the server opens over the page and has the touches", text(last));
    mc_ui_send("dlg_hide", "null");
    on_screen("closed: the page is in front again", .3, .5, Pink, "page");

    // dua halaman
    open_page(2, Site + "second", false, false);
    check(wait_for([] { return told("loaded 2 200"); }, 20), "a second page", all_told());
    on_screen("the one that holds the input is on top", .5, .6, Pink, "page");
    on_screen("the other one is seen beside it", .6, .75, Blue, "page");
    event("loose");
    check(wait_for([] { return !InputHeld; }), "cef.set_focus(false)");
    on_screen("nobody holds it: the last page is on top, the touches go to the game", .5, .6, Blue, "game");
    flag(CefHide, 2, true);
    on_screen("hidden", .6, .75, Game, "game");
    flag(CefFocus, 1, true);
    forget();
    event("sound");
    check(wait_for([] { return told("sound 1 playing"); }, 5), "sound", all_told());
    forget();
    flag(CefHide, 1, true);
    rest(.5);
    event("sound");
    const std::string silent = page_is_muted_inside() ? "sound 1 muted" : "sound 1 playing";
    check(wait_for([&] { return told(silent); }, 5), "a hidden page still runs, silently", all_told());
    forget();
    flag(CefHide, 1, false);
    on_screen("shown again", .3, .5, Pink, "page");
    event("sound");
    check(wait_for([] { return told("sound 1 playing"); }, 5), "with its sound", all_told());
    Systems.menu(true);
    on_screen("the GTA menu is open: no page over it", .3, .5, Game, "game");
    Systems.menu(false);
    on_screen("closed: the page is back", .3, .5, Pink, "page");

    // halaman lain
    forget();
    open_page(3, Site + "missing", true, false);
    open_page(4, "http://127.0.0.1:1/", false, true);
    open_page(5, "index.html", false, false);
    open_page(6, "data:text/html,<script>cef.emit('data', 1)</script>", true, false);
    open_page(7, Site + "plain", true, false);
    open_page(8, "http://example.com/", true, false);
    open_page(9, Site + "moved", true, false);
    open_page(10, "http://127.0.0.1:8399/", false, false);
    check(wait_for([] { return told("loaded 3 404"); }, 90), "404", all_told());  // lapan halaman serentak: simulator iPhone perlahan
    check(wait_for([] { return told("loaded 10 0"); }, 30), "a server that is not there", all_told());
    check(wait_for([] { return told("loaded 4 0"); }, 30), "a port that no browser opens", all_told());
    check(wait_for([] { return told("loaded 5 0"); }), "not an address", all_told());
    check(wait_for([] { return told("data 6 1") && told("loaded 6 200"); }, 30), "a page inside the address itself", all_told());
    check(wait_for([] { return told("loaded 8 200"); }, 25), "http:// with a name, not a number", all_told());
    check(wait_for([] { return told("loaded 9 200") && told("inner 9 yes"); }, 30), "an address that leads to another one", all_told());
    check(wait_for([] {
        int w, h;
        said_size(7, w, h);
        return w >= 1280 && h >= 715;
    }, 30), "a page made for the PC gets at least 1280 x 720, hidden or not", all_told());
    for (uint32_t page = 3; page <= 10; ++page)
        close_page(page);
    Writer load = to_page(CefLoad, 2);
    load.text16(Site + "first?2");
    forget();
    server(load);
    check(wait_for([] { return told("loaded 2 200"); }, 15), "cef_load_url", all_told());
    rest(1);
    check(std::count(Told.begin(), Told.end(), "loaded 2 200") == 1, "told once", all_told());

    forget();
    end_web_process();
    check(wait_for([] { return told("loaded 1 200"); }, 40), "the process of a page ends: the page opens again", all_told());
    on_screen("and is on the screen", .3, .5, Pink, "page");

    Systems.server_gone(false);
    check(!InputHeld, "the server is gone: the input is the game's");
    on_screen("and so is the screen", .3, .5, Game, "game");
    say("%d checks failed", Failed);
}
}  // namespace

// ---- client SA-MP palsu

namespace mcsamp
{
void extension_set(const Extension &extension)
{
    Systems = extension;
}

void extension_holds_input(bool held)
{
    InputHeld = held;
}

bool extension_send(const unsigned char *data, size_t size)
{
    Reader r(data, size);
    const int system = r.u8(), what = r.u8();
    std::string line;
    if (system == 0)
    {
        r.u16();
        line = "answer " + std::to_string(r.u8());
    }
    else
    {
        const std::string page = std::to_string(r.u32());
        if (what == CefLoaded)
            line = "loaded " + page + " " + std::to_string(r.i32());
        else
        {
            const std::string name = r.text8();
            line = name + " " + page + " " + r.text16();
        }
    }
    const std::lock_guard<std::mutex> k(Lock);
    Told.push_back(line);
    say("     app: %s", line.c_str());
    return true;
}
}  // namespace mcsamp

extern "C" int mc_samp_active(void)
{
    return 1;
}

extern "C" void mc_samp_log(const char *format, ...)
{
    char line[700];
    va_list a;
    va_start(a, format);
    vsnprintf(line, sizeof(line), format, a);
    va_end(a);
    say("     %s", line);
}
