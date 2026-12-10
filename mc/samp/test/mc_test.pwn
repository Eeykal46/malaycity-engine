// PAWN, mc/samp/test/mc_test.pwn, server SA-MP 0.3.7 atau open.mp (pengkompil pawn-lang 3.10.10, include samp-stdlib).
// Gamemode ujian MALAYCITY Engine: satu skrip untuk semua fasa SA-MP (docs/SAMP_FASA.md). Setiap fasa tambah bahagian
// sendiri di bawah tajuk fasanya; panduan uji: mc/samp/test/<fasa>_PANDUAN.md. Compile di CI (.github/workflows/
// pawn.yml), .amx dalam artifact "amx".
//
// S1: server ujian di laptop (WiFi sama dengan telefon, port 7777). Log konsol server tunjuk "[TEST S1]" untuk setiap
// perkara yang telefon patut terima: masuk/keluar, skor 77, ClientCheck, jam dunia 21 (5 s selepas masuk). gmx:
// taip "gmx" dalam konsol server.
// S2: 3 kelas (kelas 3 sengaja ditolak masa spawn), kamera pilih kelas, lepas spawn pertama urutan automatik setiap
// 5 s (langkah 1-14: pindah, sudut, skin, nyawa, perisai, beku, interior, cari tanah, kamera, SetSpawnInfo +
// SpawnPlayer, mati, ForceClassSelection). Log konsol "[TEST S2] step N: ... (phone: ...)" cakap apa patut nampak.
#include <a_samp>

#define TEST_PHASE "S2"
#define COLOR_TEST 0x33CCFFFF
#define COLOR_OK 0x33FF66FF

// Grove Street, Los Santos: tempat spawn + kamera pilih kelas
#define SPAWN_X 2495.0
#define SPAWN_Y -1687.0
#define SPAWN_Z 13.5

main()
{
    printf("[TEST] MALAYCITY Engine test gamemode, phase %s", TEST_PHASE);
}

// SA-MP 0.3.7: native tak didokumenkan, tiada dalam sesetengah versi a_samp.inc
#if !defined SendClientCheck
native SendClientCheck(playerid, type, memAddr, memOffset, byteCount);
#endif
forward OnClientCheckResponse(playerid, actionid, memaddr, retndata);
forward TestS1Time(playerid);

public OnGameModeInit()
{
    new text[32];
    format(text, sizeof text, "MALAYCITY test %s", TEST_PHASE);
    SetGameModeText(text);
    format(text, sizeof text, "hostname MALAYCITY TEST %s", TEST_PHASE);
    SendRconCommand(text);
    SetWorldTime(12);
    SetWeather(1);
    UsePlayerPedAnims();
    // S2: kelas 1 Grove (106), kelas 2 polis (280) + Desert Eagle 50 butir, kelas 3 Woozie (294) spawn DITOLAK
    AddPlayerClass(106, SPAWN_X, SPAWN_Y, SPAWN_Z, 0.0, 0, 0, 0, 0, 0, 0);
    AddPlayerClass(280, 2488.6, -1666.9, 13.4, 180.0, 24, 50, 0, 0, 0, 0);
    AddPlayerClass(294, SPAWN_X, SPAWN_Y, SPAWN_Z, 0.0, 0, 0, 0, 0, 0, 0);
    return 1;
}

// ---- S1 Sambung ----

public OnPlayerConnect(playerid)
{
    new name[MAX_PLAYER_NAME], version[24], message[144];
    GetPlayerName(playerid, name, sizeof name);
    GetPlayerVersion(playerid, version, sizeof version);
    format(message, sizeof message, "[TEST S1] %s (id %d) joined, client %s", name, playerid, version);
    SendClientMessageToAll(COLOR_TEST, message);
    print(message);
    SetPlayerScore(playerid, 77);                          // telefon: papan skor (tekan pulau) tunjuk skor 77
    SendClientCheck(playerid, 0x48, 0, 0, 2);              // telefon jawab 0: OnClientCheckResponse di bawah
    SetTimerEx("TestS1Time", 5000, false, "i", playerid);   // 5 s lepas masuk: jam dunia jadi 21 (malam)
    return 1;
}

public TestS1Time(playerid)
{
    if (!IsPlayerConnected(playerid))
        return 0;
    SetWorldTime(21);
    printf("[TEST S1] SetWorldTime(21) sent (id %d)", playerid);
    return 1;
}

public OnClientCheckResponse(playerid, actionid, memaddr, retndata)
{
    printf("[TEST S1] ClientCheck reply from id %d: type 0x%x address 0x%x result %d", playerid, actionid, memaddr,
           retndata);
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    printf("[TEST S1] id %d left, reason %d (0 timeout, 1 quit, 2 kick/ban)", playerid, reason);
    return 1;
}

// ---- S2 Spawn + pemain sendiri ----

forward TestS2Step(playerid);

public OnPlayerRequestClass(playerid, classid)
{
    SetPVarInt(playerid, "class", classid);
    SetPlayerPos(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
    SetPlayerFacingAngle(playerid, 0.0);
    SetPlayerCameraPos(playerid, SPAWN_X, SPAWN_Y + 7.0, SPAWN_Z + 1.5);
    SetPlayerCameraLookAt(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
    printf("[TEST S2] OnPlayerRequestClass id %d class %d (phone: island CLASS %02d / 03, character in front of the camera)", playerid,
           classid, classid + 1);
    return 1;
}

public OnPlayerRequestSpawn(playerid)
{
    new class_id = GetPVarInt(playerid, "class");
    if (class_id == 2)
    {
        printf("[TEST S2] OnPlayerRequestSpawn id %d class %d: DENIED on purpose (phone: SPAWN DENIED)", playerid, class_id);
        return 0;
    }
    printf("[TEST S2] OnPlayerRequestSpawn id %d class %d: allowed", playerid, class_id);
    return 1;
}

public OnPlayerSpawn(playerid)
{
    new count = GetPVarInt(playerid, "spawn") + 1, step = GetPVarInt(playerid, "step");
    SetPVarInt(playerid, "spawn", count);
    printf("[TEST S2] OnPlayerSpawn id %d #%d (class %d)", playerid, count, GetPVarInt(playerid, "class"));
    SendClientMessage(playerid, COLOR_OK, "[TEST] spawn OK");
    if (step == 0)
    {
        SetPVarInt(playerid, "step", 1);
        SetTimerEx("TestS2Step", 5000, false, "i", playerid);
        print("[TEST S2] test sequence started: step 1 in 5 s");
    }
    else if (step == 15)
    {
        SetPVarInt(playerid, "step", 99);
        printf("[TEST S2] done: id %d respawned after ForceClassSelection, all S2 steps passed on the server",
               playerid);
    }
    return 1;
}

public TestS2Step(playerid)
{
    if (!IsPlayerConnected(playerid))
        return 0;
    new step = GetPVarInt(playerid, "step"), delay = 5000;
    switch (step)
    {
        case 1:
        {
            SetPlayerPos(playerid, 2480.0, -1680.0, 13.5);
            print("[TEST S2] step 1: SetPlayerPos 2480 -1680 13.5 (phone: player moves a little to the west)");
        }
        case 2:
        {
            SetPlayerFacingAngle(playerid, 180.0);
            print("[TEST S2] step 2: SetPlayerFacingAngle 180 (phone: player turns to face south)");
        }
        case 3:
        {
            SetPlayerSkin(playerid, 102);
            print("[TEST S2] step 3: SetPlayerSkin 102 (phone: skin becomes a Ballas in a purple shirt)");
        }
        case 4:
        {
            SetPlayerHealth(playerid, 50.0);
            print("[TEST S2] step 4: SetPlayerHealth 50 (phone: health bar drops to half)");
        }
        case 5:
        {
            SetPlayerArmour(playerid, 100.0);
            print("[TEST S2] step 5: SetPlayerArmour 100 (phone: armour bar full)");
        }
        case 6:
        {
            TogglePlayerControllable(playerid, 0);
            print("[TEST S2] step 6: TogglePlayerControllable 0 (phone: control buttons disappear, cannot walk)");
        }
        case 7:
        {
            TogglePlayerControllable(playerid, 1);
            print("[TEST S2] step 7: TogglePlayerControllable 1 (phone: control buttons come back)");
        }
        case 8:
        {
            SetPlayerInterior(playerid, 1);
            SetPlayerPos(playerid, 286.149, -40.644, 1001.516);
            print("[TEST S2] step 8: SetPlayerInterior 1 + pos Ammu-Nation (phone: inside the gun shop)");
        }
        case 9:
        {
            SetPlayerInterior(playerid, 0);
            SetPlayerPosFindZ(playerid, SPAWN_X, SPAWN_Y, 40.0);
            print("[TEST S2] step 9: SetPlayerInterior 0 + SetPlayerPosFindZ Grove z 40 (phone: on the ground at Grove)");
        }
        case 10:
        {
            SetPlayerCameraPos(playerid, SPAWN_X, SPAWN_Y - 13.0, 20.0);
            SetPlayerCameraLookAt(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
            print("[TEST S2] step 10: SetPlayerCameraPos + LookAt (phone: fixed camera from above, to the south)");
        }
        case 11:
        {
            SetCameraBehindPlayer(playerid);
            print("[TEST S2] step 11: SetCameraBehindPlayer (phone: camera back behind the player)");
        }
        case 12:
        {
            SetSpawnInfo(playerid, NO_TEAM, 105, 2490.0, -1670.0, 13.5, 90.0, 0, 0, 0, 0, 0, 0);
            SpawnPlayer(playerid);
            print("[TEST S2] step 12: SetSpawnInfo skin 105 + SpawnPlayer (phone: respawn, Grove skin 105)");
        }
        case 13:
        {
            SetPlayerHealth(playerid, 0.0);
            print("[TEST S2] step 13: SetPlayerHealth 0 (phone: dies, WASTED, respawns by itself with skin 105)");
            delay = 15000;
        }
        case 14:
        {
            ForceClassSelection(playerid);
            SetPlayerHealth(playerid, 0.0);
            print("[TEST S2] step 14: ForceClassSelection + death (phone: after respawn, class selection screen)");
            SetPVarInt(playerid, "step", 15);
            return 1;
        }
        default:
            return 0;
    }
    SetPVarInt(playerid, "step", step + 1);
    SetTimerEx("TestS2Step", delay, false, "i", playerid);
    return 1;
}

public OnPlayerDeath(playerid, killerid, reason)
{
    printf("[TEST S2] OnPlayerDeath id %d, killer %d, reason %d", playerid, killerid, reason);
    return 1;
}

public OnPlayerInteriorChange(playerid, newinteriorid, oldinteriorid)
{
    printf("[TEST S2] OnPlayerInteriorChange id %d: %d -> %d", playerid, oldinteriorid, newinteriorid);
    return 1;
}

// ---- arahan ujian ----

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/pos", true))
    {
        new Float:x, Float:y, Float:z, message[96];
        GetPlayerPos(playerid, x, y, z);
        format(message, sizeof message, "[TEST] position: %.2f %.2f %.2f", x, y, z);
        SendClientMessage(playerid, COLOR_TEST, message);
        return 1;
    }
    return 0;
}
