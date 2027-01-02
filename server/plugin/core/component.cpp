// C++17, server/plugin/core/component.cpp, plugin server open.mp: components/malaycity.dll (Windows) atau malaycity.so (Linux), 32-bit.
// Pintu masuk plugin. Bercakap dengan app MALAYCITY lewat satu nombor RPC (message.h) dalam sambungan SA-MP yang sedia ada: tiada port lain, tiada
// alamat memori server. Plugin menyapa dahulu, app menjawab; app tak pernah menghantar apa-apa kepada server yang tak menyapa.
#include "plugin.h"
#include "text.h"

#include "../cef/cef.h"

#include <bitstream.hpp>

#include <array>
#include <cstdarg>
#include <memory>

namespace malaycity
{
namespace
{
enum CoreMessage : uint8_t
{
    Greeting = 1,  // ke app: u16 versi protokol, u32 sistem yang hidup
    Answer = 1     // dari app: u16 versi protokol, u8 platform, u16 nombor build, u32 sistem yang app ada
};

// App yang menjawab selepas ni dilaporkan sebagai tiada dahulu (samp-cef: 5 saat juga)
constexpr Seconds AnswerTime(5);
// Saluran tersusun sendiri: page yang besar tak menahan chat dan dialog server
constexpr int Channel = 7;

const char *platform_name(uint8_t platform)
{
    static const char *const names[] = {"unknown", "Android", "iPhone", "PC"};
    return names[platform < 4 ? platform : 0];
}
}  // namespace

std::string Arguments::text(int i) const
{
    cell *source = address(i);
    int length = 0;
    if (!source || script_->StrLen(source, &length) != AMX_ERR_NONE || length <= 0)
        return {};
    std::string out((size_t)length + 1, '\0');
    if (script_->GetString(&out[0], source, false, out.size()) != AMX_ERR_NONE)
        return {};
    out.resize((size_t)length);
    return out;
}

cell *Arguments::address(int i) const
{
    cell *at = nullptr;
    return script_ && i <= count() && script_->GetAddr(params_[i], &at) == AMX_ERR_NONE ? at : nullptr;
}

class Component final : public IComponent,
                        public Host,
                        public PawnEventHandler,
                        public PlayerConnectEventHandler,
                        public CoreEventHandler,
                        public SingleNetworkInEventHandler
{
public:
    PROVIDE_UID(0x4D434553594E4331);

    Component()
    {
        systems_.emplace_back(make_cef());
    }

    ~Component()
    {
        if (pawn_)
            pawn_->getEventDispatcher().removeEventHandler(this);
        if (!listening_)
            return;
        core_->removePerRPCInEventHandler<MessageRpc>(this);
        core_->getPlayers().getPlayerConnectDispatcher().removeEventHandler(this);
        core_->getEventDispatcher().removeEventHandler(this);
    }

    // ---- open.mp

    StringView componentName() const override { return "MALAYCITY"; }
    SemanticVersion componentVersion() const override { return SemanticVersion(1, 0, 0, 0); }

    void provideConfiguration(ILogger &, IEarlyConfig &config, bool defaults) override
    {
        for (const auto &system : systems_)
            if (defaults || config.getType(key(*system)) == ConfigOptionType_None)
                config.setBool(key(*system), true);
        if (defaults || config.getType("malaycity.code_page") == ConfigOptionType_None)
            config.setInt("malaycity.code_page", WindowsWest);
    }

    void onLoad(ICore *core) override
    {
        core_ = core;
        if (core_->getNetworkBitStreamVersion() != NetworkBitStream::Version)
        {
            log(LogLevel::Error, "this server needs a newer malaycity plugin (message reader %d, the plugin has %d)", core_->getNetworkBitStreamVersion(),
                (int)NetworkBitStream::Version);
            systems_.clear();
            return;
        }
        IConfig &config = core_->getConfig();
        for (auto at = systems_.begin(); at != systems_.end();)
        {
            const bool *on = config.getBool(key(**at));
            const bool off = on && !*on;
            log(LogLevel::Message, "%s: %s", (*at)->name(), off ? "off" : "on");
            at = off ? systems_.erase(at) : at + 1;
        }
        const int *page = config.getInt("malaycity.code_page");
        if (page && code_page_known(*page))
            code_page_ = *page;
        else if (page)
            log(LogLevel::Warning, "malaycity.code_page %d is not known (1251, 1252 or 65001), 1252 is used", *page);
        listening_ = true;
        core_->getEventDispatcher().addEventHandler(this);
        core_->getPlayers().getPlayerConnectDispatcher().addEventHandler(this);
    }

    void onInit(IComponentList *components) override
    {
        pawn_ = components->queryComponent<IPawnComponent>();
        if (pawn_)
            pawn_->getEventDispatcher().addEventHandler(this);
        else
            log(LogLevel::Warning, "the Pawn component is not loaded: no script can use this plugin");
        if (listening_)
            core_->addPerRPCInEventHandler<MessageRpc>(this);
        for (const auto &system : systems_)
            system->start(*this);
    }

    void onFree(IComponent *component) override
    {
        if (component == pawn_)
            pawn_ = nullptr;
    }

    void free() override { delete this; }

    // Gamemode dimulakan semula: app membuang semuanya sendiri bila server memberitahunya, dan onPlayerClientInit datang lagi selepas ini
    void reset() override
    {
        for (size_t i = 0; i < apps_.size(); ++i)
            forget((int)i);
    }

    void onTick(Microseconds, TimePoint now) override
    {
        if (!waiting_ || now - checked_ < Milliseconds(200))
            return;
        checked_ = now;
        waiting_ = false;
        for (size_t i = 0; i < apps_.size(); ++i)
        {
            if (apps_[i].state != App::Greeted)
                continue;
            if (now - apps_[i].greeted < AnswerTime)
            {
                waiting_ = true;
                continue;
            }
            apps_[i].state = App::Missing;
            for (const auto &system : systems_)
                system->player_answered((int)i, false);
        }
    }

    // ---- pemain

    void onPlayerClientInit(IPlayer &player) override  // masuk server, dan sekali lagi selepas gamemode dimulakan semula
    {
        if (player.isBot())
            return;
        App &app = apps_[(size_t)player.getID()];
        app = App();
        app.state = App::Greeted;
        app.greeted = Time::now();
        waiting_ = true;
        Writer greeting(CoreSystem, Greeting);
        greeting.u16(ProtocolVersion);
        greeting.u32(running());
        send(player.getID(), greeting);
    }

    void onPlayerDisconnect(IPlayer &player, PeerDisconnectReason) override
    {
        forget(player.getID());
    }

    bool onReceive(IPlayer &peer, NetworkBitStream &stream) override
    {
        Reader reader(stream.GetData(), (size_t)stream.GetNumberOfBytesUsed());
        const uint8_t number = reader.u8(), message = reader.u8();
        if (!reader.ok())
            return true;
        if (number == CoreSystem)
        {
            if (message == Answer)
                answered(peer.getID(), reader);
            return true;
        }
        for (const auto &system : systems_)
            if (system->number() == number && has(peer.getID(), *system))
                system->message(peer.getID(), message, reader);
        return true;
    }

    // ---- skrip

    void onAmxLoad(IPawnScript &script) override
    {
        for (const auto &system : systems_)
            script.Register(system->natives(), -1);
        loaded_.push_back(script.GetAMX());
    }

    void onAmxUnload(IPawnScript &script) override
    {
        for (const auto &system : systems_)
            system->script_gone(script.GetAMX());
        for (size_t i = loaded_.size(); i--;)
            if (loaded_[i] == script.GetAMX())
                loaded_.erase(loaded_.begin() + (ptrdiff_t)i);
    }

    // ---- Host

    void send(int player, Writer &message) override
    {
        IPlayer *const to = core_->getPlayers().get(player);
        if (!to || player < 0 || player >= (int)apps_.size())
            return;
        const App::State state = apps_[(size_t)player].state;
        if (state == App::Greeted || state == App::Ready)
            to->sendRPC(MessageRpc, Span<uint8_t>(message.bytes().data(), message.bytes().size() * 8), Channel);  // panjang dalam bit
    }

    const App &app(int player) const override
    {
        static const App nobody;
        return player >= 0 && player < (int)apps_.size() ? apps_[(size_t)player] : nobody;
    }

    std::vector<IPawnScript *> scripts() const override
    {
        std::vector<IPawnScript *> out;
        for (AMX *amx : loaded_)
            if (IPawnScript *const script = pawn_ ? pawn_->getScript(amx) : nullptr)
                out.insert(script == pawn_->mainScript() ? out.begin() : out.end(), script);
        return out;
    }

    IPawnScript *script(AMX *amx) const override { return pawn_ ? pawn_->getScript(amx) : nullptr; }

    std::string from_script(const std::string &text) const override { return to_utf8(text, code_page_); }
    std::string to_script(const std::string &utf8) const override { return from_utf8(utf8, code_page_); }

    void log(LogLevel level, const char *format, ...) override
    {
        char text[1024];
        va_list args;
        va_start(args, format);
        vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        core_->logLn(level, "[malaycity] %s", text);
    }

private:
    static std::string key(const System &system) { return std::string("malaycity.") + system.name(); }

    void forget(int player)
    {
        if (apps_[(size_t)player].state != App::Nobody)
            for (const auto &system : systems_)
                system->player_left(player);
        apps_[(size_t)player] = App();
    }

    uint32_t running() const
    {
        uint32_t bits = 0;
        for (const auto &system : systems_)
            bits |= 1u << system->number();
        return bits;
    }

    void answered(int player, Reader &reader)
    {
        App &app = apps_[(size_t)player];
        if (app.state != App::Greeted && app.state != App::Missing)
            return;  // dua kali, atau tak pernah disapa
        const uint16_t version = reader.u16();
        const uint8_t platform = reader.u8();
        const uint16_t build = reader.u16();
        const uint32_t systems = reader.u32();
        if (!reader.ok())
            return;
        app.state = App::Ready;
        app.platform = platform;
        app.build = build;
        app.systems = systems & running();
        log(LogLevel::Message, "player %d has the MALAYCITY app: %s, build %u, protocol %u", player, platform_name(platform), (unsigned)build,
            (unsigned)version);
        for (const auto &system : systems_)
            system->player_answered(player, has(player, *system));
    }

    ICore *core_ = nullptr;
    IPawnComponent *pawn_ = nullptr;
    std::vector<std::unique_ptr<System>> systems_;
    std::array<App, PLAYER_POOL_SIZE> apps_;
    std::vector<AMX *> loaded_;
    TimePoint checked_{};
    int code_page_ = WindowsWest;
    bool listening_ = false, waiting_ = false;
};
}  // namespace malaycity

COMPONENT_ENTRY_POINT()
{
    return new malaycity::Component();
}
