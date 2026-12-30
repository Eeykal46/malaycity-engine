// C++, source/samp/core/crash_trace.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Pengesan crash (crash_trace.h): jejak SA-MP terakhir dalam memori tetap (tiada malloc), ditulis oleh pengendali crash
// platform. Nama RPC dari source/samp/vendor/raknet/SAMP/SAMPRPC.cpp (nama pertama setiap id), id yang tiada di situ ikut
// nama open.mp (Shared/NetCode, contoh 103 ClientCheck).
#include "crash_trace.h"

#include "local_player.h"
#include "mc_samp.h"
#include "network.h"
#include "remote_players.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <unistd.h>

namespace mcsamp
{
namespace
{
struct Event
{
    uint32_t ms;
    uint8_t kind;  // 'R' RPC masuk, 'P' paket masuk
    uint8_t id;
    uint16_t from;  // paket sync: id pemain dalam paket (0xFFFF = tiada)
};
constexpr unsigned EventCount = 48;
constexpr unsigned LogLines = 12, LogLineSize = 200;

Event Events[EventCount];
unsigned EventNext;
char Log[LogLines][LogLineSize];
std::atomic<unsigned> LogNext{0};  // log datang dari beberapa thread (DNS, audio stream S17)
const char *Stage = "app start";
uint32_t Frames;

struct RpcName
{
    uint8_t id;
    const char *name;
};
const RpcName RpcNames[] = {
    {11, "ScrSetPlayerName"}, {12, "ScrSetPlayerPos"}, {13, "ScrSetPlayerPosFindZ"}, {14, "ScrSetPlayerHealth"},
    {15, "ScrTogglePlayerControllable"}, {16, "ScrPlaySound"}, {17, "ScrSetWorldBounds"}, {18, "ScrHaveSomeMoney"},
    {19, "ScrSetPlayerFacingAngle"}, {20, "ScrResetMoney"}, {21, "ScrResetPlayerWeapons"},
    {22, "ScrGivePlayerWeapon"}, {23, "ClickPlayer"}, {24, "VehicleParamsEx"}, {25, "ClientJoin"},
    {26, "EnterVehicle"}, {27, "EnterEditObject"}, {28, "ScrCancelEdit"}, {29, "SetTimeEx"}, {30, "ToggleClock"},
    {32, "WorldPlayerAdd"}, {33, "SetPlayerShopName"}, {34, "SetPlayerSkillLevel"}, {35, "ScrSetPlayerDrunkLevel"},
    {36, "ScrCreate3DTextLabel"}, {37, "DisableCheckpoint"}, {38, "SetRaceCheckpoint"}, {39, "DisableRaceCheckpoint"},
    {40, "GameModeRestart"}, {41, "ScrPlayAudioStream"}, {42, "ScrStopAudioStream"}, {43, "ScrRemoveBuilding"},
    {44, "ScrCreateObject"}, {45, "ScrSetObjectPos"}, {46, "ScrSetObjectRotation"}, {47, "ScrDestroyObject"},
    {48, "SetPlayerVirtualWorld"}, {50, "ServerCommand"}, {52, "Spawn"}, {53, "Death"}, {54, "NPCJoin"},
    {55, "ScrDeathMessage"}, {56, "ScrSetMapIcon"}, {57, "ScrRemoveComponent"}, {58, "ScrUpdate3DTextLabel"},
    {59, "ChatBubble"}, {60, "TimerUpdate"}, {61, "DialogBox"}, {62, "DialogResponse"}, {63, "DestroyPickup"},
    {65, "ScrLinkVehicle"}, {66, "ScrSetPlayerArmour"}, {67, "ScrSetArmedWeapon"}, {68, "ScrSetSpawnInfo"},
    {69, "ScrSetPlayerTeam"}, {70, "ScrPutPlayerInVehicle"}, {71, "ScrRemovePlayerFromVehicle"},
    {72, "ScrSetPlayerColor"}, {73, "ScrDisplayGameText"}, {74, "ScrForceSpawnSelection"},
    {75, "ScrAttachObjectToPlayer"}, {76, "ScrInitMenu"}, {77, "ScrShowMenu"}, {78, "ScrHideMenu"},
    {79, "ScrCreateExplosion"}, {80, "ScrShowNameTag"}, {81, "ScrAttachCameraToObject"}, {82, "ScrInterpolateCamera"},
    {83, "ClickTextDraw"}, {84, "ScrSetObjectMaterial"}, {85, "ScrStopFlashGangZone"},
    {86, "ScrApplyPlayerAnimation"}, {87, "ScrClearPlayerAnimations"}, {88, "ScrSetSpecialAction"},
    {89, "ScrSetFightingStyle"}, {90, "ScrSetPlayerVelocity"}, {91, "ScrSetVehicleVelocity"}, {93, "ClientMessage"},
    {94, "WorldTime"}, {95, "Pickup"}, {96, "ScmEvent"}, {97, "DestroyWeaponPickup"}, {98, "ScrSetVehicleTireStatus"},
    {99, "ScrMoveObject"}, {101, "Chat"}, {102, "SvrStats"}, {103, "ClientCheck"}, {104, "ScrEnableStuntBonus"},
    {105, "ScrTextDrawSetString"}, {106, "DamageVehicle"}, {107, "SetCheckpoint"}, {108, "ScrAddGangZone"},
    {111, "ScrToggleWidescreen"}, {112, "PlayCrimeReport"}, {113, "ScrSetPlayerAttachedObject"},
    {115, "PlayerGiveTakeDamage"}, {116, "EditAttachedObject"}, {117, "EditObject"}, {118, "SetInteriorId"},
    {119, "MapMarker"}, {120, "ScrRemoveGangZone"}, {121, "ScrFlashGangZone"}, {122, "ScrStopObject"},
    {123, "ScrNumberPlate"}, {124, "ScrTogglePlayerSpectating"}, {126, "ScrPlayerSpectatePlayer"},
    {127, "ScrPlayerSpectateVehicle"}, {128, "RequestClass"}, {129, "RequestSpawn"}, {130, "ConnectionRejected"},
    {131, "PickedUpPickup"}, {132, "MenuSelect"}, {133, "ScrSetPlayerWantedLevel"}, {134, "ScrShowTextDraw"},
    {135, "ScrHideTextDraw"}, {136, "VehicleDestroyed"}, {137, "ServerJoin"}, {138, "ServerQuit"}, {139, "InitGame"},
    {140, "MenuQuit"}, {144, "ScrDisableMapIcon"}, {145, "ScrSetWeaponAmmo"}, {146, "ScrSetGravity"},
    {147, "ScrSetVehicleHealth"}, {148, "ScrAttachTrailerToVehicle"}, {149, "ScrDetachTrailerFromVehicle"},
    {152, "Weather"}, {153, "ScrSetPlayerSkin"}, {154, "ExitVehicle"}, {155, "UpdateScoresPingsIPs"},
    {156, "ScrSetInterior"}, {157, "ScrSetCameraPos"}, {158, "ScrSetCameraLookAt"}, {159, "ScrSetVehiclePos"},
    {160, "ScrSetVehicleZAngle"}, {161, "ScrVehicleParams"}, {162, "ScrSetCameraBehindPlayer"},
    {163, "WorldPlayerRemove"}, {164, "WorldVehicleAdd"}, {165, "WorldVehicleRemove"}, {166, "WorldPlayerDeath"},
    {167, "DisableRemoteVehicleCollisions"}, {168, "OnPlayerCameraTarget"}, {169, "ScrSetObjectNoCameraCol"},
    {170, "SetPlayerCameraTargeting"}, {171, "ShowActor"}, {172, "HideActor"}, {173, "ScrApplyActorAnimation"},
    {174, "ScrClearActorAnimations"}, {175, "ScrSetActorFacingAngle"}, {176, "ScrSetActorPos"},
    {177, "GiveDamageActor"}, {178, "ScrSetActorHealth"}, {179, "ModelRequest"}, {181, "RequestDFF"},
    {182, "RequestTXD"}, {183, "ModelUrl"}, {184, "FinishDownload"}, {185, "DownloadCompleted"},
};

uint32_t now_ms()
{
    static const auto start = std::chrono::steady_clock::now();
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start)
        .count();
}

const char *rpc_name(uint8_t id)
{
    for (const RpcName &r : RpcNames)
        if (r.id == id)
            return r.name;
    return "?";
}

const char *packet_name(uint8_t id)
{
    switch (id)
    {
    case 200: return "driver sync";
    case 201: return "RCON command";
    case 203: return "aim sync";
    case 204: return "weapons update";
    case 205: return "stats update";
    case 206: return "bullet sync";
    case 207: return "on-foot sync";
    case 208: return "markers";
    case 209: return "unoccupied sync";
    case 210: return "trailer sync";
    case 211: return "passenger sync";
    case 212: return "spectator sync";
    default: return "RakNet";
    }
}

void add(uint8_t kind, uint8_t id, uint16_t from)
{
    Event &e = Events[EventNext % EventCount];
    e.ms = now_ms();
    e.kind = kind;
    e.id = id;
    e.from = from;
    ++EventNext;
}

// Pengendali isyarat: tulis terus dengan write (tiada stdio / malloc)
void out(int fd, const char *text)
{
    size_t len = strlen(text);
    while (len)
    {
        const ssize_t n = write(fd, text, len);
        if (n <= 0)
            return;
        text += n;
        len -= (size_t)n;
    }
}
}  // namespace

void trace_stage(const char *stage)
{
    Stage = stage;
}

void trace_frame()
{
    ++Frames;
}

void trace_packet(uint8_t id, uint16_t from)
{
    add('P', id, from);
}

void trace_log_line(const char *line)
{
    char *slot = Log[LogNext.fetch_add(1) % LogLines];
    strncpy(slot, line, LogLineSize - 1);
    slot[LogLineSize - 1] = 0;
}
}  // namespace mcsamp

extern "C" void mc_samp_trace_rpc(int id)
{
    mcsamp::add('R', (uint8_t)id, 0xFFFF);
}

extern "C" void mc_samp_crash_report(int fd)
{
    using namespace mcsamp;
    char line[300];
    const uint32_t now = now_ms();
    snprintf(line, sizeof(line), "--- SA-MP at the crash (phase %s, SA-MP %s, frame %u, %.1f s after start)\n",
             MC_SAMP_PHASE, mc_samp_active() ? "ON" : "OFF", (unsigned)Frames, now / 1000.0);
    out(fd, line);
    snprintf(line, sizeof(line), "network %s, my id %u, spawned %s, players streamed %d\n", state_name(state()),
             (unsigned)settings().my_id, local_player_spawned() ? "yes" : "no", remote_streamed_count());
    out(fd, line);
    snprintf(line, sizeof(line), "running: %s\n", Stage ? Stage : "?");
    out(fd, line);
    out(fd, "last RPCs / packets received (oldest first, seconds before the crash):\n");
    const unsigned first = EventNext > EventCount ? EventNext - EventCount : 0;
    for (unsigned i = first; i < EventNext; ++i)
    {
        const Event &e = Events[i % EventCount];
        const double ago = (now - e.ms) / 1000.0;
        if (e.kind == 'R')
            snprintf(line, sizeof(line), "  -%.3f RPC %u %s\n", ago, (unsigned)e.id, rpc_name(e.id));
        else if (e.from != 0xFFFF)
            snprintf(line, sizeof(line), "  -%.3f packet %u %s (player %u)\n", ago, (unsigned)e.id, packet_name(e.id),
                     (unsigned)e.from);
        else
            snprintf(line, sizeof(line), "  -%.3f packet %u %s\n", ago, (unsigned)e.id, packet_name(e.id));
        out(fd, line);
    }
    out(fd, "last SA-MP log lines:\n");
    const unsigned llast = LogNext, lfirst = llast > LogLines ? llast - LogLines : 0;
    for (unsigned i = lfirst; i < llast; ++i)
    {
        out(fd, "  ");
        out(fd, Log[i % LogLines]);
        out(fd, "\n");
    }
    out(fd, "--- end SA-MP\n");
}
