// C++, source/samp/core/sounds.cpp, semua platform. Lihat sounds.h.
// Rujukan: nota PC sa-engine samp-rs/docs/phase3/m9-notes.md + trace-notes.md (RPC 16 diukur pada samp.dll 0.3.7) dan
// feata-notes.md FEAT-9 (RPC 112), client Android lama game.cpp PlayServerSound + scriptrpc.cpp ScrMcPlayCrimeReport,
// format open.mp Shared/NetCode/core.hpp PlayerPlaySound / PlayCrimeReport.
#include "sounds.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"

#include <cmath>

namespace mcsamp
{
namespace
{
constexpr uint32_t LoadLimitMs = 8000;  // bunyi misi yang tak siap dimuat selama ni dilupakan
constexpr uint32_t HeliOff = 1000, HeliOn = 1001;  // GTA SOUND_DISABLE_HELI_AUDIO / SOUND_ENABLE_HELI_AUDIO

enum class Mission
{
    None,
    Loading,  // PC keadaan 1: 03CF diminta, tunggu 03D0
    Played,   // PC keadaan 2: 03D1 dihantar
};
Mission MissionState = Mission::None;
uint32_t LoadTime;
int32_t MissionId;
bool Track, WeatherMuted, HeliMuted;
unsigned SoundLogs, CrimeLogs;

bool log_ok(unsigned &count)
{
    return ++count <= 200 || count % 100 == 0;
}

// 0: henti semua. PC: 040D bila bunyi misi pernah dimuat, StopSpecialMissionAmbienceTrack, tanda ID 1 dipadam
void stop_all()
{
    if (MissionState != Mission::None)
        game::mission_sound_clear();
    MissionState = Mission::None;
    game::mission_track(0);
    Track = WeatherMuted = false;
}

// PC: 0 henti; 1 senyapkan bunyi cuaca; 2..999 lagu GTA (trek ambien misi); 1000..1999 bunyi sekali 018C di kedudukan
// (0, 0, 0 = di telinga pemain); 2000 ke atas suara / bunyi misi (03CF muat, 03D7 kedudukan, 03D1 main bila siap)
const char *play_sound(uint32_t id, float x, float y, float z)
{
    if (id == 0)
    {
        stop_all();
        return "stop";
    }
    if (id == 1)
    {
        WeatherMuted = true;
        return "wind and city sounds off";
    }
    if (id < 1000)
    {
        Track = true;
        game::mission_track((int32_t)id);
        return "music track";
    }
    if (id < 2000)
    {
        // ada nombor yang mula lagu sampai dihentikan (1187 lagu juruterbang, 1097 lagu anugerah ...: muzik log masuk server biasa) dan
        // 1000 / 1001 = bunyi helikopter mati / hidup: dipulihkan bila putus
        Track = true;
        if (id == HeliOff || id == HeliOn)
            HeliMuted = id == HeliOff;
        game::sound_at((int32_t)id, x, y, z);
        return "sound";
    }
    if (MissionState != Mission::None)
        game::mission_sound_clear();
    MissionState = Mission::None;
    if (id > 0xFFFF)
        return "no such sound, ignored";
    if (!game::mission_sound_load((int32_t)id, x, y, z))
        return "mission sound not in the game data (audio/SFX/SCRIPT.osw), ignored";
    MissionState = Mission::Loading;
    MissionId = (int32_t)id;
    LoadTime = 0;
    return "mission sound, loading";
}

void rpc_play_sound(RPCParameters *r)
{
    READ_RPC(r);
    uint32_t id = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!bs.Read(id) || !bs.Read(x) || !bs.Read(y) || !bs.Read(z))
        return;
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
        x = y = z = 0.0f;
    const char *what = play_sound(id, x, y, z);
    if (log_ok(SoundLogs))
        mc_samp_log("PlayerPlaySound %u at (%.1f, %.1f, %.1f): %s", (unsigned)id, x, y, z, what);
}

// 112: u16 suspek (PC baca, tak guna), u32 dalam kenderaan, u32 model, u32 warna, u32 jenayah, vec3 (open.mp
// PlayCrimeReport). Radio polis GTA sebut kod 10-xx, kawasan, dan kenderaan suspek kalau dia dalam kenderaan.
void rpc_crime_report(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t suspect = 0;
    uint32_t in_vehicle = 0, model = 0, colour = 0, crime = 0;
    game::CrimeReport c;
    if (!bs.Read(suspect) || !bs.Read(in_vehicle) || !bs.Read(model) || !bs.Read(colour) || !bs.Read(crime) ||
        !bs.Read(c.x) || !bs.Read(c.y) || !bs.Read(c.z))
        return;
    const char *result = "ignored (crime must be 2..22)";
    if (crime >= 2 && crime <= 22 && std::isfinite(c.x) && std::isfinite(c.y) && std::isfinite(c.z))
    {
        c.crime = (int32_t)crime;
        if (in_vehicle && model >= 400 && model <= 611)
        {
            c.vehicle_model = (int32_t)model;
            c.vehicle_colour = (uint8_t)colour;
        }
        result = game::crime_report(c) ? "police radio"
                                       : "ignored (no player, or audio/SFX/SCRIPT.osw is not in the game data)";
    }
    if (log_ok(CrimeLogs))
        mc_samp_log("PlayCrimeReport: crime %u at (%.1f, %.1f, %.1f), suspect %u %s %d: %s", (unsigned)crime, c.x, c.y,
                    c.z, (unsigned)suspect, c.vehicle_model ? "in vehicle" : "on foot, vehicle", (int)c.vehicle_model,
                    result);
}

int RpcCrimeReport = 112;  // SAMPRPC.h tiada nama untuk ID ni
}  // namespace

void register_sounds_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrPlaySound, rpc_play_sound);
    k->RegisterAsRemoteProcedureCall(&RpcCrimeReport, rpc_crime_report);
}

void sounds_process(uint32_t now)
{
    if (MissionState != Mission::Loading)
        return;
    if (!LoadTime)
        LoadTime = now ? now : 1;
    if (game::mission_sound_ready())
    {
        game::mission_sound_play();
        MissionState = Mission::Played;
    }
    else if (now - LoadTime > LoadLimitMs)
    {
        game::mission_sound_clear();
        MissionState = Mission::None;
        mc_samp_log("PlayerPlaySound %d: did not load, forgotten", (int)MissionId);
    }
}

void sounds_reset()
{
    if (MissionState != Mission::None || Track || WeatherMuted)
        stop_all();
    if (HeliMuted)
        game::sound_at((int32_t)HeliOn, 0.0f, 0.0f, 0.0f);
    HeliMuted = false;
    SoundLogs = CrimeLogs = 0;
}

bool weather_sounds_muted()
{
    return WeatherMuted;
}
}  // namespace mcsamp
