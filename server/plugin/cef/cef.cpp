// C++17, server/plugin/cef/cef.cpp, plugin server open.mp. Lihat cef.h.
// Nama dan kelakuan fungsi = samp-cef (server/include/cef.inc), ditulis sendiri. Skrip yang sudah dikompil dengan cef.inc asal pun jalan: AMX mencari
// native ikut nama.
#include "cef.h"

#include "messages.h"
#include "old_names.h"

#include <unordered_map>

namespace malaycity
{
namespace
{
class Cef;
Cef *Running;  // native AMX ialah fungsi biasa: satu plugin, satu sistem CEF

// Yang datang dari app pemain tak dipercayai
constexpr size_t LongestName = 128, LongestArguments = 16 * 1024;
constexpr unsigned MostEvents = 200;  // setiap pemain setiap saat

class Cef final : public System
{
public:
    Cef() { Running = this; }
    ~Cef() override { Running = nullptr; }

    SystemNumber number() const override { return CefSystem; }
    const char *name() const override { return "cef"; }
    const AMX_NATIVE_INFO *natives() const override;
    void start(Host &host) override
    {
        host_ = &host;
        old_names_start(host);
    }

    void player_answered(int player, bool has_app) override
    {
        for (IPawnScript *script : host_->scripts())
            if (!has_app || !old_player_answered(*script, player))
                script->Call("OnCefInitialize", DefaultReturnValue_True, player, (int)has_app);
    }

    void player_left(int player) override
    {
        rates_.erase(player);
        old_player_left(player);
    }

    void script_gone(AMX *amx) override
    {
        for (auto at = subscriptions_.begin(); at != subscriptions_.end();)
            at = at->second.script == amx ? subscriptions_.erase(at) : std::next(at);
    }

    void message(int player, uint8_t message, Reader &reader) override
    {
        if (flood(player))
            return;
        const uint32_t page = reader.u32();
        if (message == CefLoaded)
        {
            const int32_t status = reader.i32();
            if (reader.ok())
                for (IPawnScript *script : host_->scripts())
                    script->Call("OnCefBrowserCreated", DefaultReturnValue_True, player, (int)page, (int)status);
        }
        else if (message == CefSaid)
        {
            const std::string event = reader.text8(), arguments = reader.text16();
            if (reader.ok() && event.size() <= LongestName && arguments.size() <= LongestArguments && !old_event(player, event, arguments))
                said(player, event, arguments);
        }
    }

    // ---- dari skrip

    void subscribe(AMX *amx, const std::string &event, const std::string &callback)
    {
        subscriptions_[host_->from_script(event)] = Subscription{amx, callback};
    }

    bool emit(const Arguments &a)
    {
        const int values = a.count() - 2;
        if (values < 0 || values % 2 || values / 2 > 255)
        {
            host_->log(LogLevel::Warning, "cef_emit_event: every value needs CEFSTR, CEFINT or CEFFLOAT");
            return false;
        }
        Writer message(CefSystem, CefEvent);
        message.text8(host_->from_script(a.text(2)));
        message.u8((uint8_t)(values / 2));
        for (int i = 3; i <= a.count(); i += 2)
        {
            const cell *const kind = a.address(i), *const value = a.address(i + 1);
            if (!kind || !value)
                return false;
            message.u8((uint8_t)*kind);
            switch (*kind)
            {
            case CefText: message.text16(host_->from_script(a.text(i + 1))); break;
            case CefInteger: message.i32(*value); break;
            case CefReal:
            {
                cell bits = *value;
                message.f32(amx_ctof(bits));
                break;
            }
            default:
                host_->log(LogLevel::Warning, "cef_emit_event: value %d has no type, use CEFSTR, CEFINT or CEFFLOAT", (i - 1) / 2);
                return false;
            }
        }
        host_->send((int)a.number(1), message);
        return true;
    }

    Host &host() { return *host_; }

private:
    struct Subscription
    {
        AMX *script;
        std::string callback;
    };
    struct Rate
    {
        TimePoint since{};
        unsigned events = 0;
    };

    void said(int player, const std::string &event, const std::string &arguments)
    {
        const auto found = subscriptions_.find(event);
        if (found == subscriptions_.end())
            return;
        if (IPawnScript *const script = host_->script(found->second.script))
        {
            const std::string text = host_->to_script(arguments);
            script->Call(found->second.callback, DefaultReturnValue_True, player, StringView(text));
        }
    }

    bool flood(int player)
    {
        Rate &rate = rates_[player];
        const TimePoint now = Time::now();
        if (now - rate.since >= Seconds(1))
        {
            if (rate.events > MostEvents)
                host_->log(LogLevel::Warning, "player %d sent %u CEF messages in one second, %u were thrown away", player, rate.events,
                           rate.events - MostEvents);
            rate.since = now;
            rate.events = 0;
        }
        return ++rate.events > MostEvents;
    }

    Host *host_ = nullptr;
    std::unordered_map<std::string, Subscription> subscriptions_;  // satu callback setiap event, yang terakhir menang
    std::unordered_map<int, Rate> rates_;
};

// Fungsi PAWN. Macam samp-cef, hampir semuanya pulangkan 1 walaupun pemain tiada app
namespace pawn
{
Arguments arguments(AMX *amx, const cell *params)
{
    return Arguments(Running->host(), amx, params);
}

// Mesej yang bermula dengan nombor halaman (hujah kedua)
Writer to_page(CefToApp message, const Arguments &a)
{
    Writer out(CefSystem, message);
    out.u32((uint32_t)a.number(2));
    return out;
}

cell send(const Arguments &a, Writer message)
{
    Running->host().send((int)a.number(1), message);
    return 1;
}

std::string address(const Arguments &a, int i)
{
    return Running->host().from_script(a.text(i));
}

cell AMX_NATIVE_CALL create_browser(AMX *amx, const cell *params)  // (player_id, browser_id, url[], hidden, focused)
{
    const Arguments a = arguments(amx, params);
    Writer out = to_page(CefOpen, a);
    out.u8((uint8_t)((a.number(4) != 0) | (a.number(5) != 0) << 1));
    out.text16(address(a, 3));
    return send(a, out);
}

cell AMX_NATIVE_CALL create_ext_browser(AMX *amx, const cell *params)  // (player_id, browser_id, texture[], url[], scale)
{
    const Arguments a = arguments(amx, params);
    Writer out = to_page(CefOpenOnObject, a);
    out.text8(a.text(3));
    out.text16(address(a, 4));
    out.i32(a.number(5));
    return send(a, out);
}

cell AMX_NATIVE_CALL destroy_browser(AMX *amx, const cell *params)  // (player_id, browser_id)
{
    const Arguments a = arguments(amx, params);
    return send(a, to_page(CefClose, a));
}

cell AMX_NATIVE_CALL load_url(AMX *amx, const cell *params)  // (player_id, browser_id, url[])
{
    const Arguments a = arguments(amx, params);
    Writer out = to_page(CefLoad, a);
    out.text16(address(a, 3));
    return send(a, out);
}

template <CefToApp Message>
cell AMX_NATIVE_CALL set_switch(AMX *amx, const cell *params)  // (player_id, browser_id, bool)
{
    const Arguments a = arguments(amx, params);
    Writer out = to_page(Message, a);
    out.u8(a.number(3) != 0);
    return send(a, out);
}

template <CefToApp Message>
cell AMX_NATIVE_CALL set_object(AMX *amx, const cell *params)  // (player_id, browser_id, object_id)
{
    const Arguments a = arguments(amx, params);
    Writer out = to_page(Message, a);
    out.i32(a.number(3));
    return send(a, out);
}

cell AMX_NATIVE_CALL set_audio_settings(AMX *amx, const cell *params)  // (player_id, browser_id, Float:max_distance, Float:reference_distance)
{
    const Arguments a = arguments(amx, params);
    Writer out = to_page(CefSound, a);
    out.f32(a.real(3));
    out.f32(a.real(4));
    return send(a, out);
}

cell AMX_NATIVE_CALL emit_event(AMX *amx, const cell *params)  // (player_id, event[], {CEF_ValueType, value}...)
{
    return Running->emit(arguments(amx, params));
}

cell AMX_NATIVE_CALL subscribe(AMX *amx, const cell *params)  // (event[], callback[])
{
    const Arguments a = arguments(amx, params);
    Running->subscribe(amx, a.text(1), a.text(2));
    return 1;
}

cell AMX_NATIVE_CALL player_has_plugin(AMX *amx, const cell *params)  // (player_id)
{
    return Running->host().has((int)arguments(amx, params).number(1), *Running);
}

// cef.inc asal memanggilnya dalam OnPlayerConnect / OnPlayerDisconnect supaya plugin tahu IP pemain. Kita kenal pemain terus dari server
cell AMX_NATIVE_CALL nothing_to_do(AMX *, const cell *)
{
    return 1;
}
}  // namespace pawn

const AMX_NATIVE_INFO *Cef::natives() const
{
    static const std::vector<AMX_NATIVE_INFO> list = [] {
        std::vector<AMX_NATIVE_INFO> all = {
            {"cef_create_browser", pawn::create_browser},
            {"cef_destroy_browser", pawn::destroy_browser},
            {"cef_hide_browser", pawn::set_switch<CefHide>},
            {"cef_focus_browser", pawn::set_switch<CefFocus>},
            {"cef_load_url", pawn::load_url},
            {"cef_emit_event", pawn::emit_event},
            {"cef_subscribe", pawn::subscribe},
            {"cef_player_has_plugin", pawn::player_has_plugin},
            {"cef_always_listen_keys", pawn::set_switch<CefKeys>},
            {"cef_toggle_dev_tools", pawn::set_switch<CefTools>},
            {"cef_create_ext_browser", pawn::create_ext_browser},
            {"cef_append_to_object", pawn::set_object<CefAttach>},
            {"cef_remove_from_object", pawn::set_object<CefDetach>},
            {"cef_set_audio_settings", pawn::set_audio_settings},
            {"cef_on_player_connect", pawn::nothing_to_do},
            {"cef_on_player_disconnect", pawn::nothing_to_do},
        };
        all.insert(all.end(), old_natives().begin(), old_natives().end());
        all.push_back({nullptr, nullptr});
        return all;
    }();
    return list.data();
}
}  // namespace

std::unique_ptr<System> make_cef()
{
    return std::make_unique<Cef>();
}
}  // namespace malaycity
