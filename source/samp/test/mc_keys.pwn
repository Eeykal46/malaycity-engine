// PAWN, source/samp/test/mc_keys.pwn, skrip sampingan (filterscript) SA-MP 0.3.7 / open.mp: kekunci kawalan, fasa PC P2 (telefon pun boleh).
// Pengkompil pawn-lang 3.10.10, include samp-stdlib. Dalam server ujian satu klik (tools/test_server) ia dah dimuat; server lain: /rcon loadfs mc_keys.
//   /keys            hidup / mati: setiap kekunci yang server nampak ditulis dalam chat: nama, dan berapa lama ia ditahan
//   /keys field      padang terbang Verdant Meadows, berjalan kaki, tangan kosong
//   /keys gun 24     satu senjata (nombor senjata SA-MP), 500 peluru
//   /keys car 411    kenderaan di sebelah kiri: naik sendiri (F / ENTER pemandu, G penumpang)
//   /keys drive 522  terus di tempat duduk pemandu
//   /keys ride 411   terus di tempat duduk penumpang dengan Micro Uzi (H = mula menembak dari tingkap)
//   /keys jetpack    SPACE naik, SHIFT turun, F di tanah = buka
//   /keys fall       700 m di atas padang dengan payung terjun (klik kiri = buka)
//   /keys here 562   kenderaan di tempat pemain berdiri, terus memandu
//   /keys go 1481 -1737 13.5 0   pergi ke tempat lain (x y z arah), /keys sky 1 12 = cuaca, jam
//   /keys hud 0      sorok HUD GTA (mod pilih TextDraw), 1 = tunjuk balik
//   /keys skin 0     tukar skin (0 = CJ)
//   /keys where      tempat, laju, nyawa, senjata, kenderaan
//   /keys remove     buang kenderaan ujian
// Tanpa chat (tools/pc/drive.py di Windows CI): RCON "keys <nama pemain> <arahan sama>"; "start" = spawn dari pilih kelas.
// Semua baris log server bermula "[KEYS] <nama pemain>".
#include <a_samp>

#define COLOR_KEYS 0xFF2E4DFF
#define COLOR_HELP 0xFFFFFFFF
#define FIELD_X 380.0
#define FIELD_Y 2502.0
#define FIELD_Z 16.6
#define FIELD_A 90.0  // ke barat, sepanjang landasan
#define PAD_CHECK_MS 50

forward KeysPad();

static const KeyBits[] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 65536, 131072, 262144};
static const KeyNames[][] = {
    "ACTION", "CROUCH", "FIRE", "SPRINT", "SECONDARY_ATTACK", "JUMP", "LOOK_RIGHT", "HANDBRAKE", "LOOK_LEFT", "SUBMISSION", "WALK", "ANALOG_UP",
    "ANALOG_DOWN", "ANALOG_LEFT", "ANALOG_RIGHT", "YES", "NO", "CTRL_BACK"
};
// kerja kekunci tu di PC: berjalan kaki, dalam kenderaan
static const KeyFoot[][] = {
    "TAB", "C", "left mouse button", "SPACE", "F / ENTER", "left SHIFT", "-", "right mouse button", "-", "middle mouse button", "left ALT",
    "numpad 8", "numpad 2", "numpad 4", "numpad 6", "Y", "N", "H"
};
static const KeyCar[][] = {
    "left CTRL", "H / CAPS LOCK", "left mouse button / left ALT", "W", "F / ENTER", "S", "E", "SPACE", "Q", "2", "-", "numpad 8", "numpad 2",
    "numpad 4", "numpad 6", "Y", "N", "H"
};
static const PadNames[4][] = {"UP", "DOWN", "LEFT", "RIGHT"};

static bool:On[MAX_PLAYERS], Since[MAX_PLAYERS][sizeof KeyBits], PadSince[MAX_PLAYERS][4], Test[MAX_PLAYERS] = {INVALID_VEHICLE_ID, ...};

stock NameOf(playerid)
{
    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof name);
    return name;
}

stock Tell(playerid, const text[])
{
    SendClientMessage(playerid, COLOR_KEYS, text);
    printf("[KEYS] %s %s", NameOf(playerid), text);
}

stock Key(playerid, const name[], const pc[], bool:down, &since)
{
    new text[144];
    if (down)
    {
        since = GetTickCount();
        format(text, sizeof text, "down %s (PC: %s)", name, pc);
    }
    else if (since)
    {
        format(text, sizeof text, "up %s after %d ms", name, GetTickCount() - since);
        since = 0;
    }
    else return;
    Tell(playerid, text);
}

public OnPlayerKeyStateChange(playerid, newkeys, oldkeys)
{
    if (!On[playerid]) return 1;
    new const changed = newkeys ^ oldkeys, bool:riding = IsPlayerInAnyVehicle(playerid) != 0;
    for (new i = 0; i < sizeof KeyBits; i++)
        if (changed & KeyBits[i]) Key(playerid, KeyNames[i], riding ? (KeyCar[i]) : (KeyFoot[i]), (newkeys & KeyBits[i]) != 0, Since[playerid][i]);
    return 1;
}

public KeysPad()  // kayu gerak / stereng: tiada callback
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        if (!On[p] || !IsPlayerConnected(p)) continue;
        new keys, ud, lr, bool:now[4];
        GetPlayerKeys(p, keys, ud, lr);
        now[0] = ud < 0, now[1] = ud > 0, now[2] = lr < 0, now[3] = lr > 0;
        for (new i = 0; i < 4; i++)
            if (now[i] != (PadSince[p][i] != 0)) Key(p, PadNames[i], "W A S D / arrows", now[i], PadSince[p][i]);
    }
}

stock Remove(playerid)
{
    if (Test[playerid] != INVALID_VEHICLE_ID) DestroyVehicle(Test[playerid]);
    Test[playerid] = INVALID_VEHICLE_ID;
}

stock Field(playerid)
{
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 1000 + playerid);  // tiada kenderaan atau pemain lain di padang
    SetPlayerPos(playerid, FIELD_X, FIELD_Y, FIELD_Z);
    SetPlayerFacingAngle(playerid, FIELD_A);
    SetCameraBehindPlayer(playerid);
    SetPlayerWeather(playerid, 1);
    SetPlayerTime(playerid, 12, 0);
}

stock Vehicle(playerid, model, seat, bool:here = false)  // seat -1 = di sebelah pemain; here = di tempat dia berdiri, bukan di padang
{
    if (model < 400 || model > 611)
    {
        Tell(playerid, "vehicle models are 400 to 611");
        return;
    }
    new Float:x = FIELD_X, Float:y = FIELD_Y, Float:z = FIELD_Z, Float:a = FIELD_A;
    if (here)
    {
        GetPlayerPos(playerid, x, y, z);
        GetPlayerFacingAngle(playerid, a);
    }
    else if (seat < 0)
    {
        GetPlayerPos(playerid, x, y, z);
        y -= 3.0;  // di sebelah kiri pemain yang menghadap barat: pintu pemandu menghadap jauh, dia pusing sendiri
    }
    Remove(playerid);
    Test[playerid] = CreateVehicle(model, x, y, z + 0.6, a, 3, 1, -1);
    SetVehicleVirtualWorld(Test[playerid], GetPlayerVirtualWorld(playerid));
    SetVehicleParamsEx(Test[playerid], 1, 0, 0, 0, 0, 0, 0);  // mc_test: enjin manual
    if (seat >= 0) PutPlayerInVehicle(playerid, Test[playerid], seat);
    new text[64];
    format(text, sizeof text, "vehicle %d model %d is here", Test[playerid], model);
    Tell(playerid, text);
}

stock Where(playerid)
{
    new Float:x, Float:y, Float:z, Float:a, Float:vx, Float:vy, Float:vz, Float:health, text[144], vehicle = GetPlayerVehicleID(playerid);
    GetPlayerPos(playerid, x, y, z);
    if (vehicle)
    {
        GetVehicleZAngle(vehicle, a);
        GetVehicleVelocity(vehicle, vx, vy, vz);
    }
    else
    {
        GetPlayerFacingAngle(playerid, a);
        GetPlayerVelocity(playerid, vx, vy, vz);
    }
    GetPlayerHealth(playerid, health);
    format(text, sizeof text, "at %.2f %.2f %.2f angle %.0f speed %.1f state %d vehicle %d seat %d health %.0f weapon %d ammo %d action %d", x, y, z, a,
           floatsqroot(vx * vx + vy * vy + vz * vz) * 50.0, GetPlayerState(playerid), vehicle ? GetVehicleModel(vehicle) : 0,
           GetPlayerVehicleSeat(playerid), health, GetPlayerWeapon(playerid), GetPlayerAmmo(playerid), GetPlayerSpecialAction(playerid));
    if (!text[0]) printf("[KEYS] empty line: pos %x %x %x angle %x speed %x %x %x health %x", x, y, z, a, vx, vy, vz, health);
    Tell(playerid, text);
}

stock bool:Order(playerid, const order[])
{
    new number = 0, space = strfind(order, " ");
    if (space != -1) number = strval(order[space + 1]);
    if (!order[0])
    {
        On[playerid] = !On[playerid];
        Tell(playerid, On[playerid] ? ("the key test is on: press any key. /keys again = off") : ("the key test is off"));
        if (On[playerid]) SendClientMessage(playerid, COLOR_HELP, "/keys field, gun 24, car 411, drive 522, drive 497, ride 411, jetpack, fall, skin 0, where, remove");
    }
    else if (!strcmp(order, "start"))
    {
        On[playerid] = true;
        SetSpawnInfo(playerid, NO_TEAM, 0, FIELD_X, FIELD_Y, FIELD_Z, FIELD_A, 0, 0, 0, 0, 0, 0);
        SpawnPlayer(playerid);
    }
    else if (!strcmp(order, "field"))
    {
        Remove(playerid);
        ResetPlayerWeapons(playerid);
        Field(playerid);
        Tell(playerid, "on the field, empty hands");
    }
    else if (!strcmp(order, "gun", false, 3) && number)
    {
        ResetPlayerWeapons(playerid);
        GivePlayerWeapon(playerid, number, 500);
        SetPlayerArmedWeapon(playerid, number);
        Tell(playerid, "a weapon");
    }
    else if (!strcmp(order, "car", false, 3)) Vehicle(playerid, number, -1);
    else if (!strcmp(order, "drive", false, 5)) Vehicle(playerid, number, 0);
    else if (!strcmp(order, "ride", false, 4))
    {
        ResetPlayerWeapons(playerid);
        GivePlayerWeapon(playerid, WEAPON_UZI, 500);
        Vehicle(playerid, number, 1);
    }
    else if (!strcmp(order, "jetpack"))
    {
        SetPlayerSpecialAction(playerid, SPECIAL_ACTION_USEJETPACK);
        Tell(playerid, "a jetpack");
    }
    else if (!strcmp(order, "fall"))
    {
        ResetPlayerWeapons(playerid);
        GivePlayerWeapon(playerid, WEAPON_PARACHUTE, 1);
        SetPlayerPos(playerid, FIELD_X, FIELD_Y, FIELD_Z + 700.0);
        Tell(playerid, "in the air with a parachute");
    }
    else if (!strcmp(order, "here", false, 4)) Vehicle(playerid, number, 0, true);
    else if (!strcmp(order, "go ", false, 3))
    {
        new Float:to[4], at = 3;
        for (new i = 0; i < 4 && at; i++)
        {
            to[i] = floatstr(order[at]);
            at = strfind(order, " ", false, at) + 1;
        }
        Remove(playerid);
        SetPlayerPos(playerid, to[0], to[1], to[2]);
        SetPlayerFacingAngle(playerid, to[3]);
        SetCameraBehindPlayer(playerid);
        Tell(playerid, "moved");
    }
    else if (!strcmp(order, "hud ", false, 4))
    {
        if (number) CancelSelectTextDraw(playerid);
        else SelectTextDraw(playerid, 0xFF2E4DFF);
        Tell(playerid, "hud switched");
    }
    else if (!strcmp(order, "sky ", false, 4))
    {
        SetPlayerWeather(playerid, number);
        SetPlayerTime(playerid, strval(order[strfind(order, " ", false, 4) + 1]), 0);
        Tell(playerid, "another sky");
    }
    else if (!strcmp(order, "skin", false, 4))
    {
        SetPlayerSkin(playerid, number);
        Tell(playerid, "a skin");
    }
    else if (!strcmp(order, "where")) Where(playerid);
    else if (!strcmp(order, "remove")) Remove(playerid);
    else return false;
    return true;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (strcmp(cmdtext, "/keys", true, 5) || (cmdtext[5] && cmdtext[5] != ' ')) return 0;
    new const word = cmdtext[5] ? 6 : 5;  // selepas ruang, atau hujung teks
    if (!Order(playerid, cmdtext[word])) SendClientMessage(playerid, COLOR_HELP, "/keys [field | gun 24 | car 411 | drive 522 | ride 411 | jetpack | fall | skin 0 | where | remove]");
    return 1;
}

public OnRconCommand(cmd[])  // keys <nama> <arahan>
{
    if (strcmp(cmd, "keys ", true, 5)) return 0;
    new space = strfind(cmd, " ", false, 5), name[MAX_PLAYER_NAME + 1];
    if (space == -1) return 1;
    strmid(name, cmd, 5, space);
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        if (!IsPlayerConnected(p) || strcmp(NameOf(p), name)) continue;
        if (!Order(p, cmd[space + 1])) printf("[KEYS] %s unknown order: %s", name, cmd[space + 1]);
        return 1;
    }
    printf("[KEYS] nobody is called %s", name);
    return 1;
}

public OnPlayerSpawn(playerid)
{
    if (!On[playerid]) return 1;
    Field(playerid);
    Tell(playerid, "spawned on the field");
    return 1;
}

public OnPlayerStateChange(playerid, newstate, oldstate)
{
    if (!On[playerid]) return 1;
    new text[64];
    format(text, sizeof text, "state %d (before %d)", newstate, oldstate);
    Tell(playerid, text);
    return 1;
}

public OnPlayerEnterVehicle(playerid, vehicleid, ispassenger)
{
    if (On[playerid]) Tell(playerid, ispassenger ? ("gets in as a passenger") : ("gets in as the driver"));
    return 1;
}

public OnPlayerExitVehicle(playerid, vehicleid)
{
    if (On[playerid]) Tell(playerid, "gets out");
    return 1;
}

public OnVehicleSirenStateChange(playerid, vehicleid, newstate)
{
    if (playerid != INVALID_PLAYER_ID && On[playerid]) Tell(playerid, newstate ? ("siren on") : ("siren off"));
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    Remove(playerid);
    On[playerid] = false;
    for (new i = 0; i < sizeof KeyBits; i++) Since[playerid][i] = 0;
    for (new i = 0; i < 4; i++) PadSince[playerid][i] = 0;
    return 1;
}

public OnFilterScriptInit()
{
    SetTimer("KeysPad", PAD_CHECK_MS, true);
    print("[KEYS] ready: /keys");
    return 1;
}

public OnFilterScriptExit()
{
    for (new p = 0; p < MAX_PLAYERS; p++) Remove(p);
    return 1;
}
