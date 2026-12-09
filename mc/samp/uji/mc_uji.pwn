// PAWN, mc/samp/uji/mc_uji.pwn, server SA-MP 0.3.7 atau open.mp (pengkompil pawn-lang 3.10.10, include samp-stdlib).
// Gamemode ujian MALAYCITY Engine: satu skrip untuk semua fasa SA-MP (docs/SAMP_FASA.md). Setiap fasa tambah bahagian
// sendiri di bawah tajuk fasanya; panduan uji: mc/samp/uji/<fasa>_PANDUAN.md. Compile di CI (.github/workflows/
// pawn.yml), .amx dalam artifact "amx".
//
// S1: server ujian di laptop (WiFi sama dengan telefon, port 7777). Log konsol server tunjuk "[UJI S1]" untuk setiap
// perkara yang telefon patut terima: masuk/keluar, skor 77, ClientCheck, jam dunia 21 (5 s selepas masuk). gmx:
// taip "gmx" dalam konsol server.
#include <a_samp>

#define UJI_FASA "S1"
#define WARNA_UJI 0x33CCFFFF
#define WARNA_OK 0x33FF66FF

// Grove Street, Los Santos: tempat spawn + kamera pilih kelas
#define SPAWN_X 2495.0
#define SPAWN_Y -1687.0
#define SPAWN_Z 13.5

main()
{
    printf("[UJI] gamemode ujian MALAYCITY Engine, fasa %s", UJI_FASA);
}

// SA-MP 0.3.7: native tak didokumenkan, tiada dalam sesetengah versi a_samp.inc
#if !defined SendClientCheck
native SendClientCheck(playerid, type, memAddr, memOffset, byteCount);
#endif
forward OnClientCheckResponse(playerid, actionid, memaddr, retndata);
forward UjiS1Masa(playerid);

public OnGameModeInit()
{
    new teks[32];
    format(teks, sizeof teks, "MALAYCITY uji %s", UJI_FASA);
    SetGameModeText(teks);
    SendRconCommand("hostname MALAYCITY UJI S1");
    SetWorldTime(12);
    SetWeather(1);
    UsePlayerPedAnims();
    AddPlayerClass(0, SPAWN_X, SPAWN_Y, SPAWN_Z, 0.0, 0, 0, 0, 0, 0, 0);
    AddPlayerClass(106, SPAWN_X, SPAWN_Y, SPAWN_Z, 0.0, 0, 0, 0, 0, 0, 0);
    return 1;
}

// ---- S1 Sambung ----

public OnPlayerConnect(playerid)
{
    new nama[MAX_PLAYER_NAME], versi[24], mesej[144];
    GetPlayerName(playerid, nama, sizeof nama);
    GetPlayerVersion(playerid, versi, sizeof versi);
    format(mesej, sizeof mesej, "[UJI S1] %s (id %d) masuk, client %s", nama, playerid, versi);
    SendClientMessageToAll(WARNA_UJI, mesej);
    print(mesej);
    SetPlayerScore(playerid, 77);                          // telefon: papan skor (tekan pulau) tunjuk skor 77
    SendClientCheck(playerid, 0x48, 0, 0, 2);              // telefon jawab 0: OnClientCheckResponse di bawah
    SetTimerEx("UjiS1Masa", 5000, false, "i", playerid);   // 5 s lepas masuk: jam dunia jadi 21 (malam)
    return 1;
}

public UjiS1Masa(playerid)
{
    if (!IsPlayerConnected(playerid))
        return 0;
    SetWorldTime(21);
    printf("[UJI S1] SetWorldTime(21) dihantar (id %d)", playerid);
    return 1;
}

public OnClientCheckResponse(playerid, actionid, memaddr, retndata)
{
    printf("[UJI S1] ClientCheck jawapan dari id %d: jenis 0x%x alamat 0x%x hasil %d", playerid, actionid, memaddr,
           retndata);
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    printf("[UJI S1] id %d keluar, sebab %d (0 masa tamat, 1 keluar, 2 kick/ban)", playerid, reason);
    return 1;
}

// ---- S2 Spawn + pemain sendiri ----

public OnPlayerRequestClass(playerid, classid)
{
    SetPlayerPos(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
    SetPlayerFacingAngle(playerid, 0.0);
    SetPlayerCameraPos(playerid, SPAWN_X, SPAWN_Y + 7.0, SPAWN_Z + 1.5);
    SetPlayerCameraLookAt(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
    printf("[UJI] id %d pilih kelas %d", playerid, classid);
    return 1;
}

public OnPlayerSpawn(playerid)
{
    SendClientMessage(playerid, WARNA_OK, "[UJI] spawn OK");
    return 1;
}

// ---- arahan ujian ----

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/pos", true))
    {
        new Float:x, Float:y, Float:z, mesej[96];
        GetPlayerPos(playerid, x, y, z);
        format(mesej, sizeof mesej, "[UJI] kedudukan: %.2f %.2f %.2f", x, y, z);
        SendClientMessage(playerid, WARNA_UJI, mesej);
        return 1;
    }
    return 0;
}
