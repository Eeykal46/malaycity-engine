// C++17, source/malaycity/cef/cef.cpp, semua platform.
// Halaman web dari server. Kelakuan = samp-cef (docs/PELAN_MALAYCITY.md bahagian 10): nombor halaman dipilih oleh skrip, satu halaman
// memegang input dan yang lain beratur, event server sampai ke semua halaman. Platform yang memapar halaman: mc_web.h.
#include "../core/systems.h"
#include "messages.h"

#include "extension.h"
#include "mc_samp.h"
#include "mc_web.h"

#include <algorithm>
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
    std::vector<std::string> waiting;  // event yang sampai sebelum halaman siap (samp-cef membuangnya)
};

constexpr size_t MostPages = 32, MostWaiting = 64;
constexpr size_t LongestName = 128, LongestArguments = 16 * 1024;  // had plugin

std::vector<Page> Pages;
std::deque<uint32_t> Focus;  // yang mahu memegang input, ikut giliran
int Holder;                  // nombor halaman yang platform tahu memegang input, 0 = tiada
int LastNumber;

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

// Rentetan JavaScript. U+2028 dan U+2029 ialah akhir baris bagi WebView lama
std::string quoted(const std::string &text)
{
    std::string out = "\"";
    for (size_t i = 0; i < text.size(); ++i)
    {
        const unsigned char c = (unsigned char)text[i];
        if (c == '"' || c == '\\')
            (out += '\\') += (char)c;
        else if (c < 0x20 || c == '<')
        {
            char code[8];
            snprintf(code, sizeof(code), "\\u%04x", c);
            out += code;
        }
        else if (text.compare(i, 3, "\xE2\x80\xA8") == 0 || text.compare(i, 3, "\xE2\x80\xA9") == 0)
        {
            out += (unsigned char)text[i + 2] == 0xA8 ? "\\u2028" : "\\u2029";
            i += 2;
        }
        else
            out += (char)c;
    }
    return out + '"';
}

// Nombor perpuluhan paling pendek yang balik kepada float yang sama: 0.1, bukan 0.100000001
std::string real(float value)
{
    if (value != value)
        return "NaN";
    if (value - value != 0.0f)
        return value > 0 ? "Infinity" : "-Infinity";
    char text[32];
    for (int digits = 6; digits <= 9; ++digits)
    {
        snprintf(text, sizeof(text), "%.*g", digits, (double)value);
        if (strtof(text, nullptr) == value)
            break;
    }
    return text;
}

void event(Reader &reader)
{
    std::string script = "window.__mcCef&&__mcCef(" + quoted(reader.text8()) + ",[";
    const int count = reader.u8();
    for (int i = 0; i < count; ++i)
    {
        if (i)
            script += ',';
        switch (reader.u8())
        {
        case CefText: script += quoted(reader.text16()); break;
        case CefInteger: script += std::to_string(reader.i32()); break;
        case CefReal: script += real(reader.f32()); break;
        default: return;
        }
    }
    script += "])";
    if (!reader.ok())
        return;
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
    {
        const bool on = reader.u8() != 0;
        if (reader.ok())
            what == CefHide ? hide(id, on) : focus(id, on);
        break;
    }
    default:
        mc_samp_log("cef: message %u for page %u is not ready yet", (unsigned)what, (unsigned)id);  // C2: kekunci, dev tools. C4: objek
        break;
    }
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
}

void server_gone()
{
    if (!Pages.empty())
        mc_samp_log("cef: the server is gone, %u pages closed", (unsigned)Pages.size());
    Focus.clear();
    update_focus();
    while (!Pages.empty())
        take_away(Pages.back().id);
}

void menu(bool open)
{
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
const System &cef_system()
{
    static const System system = {CefSystem, "cef", message, frame, server_gone, menu};
    return system;
}
}  // namespace malaycity
