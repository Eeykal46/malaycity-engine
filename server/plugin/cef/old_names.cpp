// C++17, server/plugin/cef/old_names.cpp, plugin server open.mp. Lihat old_names.h.
#include "old_names.h"

#include "messages.h"

#include <algorithm>
#include <unordered_map>

namespace malaycity
{
namespace
{
Host *Server;

// App memberi input kepada satu halaman sahaja, yang lain beratur. App Android lama memberi sentuhan kepada yang paling depan: barisan app disusun
// ikut tu, yang paling depan dahulu
struct OldPage
{
    uint32_t number;
    bool touchable;
};
struct Pages
{
    std::vector<OldPage> open;    // yang dibuka dengan CefCreateBrowser, yang paling depan di hujung
    std::vector<uint32_t> queue;  // barisan yang app sudah diberitahu
};
std::unordered_map<int, Pages> Players;

bool has(const IPawnScript &script, const char *name)
{
    int index;
    return script.FindPublic(name, &index) == AMX_ERR_NONE;
}

Writer to_page(CefToApp message, uint32_t page)
{
    Writer out(CefSystem, message);
    out.u32(page);
    return out;
}

void focus(int player, uint32_t page, bool on)
{
    Writer out = to_page(CefFocus, page);
    out.u8(on);
    Server->send(player, out);
}

void arrange(int player)
{
    Pages &pages = Players[player];
    std::vector<uint32_t> wanted;
    for (size_t i = pages.open.size(); i--;)
        if (pages.open[i].touchable)
            wanted.push_back(pages.open[i].number);
    const size_t same = (size_t)(std::mismatch(wanted.begin(), wanted.begin() + (ptrdiff_t)std::min(wanted.size(), pages.queue.size()), pages.queue.begin()).first - wanted.begin());
    for (size_t i = same; i < pages.queue.size(); ++i)
        focus(player, pages.queue[i], false);
    for (size_t i = same; i < wanted.size(); ++i)
        focus(player, wanted[i], true);
    pages.queue = wanted;
}

OldPage *find(int player, uint32_t page)
{
    for (OldPage &p : Players[player].open)
        if (p.number == page)
            return &p;
    return nullptr;
}

void forget(int player, uint32_t page)
{
    Pages &pages = Players[player];
    pages.open.erase(std::remove_if(pages.open.begin(), pages.open.end(), [&](const OldPage &p) { return p.number == page; }), pages.open.end());
    pages.queue.erase(std::remove(pages.queue.begin(), pages.queue.end(), page), pages.queue.end());
}

void close(int player, uint32_t page)
{
    forget(player, page);
    Writer out = to_page(CefClose, page);
    Server->send(player, out);
}

// Hujah satu fungsi lama; tiada pemain = tiada apa yang perlu dibuat
struct Call : Arguments
{
    Call(AMX *amx, const cell *params) : Arguments(*Server, amx, params), player((int)number(1)), page((uint32_t)number(2)), here(Server->app(player).state != App::Nobody) {}
    std::string utf8(int i) const { return Server->from_script(text(i)); }

    const int player;
    const uint32_t page;
    const bool here;
};

cell AMX_NATIVE_CALL create_browser(AMX *amx, const cell *params)  // (playerid, browserid, url[], transparent)
{
    const Call c(amx, params);
    if (!c.here)
        return 1;
    forget(c.player, c.page);
    Writer out = to_page(CefOpen, c.page);
    out.u8(0);
    out.text16(c.utf8(3));
    Server->send(c.player, out);
    Players[c.player].open.push_back({c.page, c.number(4) == 0});  // lutsinar = HUD, sentuhan ke game
    arrange(c.player);
    return 1;
}

cell AMX_NATIVE_CALL emit_event(AMX *amx, const cell *params)  // (playerid, browserid, event[], args[])
{
    const Call c(amx, params);
    Writer out(CefSystem, CefEvent);
    out.text8("__cef_" + c.utf8(3));
    out.u8(1);
    out.u8(CefText);
    out.text16(std::to_string(c.number(2)) + "|" + c.utf8(4));
    Server->send(c.player, out);
    return 1;
}

cell AMX_NATIVE_CALL destroy_browser(AMX *amx, const cell *params)  // (playerid, browserid)
{
    const Call c(amx, params);
    if (c.here)
        close(c.player, c.page);
    return 1;
}

cell AMX_NATIVE_CALL destroy_all_browsers(AMX *amx, const cell *params)  // (playerid)
{
    const Call c(amx, params);
    if (c.here)
        for (const OldPage &p : std::vector<OldPage>(Players[c.player].open))
            close(c.player, p.number);
    return 1;
}

cell AMX_NATIVE_CALL set_browser_touchable(AMX *amx, const cell *params)  // (playerid, browserid, touchable)
{
    const Call c(amx, params);
    if (!c.here)
        return 1;
    const bool on = c.number(3) != 0;
    if (OldPage *const page = find(c.player, c.page))
    {
        page->touchable = on;
        arrange(c.player);
    }
    focus(c.player, c.page, on);  // juga halaman yang melepaskannya sendiri (cef.set_focus), dan yang dibuka dengan cef_create_browser
    return 1;
}

cell AMX_NATIVE_CALL bring_to_front(AMX *amx, const cell *params)  // (playerid, browserid)
{
    const Call c(amx, params);
    if (!c.here)
        return 1;
    std::vector<OldPage> &open = Players[c.player].open;
    const auto at = std::find_if(open.begin(), open.end(), [&](const OldPage &p) { return p.number == c.page; });
    if (at == open.end())
        focus(c.player, c.page, true);
    else
    {
        std::rotate(at, at + 1, open.end());
        arrange(c.player);
    }
    return 1;
}

cell AMX_NATIVE_CALL navigate(AMX *amx, const cell *params)  // (playerid, browserid, url[])
{
    const Call c(amx, params);
    Writer out = to_page(CefLoad, c.page);
    out.text16(c.utf8(3));
    Server->send(c.player, out);
    return 1;
}

// Yang skrip lama tahu: 1 telefon, 2 PC, 0 tiada app
int platform(int player)
{
    const App &app = Server->app(player);
    return app.state != App::Ready ? 0 : app.platform == App::Pc ? 2 : 1;
}

cell AMX_NATIVE_CALL get_platform(AMX *amx, const cell *params)  // (playerid)
{
    return platform((int)Arguments(*Server, amx, params).number(1));
}

cell AMX_NATIVE_CALL attach_to_object(AMX *, const cell *)  // (playerid, browserid, textureName[])
{
    static bool told;
    if (!told)
        Server->log(LogLevel::Warning, "CefAttachToObject: pages on objects are not ready yet");  // fasa C4
    told = true;
    return 0;
}
}  // namespace

const std::vector<AMX_NATIVE_INFO> &old_natives()
{
    static const std::vector<AMX_NATIVE_INFO> list = {
        {"CefCreateBrowser", create_browser},
        {"CefEmitEvent", emit_event},
        {"CefDestroyBrowser", destroy_browser},
        {"CefDestroyAllBrowsers", destroy_all_browsers},
        {"CefSetBrowserTouchable", set_browser_touchable},
        {"CefNavigate", navigate},
        {"CefBringToFront", bring_to_front},
        {"CefAttachToObject", attach_to_object},
        {"CEF_GetPlatform", get_platform},
    };
    return list;
}

void old_names_start(Host &host)
{
    Server = &host;
}

// eeykal46.inc sendiri yang memanggil OnCefPlatformDetected, jadi tiga jenis skrip:
//   include tu dengan cef.inc (ada OnCefIn_Internal)   PC dikenal dari OnCefInitialize, telefon dari "__cef_ready" app Android lama (halaman 255)
//   include tu tanpa cef.inc (ada CEF_OnCefEvent)      "__cef_ready" sahaja
//   tanpa include tu                                   kita yang memanggilnya
bool old_player_answered(IPawnScript &script, int player)
{
    const bool with_cef_inc = has(script, "OnCefIn_Internal");
    if (with_cef_inc && platform(player) == 2)
        return false;
    if (with_cef_inc || has(script, "CEF_OnCefEvent"))
        script.Call("OnCefEvent", DefaultReturnValue_True, player, 255, StringView("__cef_ready"), StringView("{}"));
    else
        script.Call("OnCefPlatformDetected", DefaultReturnValue_True, player, platform(player));
    return with_cef_inc;
}

void old_player_left(int player)
{
    Players.erase(player);
}

bool old_event(int player, const std::string &event, const std::string &arguments)
{
    if (event != "__cef_in")
        return false;
    const std::string text = Server->to_script(arguments);
    const size_t first = text.find('|'), second = first == std::string::npos ? first : text.find('|', first + 1);
    if (second == std::string::npos)
        return false;
    const std::string name = text.substr(first + 1, second - first - 1), values = text.substr(second + 1);
    bool heard = false;
    for (IPawnScript *script : Server->scripts())
        if (has(*script, "OnCefEvent"))
        {
            heard = true;
            script->Call("OnCefEvent", DefaultReturnValue_True, player, atoi(text.c_str()), StringView(name), StringView(values));
        }
    return heard;
}
}  // namespace malaycity
