// C++, source/samp/game_mobile/world_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S11a jambatan dunia + teks skrin (game.h bahagian S11a, teras world.cpp). Tiada hook, GTA dipanggil ikut nama:
//   masa: CClock::SetGameClock (badan arahan skrip 00C0 SET_TIME_OF_DAY, R5 CGame::SetWorldTime);
//   cuaca: CWeather::ForceWeatherNow / ForceWeather (badan 01B6 / 01B5; R5 SetWorldWeather tulis tiga jenis cuaca bila
//          jam mati, jenis paksa sahaja bila jam hidup);
//   skrin lebar: TheCamera.SetWideScreenOn / Off (badan 02A3 SWITCH_WIDESCREEN, opcode R5 + client lama);
//   GameText: CMessages::ClearMessages(false) (badan 00BE CLEAR_PRINTS, R5 text_clear_all) + CMessages::AddBigMessage
//             (R5 0x69F2B0, client lama 0x66C150). AddBigMessage simpan penunjuk teks, jadi penimbal statik (R5
//             szGameTextMessage); CLEAR_PRINTS dulu = satu mesej sahaja pada satu masa.
//   jam HUD: pintu #42 CWidgetPlayerInfo (sprintf "%02d:%02d") -> mc_samp_clock_text: teks kosong bila jam SA-MP tersorok
//            (R5 CGame::EnableClock kosongkan rentetan format jam; GTA mudah alih sprintf terus, tiada rentetan global).
#include "../core/game.h"
#include "../core/network.h"
#include "../core/world.h"
#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Core/Camera.h"
#include "Code/Core/Clock.h"
#include "Code/Renderer/font.h"
#include "Code/Renderer/weather.h"
#include "Code/Text/messages.h"

namespace
{
GxtChar GameTextBuffer[512];  // CMessages::AddBigMessage simpan penunjuk ni sampai mesej tamat
}  // namespace

namespace mcsamp
{
namespace game
{
void world_time(uint8_t hour, uint8_t minute)
{
    CClock::SetGameClock(hour, minute, 0);
}

void world_time_now(uint8_t *hour, uint8_t *minute)
{
    *hour = CClock::GetGameClockHours();
    *minute = CClock::GetGameClockMinutes();
}

void world_weather(uint8_t id, bool now)
{
    if (now)
        CWeather::ForceWeatherNow(id);
    else
        CWeather::ForceWeather(id);
}

void widescreen(bool on)
{
    if (on)
        TheCamera.SetWideScreenOn();
    else
        TheCamera.SetWideScreenOff();
}

void game_text(const char *text, int32_t time_ms, int style)
{
    if (style < 0 || style >= NUM_BIG_MESSAGE_ROWS)  // teras dah semak; AddBigMessage tak semak baris
        return;
    size_t i = 0;
    for (; text && text[i] && i + 1 < sizeof(GameTextBuffer) / sizeof(GameTextBuffer[0]); i++)
        GameTextBuffer[i] = (uint8_t)text[i];  // bait cp1252 0..255 (AsciiToGxtChar ikut tanda char platform)
    GameTextBuffer[i] = 0;
    CMessages::ClearMessages(false);
    CMessages::AddBigMessage(GameTextBuffer, (UInt32)(time_ms > 0 ? time_ms : 0), (UInt16)style);
}
}  // namespace game
}  // namespace mcsamp

// Pintu lampu isyarat (CTrafficLights). GTA kira warna dari masa sejak game dimulakan, jadi setiap pemain nampak warna lain.
// SA-MP PC tulis jam server (RPC 60) ke jam GTA; di sini hanya kitaran lampu ikut jam server (16.4 s satu kitaran macam PC;
// mudah alih asal 32.8 s). Client Android lama guna jam telefon untuk sebab yang sama.
extern "C" unsigned int mc_samp_traffic_time(unsigned int cycle_time)
{
    return mc_samp_active() ? (mcsamp::server_clock() & 16383u) : cycle_time;
}

extern "C" void mc_samp_clock_text(char *text)
{
    if (mc_samp_active() && text && (!mcsamp::clock_shown() || mc_samp_hud_hidden(MC_HUD_CLOCK)))
        text[0] = 0;  // PrintString teks kosong = tiada apa dilukis
}
