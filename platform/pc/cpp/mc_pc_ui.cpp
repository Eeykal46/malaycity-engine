// C++, platform/pc/cpp/mc_pc_ui.cpp, Windows (PC). Lapisan UI dalam game (HTML source/ui/mcui).
// Fasa P1: belum ada paparan, event hanya dicatat dalam log. Fasa P3 ganti fail ni dengan WebView2 (halaman yang sama dengan telefon).
#include "mc_microphone.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <SDL.h>

#include <mutex>
#include <set>
#include <string>

extern "C" void mc_ui_send(const char *ev, const char *json)
{
    // setiap jenis event sekali sahaja: ada yang dihantar setiap frame
    static std::mutex lock;
    static std::set<std::string> seen;
    if (!ev)
        return;
    std::lock_guard<std::mutex> k(lock);
    if (seen.insert(ev).second)
        mc_log("UI (not on PC yet): %s %.120s", ev, json ? json : "");
}

extern "C" void mc_ui_show(int)
{
}

// Skrin PC tiada takuk
extern "C" float mc_samp_platform_side_inset(void)
{
    return 0.0f;
}

extern "C" void mc_audio_device_opened(void)
{
    mc_log("audio output: %s", SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?");
}

// Mikrofon (voice chat): Windows tak bertanya kepada app desktop; suisnya dalam Settings > Privacy > Microphone. Peranti dibuka oleh
// platform/shared/microphone/mc_microphone_sdl.c.
extern "C" int mc_microphone_present(void)
{
    return SDL_WasInit(SDL_INIT_AUDIO) && SDL_GetNumAudioDevices(1) != 0;
}

extern "C" int mc_microphone_permission(void)
{
    return mc_microphone_present() ? MC_MICROPHONE_ALLOWED : MC_MICROPHONE_NONE;
}

extern "C" void mc_microphone_ask(void)
{
}
