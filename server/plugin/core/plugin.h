// C++17, server/plugin/core/plugin.h, plugin server open.mp.
// Satu plugin, banyak sistem (cef, kemudian cinema, clothes, ...). Teras (component.cpp) bercakap dengan open.mp dan dengan app setiap pemain;
// sistem hanya nampak fail ni. Suis setiap sistem dalam config.json: "malaycity": {"cef": true}.
#pragma once

#include "message.h"

#include <sdk.hpp>

#include <Server/Components/Pawn/pawn.hpp>

#include <string>
#include <vector>

namespace malaycity
{
constexpr uint16_t ProtocolVersion = 1;

enum SystemNumber : uint8_t  // bait pertama setiap mesej; sama dengan source/malaycity/core/systems.h
{
    CoreSystem = 0,
    CefSystem = 1
};

// App MALAYCITY seorang pemain
struct App
{
    enum State : uint8_t
    {
        Nobody,
        Greeted,  // kita sudah menyapa, app belum menjawab
        Ready,
        Missing   // tiada jawapan: SA-MP PC asal, atau app lama. Masih boleh jadi Ready
    };
    enum Platform : uint8_t
    {
        Android = 1,
        IPhone = 2,
        Pc = 3
    };
    State state = Nobody;
    TimePoint greeted{};
    uint8_t platform = 0;
    uint16_t build = 0;
    uint32_t systems = 0;  // bit nombor sistem yang app tu ada
};

class System;

// Yang teras sediakan untuk sistem. Semuanya thread server
class Host
{
public:
    virtual ~Host() = default;

    // Ke app seorang pemain. Yang dihantar semasa app belum menjawab sapaan tetap dihantar; pemain tanpa app: dibuang
    virtual void send(int player, Writer &message) = 0;
    virtual const App &app(int player) const = 0;
    bool has(int player, const System &system) const;

    // Semua skrip yang sedang jalan, gamemode dahulu
    virtual std::vector<IPawnScript *> scripts() const = 0;
    virtual IPawnScript *script(AMX *amx) const = 0;

    // Teks skrip (kod halaman dalam config.json) <-> UTF-8
    virtual std::string from_script(const std::string &text) const = 0;
    virtual std::string to_script(const std::string &utf8) const = 0;

    virtual void log(LogLevel level, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;
};

class System
{
public:
    virtual ~System() = default;

    virtual SystemNumber number() const = 0;
    virtual const char *name() const = 0;                  // nama suis dalam config.json
    virtual const AMX_NATIVE_INFO *natives() const = 0;    // berakhir dengan {nullptr, nullptr}

    virtual void start(Host &host) = 0;
    virtual void player_answered(int player, bool has_app) = 0;  // app menjawab, atau tiada jawapan (sekali)
    virtual void player_left(int player) = 0;
    virtual void message(int player, uint8_t message, Reader &reader) = 0;
    virtual void script_gone(AMX *amx) = 0;
};

inline bool Host::has(int player, const System &system) const
{
    const App &a = app(player);
    return a.state == App::Ready && a.systems >> system.number() & 1;
}

// Hujah satu native. Hujah pertama ialah nombor 1, macam params[1]
class Arguments
{
public:
    Arguments(const Host &host, AMX *amx, const cell *params) : script_(host.script(amx)), params_(params) {}

    int count() const { return (int)(params_[0] / (cell)sizeof(cell)); }
    cell number(int i) const { return i <= count() ? params_[i] : 0; }
    float real(int i) const
    {
        cell value = number(i);
        return amx_ctof(value);
    }
    std::string text(int i) const;  // bait asal skrip
    cell *address(int i) const;     // hujah rujukan, termasuk setiap hujah "..."; null = alamat rosak

private:
    IPawnScript *script_;
    const cell *params_;
};
}  // namespace malaycity
