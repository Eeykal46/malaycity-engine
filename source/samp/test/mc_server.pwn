// PAWN, source/samp/test/mc_server.pwn, skrip sampingan (filterscript) open.mp 1.5+ di sebelah mc_test + mc_voice + mc_keys: server ujian satu klik
// (tools/test_server). Pengkompil pawn-lang 3.10.10, include samp-stdlib.
//   /menu  senarai semua ujian: ketik satu = arahan ujian tu dihantar bagi pihak pemain
//   MC_Walker  NPC asli open.mp (NPC_Create): pakej Windows tiada omp-npc.exe, jadi ConnectNPC tak jalan. Rakaman + mod yang sama dengan
//              npc/mc_walk.pwn; arahan dari mc_test.pwn TellWalker (OnWalkerOrder)
//   SVar "mc_menu" = mc_test tak mulakan urutan S2 / S3 sendiri masa spawn
#include <a_samp>

native NPC_Create(const name[]);
native NPC_Destroy(npcid);
native NPC_Spawn(npcid);
native NPC_SetSkin(npcid, skinid);
native bool:NPC_PutInVehicle(npcid, vehicleid, seatid);
native bool:NPC_RemoveFromVehicle(npcid);
native bool:NPC_StartPlayback(npcid, const recordName[], bool:autoUnload = false, Float:startX = 0.0, Float:startY = 0.0, Float:startZ = 0.0, Float:rotX = 0.0, Float:rotY = 0.0, Float:rotZ = 0.0);
native bool:NPC_StopPlayback(npcid);
native NPC_SetSurfingOffsets(npcid, Float:x, Float:y, Float:z);
native NPC_SetSurfingVehicle(npcid, vehicleid);
native NPC_ResetSurfingData(npcid);
forward OnNPCPlaybackEnd(npcid, recordid);
forward OnWalkerOrder(const order[]);
forward OnWalkerSeat(playerid, vehicleid, seatid);
forward WalkerTick();

#define MENU_DIALOG 7700
#define COLOR_MENU 0xFF2E4DFF
#define WALKER_NAME "MC_Walker"
#define NOBODY -1

enum { MODE_WALK, MODE_SHOW, MODE_DRIVE, MODE_SEAT, MODE_LOW }

new Walker = NOBODY, Mode, ModeTick, Seat = -1, bool:LowNext;

// arahan, nama dalam menu
new const Tests[][][] = {
    {"/voicetest", "Voice chat, 12 steps (2 phones)"},
    {"/voicestop", "Voice chat: stop the test"},
    {"/keys", "Keys: shows every key the server sees"},
    {"/home", "Back to Grove Street"},
    {"/bot", "Bot MC_Walker on / off"},
    {"/s2", "S2 Own player: position, skin, health, camera"},
    {"/s3", "S3 Other players"},
    {"/s4", "S4 Chat and chat bubbles"},
    {"/s5", "S5 Wanted, drunk, gravity, animations"},
    {"/s5b", "S5 Special actions: jetpack, dance, drink"},
    {"/s5c", "S5 Weapons and aiming"},
    {"/s6", "S6 Vehicles: enter, drive, leave"},
    {"/s6b", "S6 Other players in vehicles"},
    {"/s6c", "S6 Seat button (G)"},
    {"/s7", "S7 Vehicle doors, lights, damage"},
    {"/s7b", "S7 Trailers and pushed vehicles"},
    {"/s8", "S8 Vehicle mods and mod shop"},
    {"/s8b", "S8 Cuffed passenger"},
    {"/s8c", "S8 Standing on a moving car"},
    {"/s8d", "S8 Drive-by as a passenger"},
    {"/s8e", "S8 Trains"},
    {"/s9a", "S9 Death and explosions"},
    {"/s9b", "S9 Bullets and damage"},
    {"/s9c", "S9 Kill feed"},
    {"/s9d", "S9 Punches and driver drive-by"},
    {"/s9e", "S9 Bullets from other players"},
    {"/s9f", "S9 Rockets, grenades, fire"},
    {"/s9g", "S9 Hunter and Hydra weapons"},
    {"/s9h", "S9 Rhino, fire truck, SWAT"},
    {"/s9i", "S9 Parachute and nitro"},
    {"/s9j", "S9 Hydraulics"},
    {"/s9k", "S9 Stunt bonus and carjack"},
    {"/s9l", "S9 Ghost mode"},
    {"/s10", "S10 Dialogs and player list"},
    {"/s11a", "S11 Game text, clock, weather"},
    {"/s11b", "S11 TextDraws"},
    {"/s11c", "S11 Clickable TextDraws"},
    {"/s11d", "S11 Model previews"},
    {"/s12a", "S12 Objects"},
    {"/s12b", "S12 Attached and moving objects"},
    {"/s12c", "S12 Objects on the body"},
    {"/s12d", "S12 Object textures and colours"},
    {"/s12e", "S12 Text on objects"},
    {"/s12f", "S12 Removed buildings"},
    {"/s13", "S13 Object editor"},
    {"/s14", "S14 Pickups, checkpoints, map"},
    {"/s15", "S15 Gang zones and 3D labels"},
    {"/s16", "S16 Camera and spectating"},
    {"/s17", "S17 Sounds and internet radio"},
    {"/s18", "S18 Actors and server menus"},
    {"/s19", "S19 Client commands, AFK icon"},
    {"/s20", "S20 Settings and /f4"},
    {"/cef", "CEF: a page of the server"},
    {"/cef2", "CEF: HUD, keys, sound, lists, microphone"}
};

ShowMenu(playerid)
{
    new text[2600];
    for (new i = 0; i < sizeof Tests; i++)
    {
        if (i) strcat(text, "\n");
        strcat(text, Tests[i][1]);
    }
    return ShowPlayerDialog(playerid, MENU_DIALOG, DIALOG_STYLE_LIST, "MALAYCITY tests", text, "START", "EXIT");
}

Play(mode, const record[])
{
    Mode = mode;
    ModeTick = GetTickCount();
    if (!NPC_StartPlayback(Walker, record)) printf("[MENU] MC_Walker: recording %s could NOT be played", record);
}

Walk()
{
    NPC_ResetSurfingData(Walker);
    Play(MODE_WALK, "mc_walk");
}

WalkerOn()
{
    Walker = NPC_Create(WALKER_NAME);
    if (Walker < 0 || Walker >= MAX_PLAYERS)
    {
        Walker = NOBODY;
        print("[MENU] MC_Walker could NOT be made (config.json max_bots, or a player has that name)");
        return;
    }
    Seat = -1;
    LowNext = false;
    NPC_Spawn(Walker);
    NPC_SetSkin(Walker, 106);
    SetPlayerColor(Walker, 0x33CCFFFF);
    Walk();
}

WalkerOff()
{
    new npc = Walker;
    Walker = NOBODY;
    NPC_StopPlayback(npc);
    NPC_Destroy(npc);
}

public OnWalkerOrder(const order[])
{
    if (Walker == NOBODY || Seat != -1) return 1;  // dalam kenderaan: rakaman on-foot tak dimain
    if (!strcmp(order, "MC_S9J_LOW")) LowNext = true;  // kerusi pemandu seterusnya = mc_low
    else if (!strcmp(order, "MC_S5B_SHOW")) Play(MODE_SHOW, "mc_show");
    else if (!strcmp(order, "MC_S5C_AIM")) Play(MODE_SHOW, "mc_aim");
    else if (!strcmp(order, "MC_S9I_PARA")) Play(MODE_SHOW, "mc_para");
    else if (!strcmp(order, "MC_S9F_ARMS")) Play(MODE_SHOW, "mc_arms");
    else if (!strcmp(order, "MC_S8C_SURF"))  // main rakaman tak bawa id surf: tetapkan sendiri, Sultan mc_test = kenderaan 2 (make_rec.py)
    {
        Play(MODE_SHOW, "mc_surf");
        NPC_SetSurfingOffsets(Walker, 0.0, -0.3, 1.7);
        NPC_SetSurfingVehicle(Walker, 2);
    }
    return 1;
}

public OnWalkerSeat(playerid, vehicleid, seatid)  // mc_test SeatWalker / UnseatWalker (kerusi -1 = turun); 0 = bukan NPC ni
{
    if (Walker == NOBODY || playerid != Walker) return 0;
    if (seatid == Seat && seatid == -1) return 1;
    NPC_StopPlayback(Walker);
    if (seatid == -1) NPC_RemoveFromVehicle(Walker);
    else NPC_PutInVehicle(Walker, vehicleid, seatid);
    Seat = seatid;
    printf("[MENU] MC_Walker: vehicle %d, seat %d", vehicleid, seatid);
    if (seatid == -1) Walk();
    else if (seatid > 0) Mode = MODE_SEAT;  // penumpang: tiada rakaman, duduk diam
    else if (LowNext)
    {
        LowNext = false;
        Play(MODE_LOW, "mc_low");
    }
    else Play(MODE_DRIVE, "mc_drive");
    return 1;
}

public WalkerTick()  // kenderaan dia dimusnahkan
{
    if (Walker == NOBODY || Seat == -1 || IsPlayerInAnyVehicle(Walker)) return;
    Seat = -1;
    Walk();
}

public OnNPCPlaybackEnd(npcid, recordid)
{
    if (npcid != Walker || GetTickCount() - ModeTick < 1000) return 1;  // rakaman yang baru diganti
    if (Mode == MODE_DRIVE) Play(MODE_DRIVE, "mc_drive");
    else if (Mode == MODE_WALK || Mode == MODE_SHOW) Walk();
    return 1;
}

public OnFilterScriptInit()
{
    SetSVarInt("mc_menu", 1);
    WalkerOn();
    SetTimer("WalkerTick", 500, true);
    printf("[MENU] ready: %d tests in /menu, MC_Walker id %d", sizeof Tests, Walker);
    return 1;
}

public OnFilterScriptExit()
{
    if (Walker != NOBODY) WalkerOff();
    DeleteSVar("mc_menu");
    return 1;
}

public OnPlayerSpawn(playerid)
{
    if (!IsPlayerNPC(playerid)) SendClientMessage(playerid, COLOR_MENU, "Type /menu to choose a test. Voice chat: hold TALK, any time.");
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    if (playerid == Walker) Walker = NOBODY;
    return 1;
}

public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if (dialogid != MENU_DIALOG) return 0;
    if (response && 0 <= listitem < sizeof Tests)
    {
        printf("[MENU] id %d chose %s", playerid, Tests[listitem][0]);
        CallRemoteFunction("OnPlayerCommandText", "is", playerid, Tests[listitem][0]);
    }
    return 1;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/menu", true)) return ShowMenu(playerid);
    if (!strcmp(cmdtext, "/home", true))
    {
        SetPlayerInterior(playerid, 0);
        SetPlayerVirtualWorld(playerid, 0);
        SetPlayerPos(playerid, 2495.0, -1687.0, 13.5);
        SetCameraBehindPlayer(playerid);
        return 1;
    }
    if (!strcmp(cmdtext, "/bot", true))
    {
        if (Walker == NOBODY) WalkerOn();
        else WalkerOff();
        SendClientMessage(playerid, COLOR_MENU, Walker == NOBODY ? "MC_Walker is off: a second phone can join with that name" : "MC_Walker is on");
        return 1;
    }
    return 0;
}
