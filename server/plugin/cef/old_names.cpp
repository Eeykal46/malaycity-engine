// C++17, server/plugin/cef/old_names.cpp, plugin server open.mp. Lihat old_names.h.
#include "old_names.h"

#include "messages.h"

#include <set>
#include <unordered_map>

namespace malaycity
{
namespace
{
Host *Server;
std::unordered_map<int, std::set<uint32_t>> Open;  // pemain -> halaman yang dibuka dengan CefCreateBrowser

bool has(const IPawnScript &script, const char *name)
{
    int index;
    return script.FindPublic(name, &index) == AMX_ERR_NONE;
}

Writer to_page(CefToApp message, cell page)
{
    Writer out(CefSystem, message);
    out.u32((uint32_t)page);
    return out;
}

cell send(cell player, Writer message)
{
    Server->send((int)player, message);
    return 1;
}

cell focus(cell player, cell page, bool on)
{
    Writer out = to_page(CefFocus, page);
    out.u8(on);
    return send(player, out);
}

cell close(cell player, cell page)
{
    const auto pages = Open.find((int)player);
    if (pages != Open.end())
        pages->second.erase((uint32_t)page);
    return send(player, to_page(CefClose, page));
}

cell AMX_NATIVE_CALL create_browser(AMX *amx, const cell *params)  // (playerid, browserid, url[], transparent)
{
    const Arguments a(*Server, amx, params);
    Writer out = to_page(CefOpen, a.number(2));
    out.u8(a.number(4) ? 0 : 2);  // lutsinar = HUD, sentuhan ke game; selain tu ia memegang input
    out.text16(Server->from_script(a.text(3)));
    if (Server->app((int)a.number(1)).state != App::Nobody)
        Open[(int)a.number(1)].insert((uint32_t)a.number(2));
    return send(a.number(1), out);
}

cell AMX_NATIVE_CALL emit_event(AMX *amx, const cell *params)  // (playerid, browserid, event[], args[])
{
    const Arguments a(*Server, amx, params);
    Writer out(CefSystem, CefEvent);
    out.text8("__cef_" + Server->from_script(a.text(3)));
    out.u8(1);
    out.u8(CefText);
    out.text16(std::to_string(a.number(2)) + "|" + Server->from_script(a.text(4)));
    return send(a.number(1), out);
}

cell AMX_NATIVE_CALL destroy_browser(AMX *amx, const cell *params)  // (playerid, browserid)
{
    const Arguments a(*Server, amx, params);
    return close(a.number(1), a.number(2));
}

cell AMX_NATIVE_CALL destroy_all_browsers(AMX *amx, const cell *params)  // (playerid)
{
    const cell player = Arguments(*Server, amx, params).number(1);
    const std::set<uint32_t> pages = Open[(int)player];
    for (const uint32_t page : pages)
        close(player, (cell)page);
    return 1;
}

cell AMX_NATIVE_CALL set_browser_touchable(AMX *amx, const cell *params)  // (playerid, browserid, touchable)
{
    const Arguments a(*Server, amx, params);
    return focus(a.number(1), a.number(2), a.number(3) != 0);
}

cell AMX_NATIVE_CALL bring_to_front(AMX *amx, const cell *params)  // (playerid, browserid)
{
    const Arguments a(*Server, amx, params);
    return focus(a.number(1), a.number(2), true);
}

cell AMX_NATIVE_CALL navigate(AMX *amx, const cell *params)  // (playerid, browserid, url[])
{
    const Arguments a(*Server, amx, params);
    Writer out = to_page(CefLoad, a.number(2));
    out.text16(Server->from_script(a.text(3)));
    return send(a.number(1), out);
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
    const bool phone = Server->app(player).platform != App::Pc, with_cef_inc = has(script, "OnCefIn_Internal");
    if (with_cef_inc && !phone)
        return false;
    if (with_cef_inc || has(script, "CEF_OnCefEvent"))
        script.Call("OnCefEvent", DefaultReturnValue_True, player, 255, StringView("__cef_ready"), StringView("{}"));
    else
        script.Call("OnCefPlatformDetected", DefaultReturnValue_True, player, phone ? 1 : 2);
    return with_cef_inc;
}

void old_player_left(int player)
{
    Open.erase(player);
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
