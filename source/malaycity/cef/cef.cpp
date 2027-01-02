// C++17, source/malaycity/cef/cef.cpp, semua platform.
// Halaman web dari server. Kelakuan = samp-cef (docs/PELAN_MALAYCITY.md bahagian 10): nombor halaman dipilih oleh skrip, satu halaman
// memegang input dan yang lain beratur, event server sampai ke semua halaman. Platform yang memapar halaman: mc_web.h.
#include "../core/systems.h"
#include "client_events.h"
#include "keyboard.h"
#include "messages.h"
#include "pages.h"
#include "questions.h"
#include "script.h"

#include "game.h"
#include "mc_samp.h"
#include "mc_web.h"

#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace
{
using namespace malaycity;

struct Page
{
    uint32_t id;    // nombor yang skrip beri
    int number;     // nombor kita untuk platform: halaman lama yang lambat ditutup tak tersilap jadi halaman baru dengan id yang sama
    bool hidden = false, loaded = false, failed = false;
    bool refused = false;              // alamat yang tak boleh dibuka: platform memuat halaman kosong
    bool hears_keys = false;           // cef_always_listen_keys
    std::vector<std::string> waiting;  // event yang sampai sebelum halaman siap (samp-cef membuangnya)
};

constexpr size_t MostPages = 32, MostWaiting = 64;
constexpr size_t LongestName = 128, LongestArguments = 16 * 1024;  // had plugin

std::vector<Page> Pages;
std::deque<uint32_t> Focus;  // yang mahu memegang input, ikut giliran
int Holder;                  // nombor halaman yang platform tahu memegang input, 0 = tiada
int LastNumber;
bool Covered;                 // menu GTA terbuka
int Volume = 100;             // kuat bunyi kesan GTA yang halaman sudah ikut, peratus
std::bitset<512> Pressed;     // kekunci yang tekannya halaman sudah nampak

struct Report
{
    int page;
    bool loaded;
    int status;
    std::string message;
};
std::mutex Lock;
std::deque<Report> Reports;  // dari platform, mana-mana thread

Page *find(uint32_t id)
{
    for (Page &p : Pages)
        if (p.id == id)
            return &p;
    return nullptr;
}

Page *find_number(int number)
{
    for (Page &p : Pages)
        if (p.number == number)
            return &p;
    return nullptr;
}

// Laluan tanpa "://" ialah fail dalam app pemain (samp-cef: cef/assets), fasa C3
bool can_open(const std::string &address)
{
    static const char *const good[] = {"http://", "https://", "data:", "about:blank"};
    for (const char *start : good)
    {
        size_t i = 0;
        while (start[i] && i < address.size() && (address[i] | (start[i] >= 'a' ? 0x20 : 0)) == start[i])
            ++i;
        if (!start[i])
            return true;
    }
    return false;
}

// Alamat untuk platform, dan halaman kembali ke keadaan belum dimuat
std::string going_to(Page &page, const std::string &address)
{
    page.loaded = page.failed = false;
    page.waiting.clear();
    page_asks_no_more(page.number);
    page.refused = !can_open(address);
    if (!page.refused)
        return address;
    mc_samp_log("cef: page %u cannot open %.200s: http:// and https:// only", (unsigned)page.id, address.c_str());
    return "about:blank";
}

// Yang paling depan dalam barisan memegang input. Halaman yang tersorok atau gagal dimuat dilangkau: pemain tak tersekat di depan skrin kosong
void update_focus()
{
    int now = 0;
    for (const uint32_t id : Focus)
    {
        const Page *page = find(id);
        if (page && !page->hidden && !page->failed)
        {
            now = page->number;
            break;
        }
    }
    if (now == Holder)
        return;
    if (Holder && find_number(Holder))
        mc_web_command(MC_WEB_FOCUS, Holder, 0, nullptr);
    Holder = now;
    if (now)
        mc_web_command(MC_WEB_FOCUS, now, 1, nullptr);
    mcsamp::extension_holds_input(now != 0);
}

void focus(uint32_t id, bool on)
{
    const auto at = std::find(Focus.begin(), Focus.end(), id);
    if (on && at == Focus.end() && find(id))
        Focus.push_back(id);
    else if (!on && at != Focus.end())
        Focus.erase(at);
    update_focus();
}

void hide(uint32_t id, bool on)
{
    Page *page = find(id);
    if (!page || page->hidden == on)
        return;
    page->hidden = on;
    mc_web_command(MC_WEB_SHOW, page->number, !on, nullptr);
    update_focus();
}

bool take_away(uint32_t id)
{
    Page *page = find(id);
    if (!page)
        return false;
    const int number = page->number;
    Pages.erase(Pages.begin() + (page - Pages.data()));
    page_asks_no_more(number);
    mc_web_command(MC_WEB_CLOSE, number, 0, nullptr);
    return true;
}

void close(uint32_t id)
{
    if (take_away(id))
        focus(id, false);
}

// Id yang sudah ada: halaman lama diganti, dan tempatnya dalam barisan fokus kekal kalau yang baru pun mahu fokus
void open(uint32_t id, bool hidden, bool focused, const std::string &address)
{
    take_away(id);
    if (Pages.size() >= MostPages)
    {
        mc_samp_log("cef: page %u not opened, there are %u already", (unsigned)id, (unsigned)Pages.size());
        return;
    }
    mc_samp_log("cef: page %u opens %.300s%s%s", (unsigned)id, address.c_str(), hidden ? ", hidden" : "", focused ? ", focused" : "");
    Page page;
    page.id = id;
    page.number = ++LastNumber;
    page.hidden = hidden;
    const std::string where = going_to(page, address);
    Pages.push_back(page);
    mc_web_command(MC_WEB_OPEN, page.number, 0, where.c_str());
    if (!hidden)
        mc_web_command(MC_WEB_SHOW, page.number, 1, nullptr);
    focus(id, focused);
}

void load(uint32_t id, const std::string &address)
{
    Page *page = find(id);
    if (!page)
        return;
    mc_samp_log("cef: page %u goes to %.300s", (unsigned)id, address.c_str());
    mc_web_command(MC_WEB_LOAD, page->number, 0, going_to(*page, address).c_str());
    update_focus();
}

std::string call(const std::string &name, const std::string &values)
{
    return "window.__mcCef&&__mcCef(" + script_text(name) + ",[" + values + "])";
}

void event(Reader &reader)
{
    const std::string name = reader.text8();
    std::string values;
    const int count = reader.u8();
    for (int i = 0; i < count; ++i)
    {
        if (i)
            values += ',';
        switch (reader.u8())
        {
        case CefText: values += script_text(reader.text16()); break;
        case CefInteger: values += std::to_string(reader.i32()); break;
        case CefReal: values += script_number(reader.f32()); break;
        default: return;
        }
    }
    if (!reader.ok())
        return;
    const std::string script = call(name, values);
    for (Page &page : Pages)
    {
        if (page.loaded)
            mc_web_command(MC_WEB_SCRIPT, page.number, 0, script.c_str());
        else if (page.waiting.size() < MostWaiting)
            page.waiting.push_back(script);
    }
}

void message(uint8_t what, Reader &reader)
{
    if (what == CefEvent)
        return event(reader);
    const uint32_t id = reader.u32();
    switch (what)
    {
    case CefOpen:
    {
        const uint8_t flags = reader.u8();
        const std::string address = reader.text16();
        if (reader.ok())
            open(id, flags & 1, flags & 2, address);
        break;
    }
    case CefClose:
        if (reader.ok())
            close(id);
        break;
    case CefLoad:
    {
        const std::string address = reader.text16();
        if (reader.ok())
            load(id, address);
        break;
    }
    case CefHide:
    case CefFocus:
    case CefKeys:
    case CefTools:
    {
        const bool on = reader.u8() != 0;
        Page *page = find(id);
        if (!reader.ok() || !page)
            break;
        if (what == CefHide)
            hide(id, on);
        else if (what == CefFocus)
            focus(id, on);
        else if (what == CefKeys)
            page->hears_keys = on;
        else
            mc_web_command(MC_WEB_TOOLS, page->number, on, nullptr);
        break;
    }
    default:
        mc_samp_log("cef: message %u for page %u is not ready yet", (unsigned)what, (unsigned)id);  // C4: objek
        break;
    }
}

// Kekunci untuk halaman yang mendengar tanpa memegang input. Yang memegangnya menerima papan kekunci sebenar; semasa chat, dialog atau menu GTA
// tiada halaman yang mendengar. Lepas sentiasa menyusul tekannya
void key(const mcsamp::ExtensionKey &k)
{
    if (k.scancode >= Pressed.size() || (k.down ? Covered || mc_samp_panel_open() : !Pressed[k.scancode]))
        return;
    Pressed[k.scancode] = k.down;
    const PageKey named = page_key(k);
    if (!named.number)
        return;
    std::string script;
    for (const Page &page : Pages)
    {
        if (!page.hears_keys || !page.loaded)
            continue;
        if (script.empty())
            script = "window.__mcCef&&__mcCef.key(" + std::to_string(k.down) + ',' + script_text(named.key) + ',' + script_text(named.code) + ',' +
                     std::to_string(named.number) + ',' + std::to_string(k.held) + ',' + std::to_string(k.repeat) + ')';
        mc_web_command(MC_WEB_SCRIPT, page.number, 0, script.c_str());
    }
}

void tell_volume(const Page &page)
{
    char script[64];
    snprintf(script, sizeof(script), "window.__mcCef&&__mcCef.volume(%d/100)", Volume);
    mc_web_command(MC_WEB_SCRIPT, page.number, 0, script);
}

// samp-cef: kuat bunyi halaman = kuat bunyi kesan dalam menu GTA
void follow_volume()
{
    const int now = (int)std::lround(std::min(std::max(mcsamp::game::effects_volume(), 0.0f), 1.0f) * 100.0f);
    if (now == Volume)
        return;
    Volume = now;
    mc_samp_log("cef: the pages play at %d%%, like the effects of GTA", now);
    for (const Page &page : Pages)
        tell_volume(page);
}

void page_loaded(Page &page, int status)
{
    if (page.refused)
        status = 0;
    mc_samp_log("cef: page %u loaded, status %d", (unsigned)page.id, status);
    page.loaded = true;
    page.failed = status == 0;
    std::vector<std::string> waiting;
    waiting.swap(page.waiting);
    for (const std::string &script : waiting)
        mc_web_command(MC_WEB_SCRIPT, page.number, 0, script.c_str());
    update_focus();
    Writer out(CefSystem, CefLoaded);
    out.u32(page.id);
    out.i32(status);
    send(out);
}

void page_said(Page &page, const std::string &text)
{
    const size_t first = text.find('\n'), second = first == std::string::npos ? first : text.find('\n', first + 1);
    if (second == std::string::npos)
        return;
    const std::string kind = text.substr(0, first), name = text.substr(first + 1, second - first - 1), rest = text.substr(second + 1);
    const uint32_t id = page.id;
    if (kind == "emit")
    {
        if (client_event(name, rest))
            return;
        if (name.size() > LongestName || rest.size() > LongestArguments)
        {
            mc_samp_log("cef: page %u sent an event that is too long (%u + %u bytes), thrown away", (unsigned)id, (unsigned)name.size(),
                        (unsigned)rest.size());
            return;
        }
        Writer out(CefSystem, CefSaid);
        out.u32(id);
        out.text8(name);
        out.text16(rest);
        send(out);
    }
    else if (kind == "hide")
        hide(id, name == "1");
    else if (kind == "focus")
        focus(id, name == "1");
    else if (kind == "error")
        mc_samp_log("cef: page %u: %.300s", (unsigned)id, rest.c_str());
    else if (kind == "ask")
        page_asks(page.number, name, rest);
    else if (kind == "start")  // cef.js baru: muatan pertama, atau halaman sendiri membuka alamat lain
    {
        page_asks_no_more(page.number);
        if (Volume != 100)
            tell_volume(page);
    }
}

void frame()
{
    std::deque<Report> now;
    {
        const std::lock_guard<std::mutex> hold(Lock);
        now.swap(Reports);
    }
    for (const Report &r : now)
        if (Page *page = find_number(r.page))
            r.loaded ? page_loaded(*page, r.status) : page_said(*page, r.message);
    if (Pages.empty())
        return;
    follow_volume();
    client_events_frame();
}

void server_gone()
{
    if (!Pages.empty())
        mc_samp_log("cef: the server is gone, %u pages closed", (unsigned)Pages.size());
    Focus.clear();
    update_focus();
    while (!Pages.empty())
        take_away(Pages.back().id);
    client_events_stop();
}

void menu(bool open)
{
    Covered = open;
    mc_web_command(MC_WEB_SHOW_ALL, 0, !open, nullptr);
}

void report(Report r)
{
    const std::lock_guard<std::mutex> hold(Lock);
    if (Reports.size() < 1024)
        Reports.push_back(std::move(r));
}
}  // namespace

extern "C" void mc_web_loaded(int page, int status)
{
    report(Report{page, true, status, {}});
}

extern "C" void mc_web_said(int page, const char *message)
{
    if (message)
        report(Report{page, false, 0, message});
}

namespace malaycity
{
void event_to_pages(const char *name, const std::string &values)
{
    const std::string script = call(name, values);
    for (const Page &page : Pages)
        if (page.loaded)
            mc_web_command(MC_WEB_SCRIPT, page.number, 0, script.c_str());
}

const System &cef_system()
{
    static const System system = {CefSystem, "cef", message, frame, server_gone, menu, key, questions_ui};
    return system;
}
}  // namespace malaycity
