// C++17, source/malaycity/core/systems.cpp, semua platform. Lihat systems.h.
#include "systems.h"

#include "mc_malaycity.h"
#include "mc_samp.h"

namespace
{
using namespace malaycity;

enum CoreMessage : uint8_t
{
    Greeting = 1,  // dari plugin: u16 versi protokol, u32 sistem yang hidup di server
    Answer = 1     // ke plugin: u16 versi protokol, u8 platform, u16 nombor build, u32 sistem yang app ada
};
constexpr uint16_t ProtocolVersion = 1;

int Platform, Build;
bool Greeted;

const System *const Systems[] = {&cef_system()};

void greeting(Reader &reader)
{
    const uint16_t version = reader.u16();
    const uint32_t wanted = reader.u32();
    if (!reader.ok())
        return;
    uint32_t bits = 0;
    for (const System *s : Systems)
        bits |= 1u << s->number;
    Greeted = true;
    mc_samp_log("server plugin malaycity: protocol %u, systems %X, we have %X", (unsigned)version, (unsigned)wanted, (unsigned)bits);
    Writer answer(CoreSystem, Answer);
    answer.u16(ProtocolVersion);
    answer.u8((uint8_t)Platform);
    answer.u16((uint16_t)Build);
    answer.u32(bits);
    send(answer);
}

void message(const unsigned char *data, size_t size)
{
    Reader reader(data, size);
    const uint8_t number = reader.u8(), what = reader.u8();
    if (!reader.ok())
        return;
    if (number == CoreSystem && what == Greeting)
        return greeting(reader);
    for (const System *s : Systems)
        if (s->number == number && Greeted)
            s->message(what, reader);
}

void frame()
{
    for (const System *s : Systems)
        s->frame();
}

void server_gone(bool connected)
{
    Greeted = Greeted && connected;  // gmx: plugin yang sama menyapa sekali lagi
    for (const System *s : Systems)
        s->server_gone();
}

void menu(bool open)
{
    for (const System *s : Systems)
        s->menu(open);
}

void key(const mcsamp::ExtensionKey &k)
{
    for (const System *s : Systems)
        s->key(k);
}

bool ui(const char *event, const std::string &args)
{
    bool used = false;
    for (const System *s : Systems)
        used = s->ui(event, args) || used;
    return used;
}
}  // namespace

namespace malaycity
{
bool send(Writer &message)
{
    return Greeted && mcsamp::extension_send(message.bytes().data(), message.bytes().size());
}
}  // namespace malaycity

extern "C" void mc_malaycity_start(int platform, int build)
{
    Platform = platform;
    Build = build;
    if (mc_samp_active())
        mcsamp::extension_set(mcsamp::Extension{message, frame, server_gone, menu, key, ui});
}
