// PAWN, source/samp/test/mc_voice.pwn, gamemode, server SA-MP 0.3.7 atau open.mp dengan plugin SampVoice 3.1 atau SampVoice Plus
// (pengkompil pawn-lang 3.10.10, include samp-stdlib + sampvoice.inc 3.1: github.com/CyberMor/sampvoice tag v3.1).
// Ujian voice chat fasa M4, berasingan dari mc_test.pwn sebab perlu plugin. Panduan: source/samp/test/M4_PANDUAN.md.
//   server.cfg:  gamemode0 mc_voice 1      plugins sampvoice.so   (Windows: plugins sampvoice)
// Dua pemain: yang taip /voicetest = pendengar (telefon), pemain lain yang ada mikrofon = yang bercakap (PC dengan SampVoice). Setiap 8
// saat satu langkah: chat beritahu siapa tekan apa dan apa yang patut didengar. Kekunci: B = suara dekat (40 m), Z = semua orang.
// Log konsol "[VOICE] ..." = apa server nampak. CI: tools/net_test/voice_test.sh, dua bot yang ikut langkah sama.
// Dikompil dengan MC_SIDE_SCRIPT=1 = filterscript di sebelah gamemode lain (emulator Android: tools/android_screen_check/server.sh).
#include <a_samp>
#pragma warning disable 239
#include <sampvoice>

#define KEY_NEAR 0x42
#define KEY_ALL 0x5A
#define STEP_MS 8000
#define SPOT_X 1800.0  // landasan kapal terbang LS: rata, tiada dinding
#define SPOT_Y -2493.6
#define SPOT_Z 13.6

new SV_GSTREAM:Everyone = SV_NULL;
new SV_DLSTREAM:Near[MAX_PLAYERS] = {SV_NULL, ...};
new SV_STREAM:Test = SV_NULL;  // aliran langkah sekarang (kenderaan, objek, tempat) ganti suara dekat
new Listener = INVALID_PLAYER_ID, Talker = INVALID_PLAYER_ID, Step, StepTimer, Car = INVALID_VEHICLE_ID, Box = INVALID_OBJECT_ID, Float:Slide;

#if !defined MC_SIDE_SCRIPT
main() {}
#endif

forward NextStep();
forward MovePoint();

NameOf(playerid)
{
    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof(name));
    return name;
}

Tell(const text[])
{
    new line[144];
    format(line, sizeof(line), "[VOICE] %s", text);
    SendClientMessageToAll(0x33CCFFFF, line);
    print(line);
}

Describe(const talk[], const hear[])
{
    new line[144];
    format(line, sizeof(line), "step %d: %s: %s", Step, NameOf(Talker), talk);
    Tell(line);
    format(line, sizeof(line), "step %d: %s should hear: %s", Step, NameOf(Listener), hear);
    Tell(line);
}

Place(Float:front, Float:left)  // pendengar menghadap utara
{
    SetPlayerPos(Talker, SPOT_X - left, SPOT_Y + front, SPOT_Z);
    SetPlayerFacingAngle(Talker, 180.0);
}

DropTest()
{
    if (Test) SvDeleteStream(Test);
    Test = SV_NULL;
    if (Car != INVALID_VEHICLE_ID) DestroyVehicle(Car);
    if (Box != INVALID_OBJECT_ID) DestroyObject(Box);
    Car = INVALID_VEHICLE_ID;
    Box = INVALID_OBJECT_ID;
}

StopTest(const reason[])
{
    if (Listener == INVALID_PLAYER_ID) return 1;
    KillTimer(StepTimer);
    DropTest();
    if (IsPlayerConnected(Talker))
    {
        SvMutePlayerDisable(Talker);
        SetPlayerVirtualWorld(Talker, 0);
    }
    Listener = Talker = INVALID_PLAYER_ID;
    Tell(reason);
    return 1;
}

StartTest(playerid)
{
    if (Listener != INVALID_PLAYER_ID) return SendClientMessage(playerid, -1, "[VOICE] a test is running already");
    if (!SvGetVersion(playerid)) return SendClientMessage(playerid, -1, "[VOICE] your app has no SampVoice");
    for (new i = 0; i < MAX_PLAYERS; i++)
        if (i != playerid && IsPlayerConnected(i) && !IsPlayerNPC(i) && SvGetVersion(i) && SvHasMicro(i)) Talker = i;
    if (Talker == INVALID_PLAYER_ID)
        return SendClientMessage(playerid, -1, "[VOICE] a second player with SampVoice and a microphone is needed");
    Listener = playerid;
    Step = 0;
    SetPlayerPos(Listener, SPOT_X, SPOT_Y, SPOT_Z);
    SetPlayerFacingAngle(Listener, 0.0);
    SetCameraBehindPlayer(Listener);
    Place(5.0, 0.0);
    Tell("test started: do what each step says. /voicestop ends it");
    StepTimer = SetTimer("NextStep", STEP_MS, true);
    return 1;
}

public NextStep()
{
    if (!IsPlayerConnected(Listener) || !IsPlayerConnected(Talker)) return StopTest("test stopped: a player left");
    DropTest();
    switch (++Step)
    {
        case 1: { Place(5.0, 0.0); Describe("hold B and talk", "loud, in the middle"); }
        case 2: { Place(0.0, 10.0); Describe("hold B and talk", "from the LEFT"); }
        case 3: { Place(0.0, -10.0); Describe("hold B and talk", "from the RIGHT"); }
        case 4: { Place(30.0, 0.0); Describe("hold B and talk", "quiet, far away"); }
        case 5: { Place(0.0, 100.0); Describe("hold B and talk", "NOTHING (100 m away)"); }
        case 6: Describe("hold Z and talk", "loud, in the middle, from any distance");
        case 7:
        {
            Car = CreateVehicle(411, SPOT_X - 8.0, SPOT_Y, SPOT_Z, 0.0, 1, 1, -1);
            Test = SvCreateSLStreamAtVehicle(40.0, Car, 0xFF8800FF, "Car radio");
            Describe("hold B and talk", "from the car on the LEFT");
        }
        case 8:
        {
            Box = CreateObject(2226, SPOT_X + 8.0, SPOT_Y, SPOT_Z - 1.0, 0.0, 0.0, 0.0);
            Test = SvCreateSLStreamAtObject(40.0, Box, 0x8800FFFF, "Boombox");
            Describe("hold B and talk", "from the boombox on the RIGHT");
        }
        case 9:
        {
            Slide = 12.0;
            Test = SvCreateSLStreamAtPoint(40.0, SPOT_X - Slide, SPOT_Y, SPOT_Z, 0x00FF88FF, "Moving");
            Describe("hold B and talk", "moving from LEFT to RIGHT");
            for (new i = 1; i <= 24; i++) SetTimer("MovePoint", 1000 + i * 200, false);
        }
        case 10:
        {
            Place(5.0, 0.0);
            SvMutePlayerEnable(Talker);
            Describe("hold B and talk", "NOTHING (muted by the server)");
        }
        case 11:
        {
            SvMutePlayerDisable(Talker);
            // plugin 3.1 terima arahan ni tapi tak pernah hantar ke app (kuat kekal macam langkah 1); SampVoice Plus hantar
            Test = SvCreateSLStreamAtPlayer(40.0, Talker, 0xBBBBBBFF, "Quiet");
            SvStreamParameterSet(Test, SV_PARAMETER_VOLUME, 0.4);
            Describe("let go, hold B again and talk", "quieter than step 1 (same as step 1 with plugin 3.1)");
        }
        case 12:
        {
            SetPlayerVirtualWorld(Talker, 7);
            Describe("hold B and talk", "NOTHING (another virtual world)");
        }
        default: StopTest("test finished");
    }
    if (Test) SvAttachListenerToStream(Test, Listener);
    return 1;
}

public MovePoint()
{
    if (Step != 9 || !Test) return;
    Slide -= 1.0;
    SvUpdatePositionForLPStream(Test, SPOT_X - Slide, SPOT_Y, SPOT_Z);
}

Begin()
{
    Everyone = SvCreateGStream(0xFF3355FF, "Everyone");
    printf("[VOICE] ready, stream for everyone %s", Everyone ? "made" : "NOT made: is the SampVoice plugin loaded?");
    return 1;
}

End()
{
    DropTest();
    for (new i = 0; i < MAX_PLAYERS; i++)
        if (Near[i]) SvDeleteStream(Near[i]);
    if (Everyone) SvDeleteStream(Everyone);
    return 1;
}

#if defined MC_SIDE_SCRIPT
public OnFilterScriptInit() return Begin();
public OnFilterScriptExit() return End();
#else
public OnGameModeInit()
{
    SetGameModeText("MALAYCITY voice test");
    AddPlayerClass(0, SPOT_X, SPOT_Y, SPOT_Z, 0.0, 0, 0, 0, 0, 0, 0);
    return Begin();
}
public OnGameModeExit() return End();
#endif

public OnPlayerConnect(playerid)
{
    if (IsPlayerNPC(playerid)) return 1;
    new line[144], version = SvGetVersion(playerid), bool:mic = SvHasMicro(playerid);
    format(line, sizeof(line), "%s: SampVoice %s, microphone %s", NameOf(playerid), version ? "yes" : "NO", mic ? "yes" : "no");
    Tell(line);
    if (!version) return 1;
    Near[playerid] = SvCreateDLStreamAtPlayer(40.0, SV_INFINITY, playerid, 0xFF0000FF, "Near");
    SvAttachListenerToStream(Everyone, playerid);
    if (mic)
    {
        SvAddKey(playerid, KEY_NEAR);
        SvAddKey(playerid, KEY_ALL);
        SendClientMessage(playerid, -1, "[VOICE] hold B (phone: TALK) = players near you, hold Z = everyone");
    }
    else SendClientMessage(playerid, -1, "[VOICE] you can listen. /voicetest starts the test (a second player talks)");
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    if (playerid == Listener || playerid == Talker) StopTest("test stopped: a player left");
    if (Near[playerid]) SvDeleteStream(Near[playerid]);
    Near[playerid] = SV_NULL;
    return 1;
}

public SV_VOID:OnPlayerActivationKeyPress(SV_UINT:playerid, SV_UINT:keyid)
{
    printf("[VOICE] %s holds key 0x%02x", NameOf(playerid), keyid);
    if (keyid == KEY_ALL) SvAttachSpeakerToStream(Everyone, playerid);
    if (keyid == KEY_NEAR) SvAttachSpeakerToStream(Test && playerid == Talker ? Test : Near[playerid], playerid);
}

public SV_VOID:OnPlayerActivationKeyRelease(SV_UINT:playerid, SV_UINT:keyid)
{
    if (keyid == KEY_ALL) SvDetachSpeakerFromStream(Everyone, playerid);
    if (keyid == KEY_NEAR)
    {
        if (Test) SvDetachSpeakerFromStream(Test, playerid);
        if (Near[playerid]) SvDetachSpeakerFromStream(Near[playerid], playerid);
    }
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/voicetest", true)) return StartTest(playerid);
    if (!strcmp(cmdtext, "/voicestop", true)) return StopTest("test stopped");
    return 0;
}
