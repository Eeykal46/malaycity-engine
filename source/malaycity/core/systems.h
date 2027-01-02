// C++17, source/malaycity/core/systems.h, semua platform.
// Sistem MALAYCITY dalam app. Setiap satu duduk dalam foldernya sendiri dan bercakap dengan pasangannya dalam plugin server
// (server/plugin/<nama yang sama>) lewat mesej bernombor; teras (systems.cpp) yang mengurus sapaan plugin dan RPC.
// Buang satu sistem = padam dua folder tu dan satu baris dalam systems.cpp + component.cpp.
#pragma once

#include "extension.h"
#include "message.h"

#include <cstdint>
#include <string>

namespace malaycity
{
enum SystemNumber : uint8_t  // bait pertama setiap mesej; sama dengan server/plugin/core/plugin.h
{
    CoreSystem = 0,
    CefSystem = 1
};

// Semuanya dalam thread game
struct System
{
    SystemNumber number;
    const char *name;
    void (*message)(uint8_t message, Reader &reader);
    void (*frame)();
    void (*server_gone)();     // sambungan putus atau gamemode dimulakan semula: semuanya dibuang
    void (*menu)(bool open);   // menu GTA
    void (*key)(const mcsamp::ExtensionKey &key);                    // papan kekunci, panel kekunci telefon
    bool (*ui)(const std::string &event, const std::string &args);  // dari mcui; false = bukan untuk sistem ni
};

const System &cef_system();

// Ke plugin. Server yang tak pernah menyapa tak menerima apa-apa
bool send(Writer &message);
}  // namespace malaycity
