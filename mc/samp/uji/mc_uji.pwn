// PAWN, mc/samp/uji/mc_uji.pwn, server SA-MP 0.3.7 atau open.mp (pengkompil pawn-lang 3.10.10, include samp-stdlib).
// Gamemode ujian MALAYCITY Engine: satu skrip untuk semua fasa SA-MP (docs/SAMP_FASA.md). Setiap fasa tambah bahagian
// sendiri di bawah tajuk fasanya; panduan uji: mc/samp/uji/<fasa>_PANDUAN.md. Compile di CI (.github/workflows/
// pawn.yml), .amx dalam artifact "amx".
//
// S1: server ujian di laptop (WiFi sama dengan telefon, port 7777). Log konsol server tunjuk "[UJI S1]" untuk setiap
// perkara yang telefon patut terima: masuk/keluar, skor 77, ClientCheck, jam dunia 21 (5 s selepas masuk). gmx:
// taip "gmx" dalam konsol server.
// S2: 3 kelas (kelas 3 sengaja ditolak masa spawn), kamera pilih kelas, lepas spawn pertama urutan automatik setiap
// 5 s (langkah 1-14: pindah, sudut, skin, nyawa, perisai, beku, interior, cari tanah, kamera, SetSpawnInfo +
// SpawnPlayer, mati, ForceClassSelection). Log konsol "[UJI S2] langkah N: ... (telefon: ...)" cakap apa patut nampak.
#include <a_samp>

#define UJI_FASA "S2"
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
    format(teks, sizeof teks, "hostname MALAYCITY UJI %s", UJI_FASA);
    SendRconCommand(teks);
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

forward UjiS2Langkah(playerid);

public OnPlayerRequestClass(playerid, classid)
{
    SetPVarInt(playerid, "kelas", classid);
    SetPlayerPos(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
    SetPlayerFacingAngle(playerid, 0.0);
    SetPlayerCameraPos(playerid, SPAWN_X, SPAWN_Y + 7.0, SPAWN_Z + 1.5);
    SetPlayerCameraLookAt(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
    printf("[UJI S2] OnPlayerRequestClass id %d kelas %d (telefon: pulau CLASS %02d / 03, watak depan kamera)", playerid,
           classid, classid + 1);
    return 1;
}

public OnPlayerRequestSpawn(playerid)
{
    new kelas = GetPVarInt(playerid, "kelas");
    if (kelas == 2)
    {
        printf("[UJI S2] OnPlayerRequestSpawn id %d kelas %d: DITOLAK sengaja (telefon: SPAWN DENIED)", playerid, kelas);
        return 0;
    }
    printf("[UJI S2] OnPlayerRequestSpawn id %d kelas %d: dibenarkan", playerid, kelas);
    return 1;
}

public OnPlayerSpawn(playerid)
{
    new bil = GetPVarInt(playerid, "spawn") + 1, langkah = GetPVarInt(playerid, "langkah");
    SetPVarInt(playerid, "spawn", bil);
    printf("[UJI S2] OnPlayerSpawn id %d #%d (kelas %d)", playerid, bil, GetPVarInt(playerid, "kelas"));
    SendClientMessage(playerid, WARNA_OK, "[UJI] spawn OK");
    if (langkah == 0)
    {
        SetPVarInt(playerid, "langkah", 1);
        SetTimerEx("UjiS2Langkah", 5000, false, "i", playerid);
        print("[UJI S2] urutan ujian bermula: langkah 1 dalam 5 s");
    }
    else if (langkah == 15)
    {
        SetPVarInt(playerid, "langkah", 99);
        printf("[UJI S2] selesai: id %d spawn semula selepas ForceClassSelection, semua langkah S2 lulus di server",
               playerid);
    }
    return 1;
}

public UjiS2Langkah(playerid)
{
    if (!IsPlayerConnected(playerid))
        return 0;
    new langkah = GetPVarInt(playerid, "langkah"), tunggu = 5000;
    switch (langkah)
    {
        case 1:
        {
            SetPlayerPos(playerid, 2480.0, -1680.0, 13.5);
            print("[UJI S2] langkah 1: SetPlayerPos 2480 -1680 13.5 (telefon: pemain pindah sikit ke barat)");
        }
        case 2:
        {
            SetPlayerFacingAngle(playerid, 180.0);
            print("[UJI S2] langkah 2: SetPlayerFacingAngle 180 (telefon: pemain pusing menghadap selatan)");
        }
        case 3:
        {
            SetPlayerSkin(playerid, 102);
            print("[UJI S2] langkah 3: SetPlayerSkin 102 (telefon: skin jadi Ballas baju ungu)");
        }
        case 4:
        {
            SetPlayerHealth(playerid, 50.0);
            print("[UJI S2] langkah 4: SetPlayerHealth 50 (telefon: bar nyawa tinggal separuh)");
        }
        case 5:
        {
            SetPlayerArmour(playerid, 100.0);
            print("[UJI S2] langkah 5: SetPlayerArmour 100 (telefon: bar perisai penuh)");
        }
        case 6:
        {
            TogglePlayerControllable(playerid, 0);
            print("[UJI S2] langkah 6: TogglePlayerControllable 0 (telefon: butang kawalan hilang, tak boleh jalan)");
        }
        case 7:
        {
            TogglePlayerControllable(playerid, 1);
            print("[UJI S2] langkah 7: TogglePlayerControllable 1 (telefon: butang kawalan kembali)");
        }
        case 8:
        {
            SetPlayerInterior(playerid, 1);
            SetPlayerPos(playerid, 286.149, -40.644, 1001.516);
            print("[UJI S2] langkah 8: SetPlayerInterior 1 + pos Ammu-Nation (telefon: dalam kedai senjata)");
        }
        case 9:
        {
            SetPlayerInterior(playerid, 0);
            SetPlayerPosFindZ(playerid, SPAWN_X, SPAWN_Y, 40.0);
            print("[UJI S2] langkah 9: SetPlayerInterior 0 + SetPlayerPosFindZ Grove z 40 (telefon: atas tanah Grove)");
        }
        case 10:
        {
            SetPlayerCameraPos(playerid, SPAWN_X, SPAWN_Y - 13.0, 20.0);
            SetPlayerCameraLookAt(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);
            print("[UJI S2] langkah 10: SetPlayerCameraPos + LookAt (telefon: kamera tetap dari atas, selatan)");
        }
        case 11:
        {
            SetCameraBehindPlayer(playerid);
            print("[UJI S2] langkah 11: SetCameraBehindPlayer (telefon: kamera kembali belakang pemain)");
        }
        case 12:
        {
            SetSpawnInfo(playerid, NO_TEAM, 105, 2490.0, -1670.0, 13.5, 90.0, 0, 0, 0, 0, 0, 0);
            SpawnPlayer(playerid);
            print("[UJI S2] langkah 12: SetSpawnInfo skin 105 + SpawnPlayer (telefon: spawn semula, skin Grove 105)");
        }
        case 13:
        {
            SetPlayerHealth(playerid, 0.0);
            print("[UJI S2] langkah 13: SetPlayerHealth 0 (telefon: mati, WASTED, hidup semula sendiri skin 105)");
            tunggu = 15000;
        }
        case 14:
        {
            ForceClassSelection(playerid);
            SetPlayerHealth(playerid, 0.0);
            print("[UJI S2] langkah 14: ForceClassSelection + mati (telefon: lepas hidup semula, skrin pilih kelas)");
            SetPVarInt(playerid, "langkah", 15);
            return 1;
        }
        default:
            return 0;
    }
    SetPVarInt(playerid, "langkah", langkah + 1);
    SetTimerEx("UjiS2Langkah", tunggu, false, "i", playerid);
    return 1;
}

public OnPlayerDeath(playerid, killerid, reason)
{
    printf("[UJI S2] OnPlayerDeath id %d, pembunuh %d, sebab %d", playerid, killerid, reason);
    return 1;
}

public OnPlayerInteriorChange(playerid, newinteriorid, oldinteriorid)
{
    printf("[UJI S2] OnPlayerInteriorChange id %d: %d -> %d", playerid, oldinteriorid, newinteriorid);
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
