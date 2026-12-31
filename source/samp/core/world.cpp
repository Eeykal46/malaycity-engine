// C++, source/samp/core/world.cpp, semua platform.
// S11a dunia + teks skrin ikut server. Rujukan:
// - R5 (sumber dibina semula github dashr9230/sa-mp, baca sahaja): net/netrpc.cpp WorldTime (jam ditahan), SetTimeEx
//   (jam GTA + jam ditahan), Weather (pNetGame->SetWeather + CGame::SetWorldWeather: jam hidup = cuaca beransur,
//   jam mati = terus), scriptrpc.cpp widescreen (opcode SWITCH_WIDESCREEN), ScrDisplayGameText (gaya, masa, panjang
//   1..200) + game/game.cpp DisplayGameText (CLEAR_PRINTS, aksara kawalan -> ruang, CMessages::AddBigMessage baris =
//   gaya), EnableClock (jam HUD + masa berjalan);
// - client Android lama samp/net/netrpc.cpp ToggleClock (1 = masa berjalan; 0 = tahan pada jam GTA sekarang),
//   scriptrpc.cpp ScrShowGameText (panjang 0..200) + game/game.cpp DisplayGameText (gaya 0..7 sahaja: AddBigMessage
//   tak semak julat baris);
// - open.mp NetCode core.hpp: SetPlayerTime u8 jam u8 minit, TogglePlayerClock u8, SetPlayerWeather u8,
//   ToggleWidescreen u8, SendGameText u32 gaya + u32 masa + str32 teks.
#include "world.h"

#include "game.h"
#include "gta_text.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "text.h"

#include <cstdio>
#include <string>

namespace mcsamp
{
namespace
{
constexpr int MaxGameText = 200;     // R5 + client lama: teks lebih panjang diabaikan
constexpr int GameTextStyles = 8;    // baris mesej besar GTA mudah alih (BIG_MESSAGE_COMPLETE .. BIG_MESSAGE_8)
constexpr unsigned MaxLogs = 40;     // setiap jenis: server boleh hantar GameText / masa kerap (meter laju, jam)

uint8_t WorldHour = 12, WorldMinute = 0;
bool HoldTime = true;
bool ClockOn = false;     // TogglePlayerClock 1
bool Widescreen = false;
uint8_t Weather = 0;
unsigned TimeLogs, ClockLogs, WeatherLogs, TextLogs;

bool log_ok(unsigned &count, const char *what)
{
    if (count < MaxLogs)
    {
        count++;
        return true;
    }
    if (count == MaxLogs)
    {
        count++;
        mc_samp_log("%s: more than %u messages this session, not logged any more", what, MaxLogs);
    }
    return false;
}

void rpc_world_time(RPCParameters *r)
{
    READ_RPC(r);
    uint8_t hour = 0;
    bs.Read(hour);
    WorldHour = (uint8_t)(hour % 24);  // jam sahaja: minit kekal (SA-MP PC)
    if (log_ok(TimeLogs, "WorldTime / SetPlayerTime"))
        mc_samp_log("WorldTime: world hour %u", (unsigned)hour);
}

// SetPlayerTime: jam GTA terus + jam yang ditahan (R5 SetTimeEx). Jam hidup: masa terus berjalan dari sini.
void rpc_set_time(RPCParameters *r)
{
    READ_RPC(r);
    uint8_t hour = 0, minute = 0;
    bs.Read(hour);
    bs.Read(minute);
    WorldHour = (uint8_t)(hour % 24);
    WorldMinute = (uint8_t)(minute % 60);
    game::world_time(WorldHour, WorldMinute);
    if (log_ok(TimeLogs, "WorldTime / SetPlayerTime"))
        mc_samp_log("SetPlayerTime: %02u:%02u (%s)", (unsigned)WorldHour, (unsigned)WorldMinute,
                    HoldTime ? "held, clock off" : "clock on, time passes from here");
}

// TogglePlayerClock: 1 = jam HUD nampak + masa berjalan 1 minit / saat; 0 = jam tersorok + masa ditahan pada jam GTA
// sekarang (client lama ToggleClock)
void rpc_toggle_clock(RPCParameters *r)
{
    READ_RPC(r);
    uint8_t on = 0;
    bs.Read(on);
    ClockOn = on != 0;
    HoldTime = !ClockOn;
    if (!ClockOn)
        game::world_time_now(&WorldHour, &WorldMinute);
    if (log_ok(ClockLogs, "TogglePlayerClock"))
    {
        if (ClockOn)
            mc_samp_log("TogglePlayerClock: on (HUD clock shown, time passes 1 minute per second)");
        else
            mc_samp_log("TogglePlayerClock: off (HUD clock hidden, time held at %02u:%02u)", (unsigned)WorldHour,
                        (unsigned)WorldMinute);
    }
}

// SetPlayerWeather: jam mati = cuaca terus; jam hidup = beransur (R5 SetWorldWeather, wiki SA-MP)
void rpc_weather(RPCParameters *r)
{
    READ_RPC(r);
    uint8_t id = 0;
    bs.Read(id);
    Weather = id;
    game::world_weather(id, HoldTime);
    if (log_ok(WeatherLogs, "SetPlayerWeather"))
        mc_samp_log("SetPlayerWeather: %u, %s", (unsigned)id, HoldTime ? "now (clock off)" : "gradually (clock on)");
}

void rpc_widescreen(RPCParameters *r)
{
    READ_RPC(r);
    uint8_t on = 0;
    bs.Read(on);
    Widescreen = on != 0;
    game::widescreen(Widescreen);
    mc_samp_log("ToggleWidescreen: %s", Widescreen ? "on (black bars, GTA HUD hidden)" : "off");
}

void rpc_game_text(RPCParameters *r)
{
    READ_RPC(r);
    int32_t style = 0, time = 0, length = 0;
    bs.Read(style);
    bs.Read(time);
    bs.Read(length);
    if (length < 1 || length > MaxGameText)
    {
        if (log_ok(TextLogs, "GameText"))
            mc_samp_log("GameText ignored: text %d chars (SA-MP shows 1 to %d)", (int)length, MaxGameText);
        return;
    }
    char text[MaxGameText + 1] = {};
    bs.Read(text, (unsigned)length);
    text[length] = 0;
    if (style < 0 || style >= GameTextStyles)
    {
        if (log_ok(TextLogs, "GameText"))
            mc_samp_log("GameText ignored: style %d (GTA has styles 0-%d)", (int)style, GameTextStyles - 1);
        return;
    }
    const std::string shown = gta_screen_text(text, MaxGameText);
    game::game_text(shown.c_str(), time, style);
    if (log_ok(TextLogs, "GameText"))
        mc_samp_log("GameText: style %d, %d ms: \"%s\"%s", (int)style, (int)time, utf8_cp1252(shown.c_str(), 255).c_str(),
                    shown == text ? "" : " (cleaned like the old client)");
}
}  // namespace

void register_world_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_WorldTime, rpc_world_time);
    k->RegisterAsRemoteProcedureCall(&RPC_SetTimeEx, rpc_set_time);
    k->RegisterAsRemoteProcedureCall(&RPC_ToggleClock, rpc_toggle_clock);
    k->RegisterAsRemoteProcedureCall(&RPC_Weather, rpc_weather);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrToggleWidescreen, rpc_widescreen);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrDisplayGameText, rpc_game_text);
}

void world_init_game(uint8_t hour, uint8_t weather)
{
    WorldHour = (uint8_t)(hour % 24);
    WorldMinute = 0;
    HoldTime = true;
    ClockOn = false;
    Weather = weather;
    game::world_weather(weather, true);
    mc_samp_log("world follows InitGame: hour %u:00 held (HUD clock hidden), weather %u now", (unsigned)WorldHour,
                (unsigned)weather);
}

void world_restart()
{
    WorldHour = 12;
    WorldMinute = 0;
    HoldTime = true;
    ClockOn = false;
    if (Widescreen)
    {
        Widescreen = false;
        game::widescreen(false);
        mc_samp_log("ToggleWidescreen: off (server restarting)");
    }
}

void world_reset()
{
    world_restart();
    TimeLogs = ClockLogs = WeatherLogs = TextLogs = 0;
}

uint8_t world_hour()
{
    return WorldHour;
}

uint8_t world_minute()
{
    return WorldMinute;
}

bool hold_time()
{
    return HoldTime;
}

bool clock_shown()
{
    const State k = state();
    return ClockOn || (k != State::Connected && k != State::Restarting);
}
}  // namespace mcsamp
