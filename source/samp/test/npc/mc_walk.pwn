// PAWN, source/samp/test/npc/mc_walk.pwn, skrip NPC samp-server 0.3.7 (samp-npc), include a_npc.
// Ujian S3: NPC MC_Walker (ConnectNPC dalam mc_test.pwn bila server.cfg maxnpc 1) main rakaman on-foot
// npcmodes/recordings/mc_walk.rec (jana dengan npc/make_rec.py) berulang-ulang: jalan ke timur di jalan depan rumah
// CJ, berhenti, lari balik ke barat. S5b: mesej "MC_S5B_SHOW" dari gamemode = main mc_show.rec sekali (special
// action), kemudian kembali jalan. S5c: mesej "MC_S5C_AIM" = main mc_aim.rec sekali (M4 / Desert Eagle: bidik +
// tembak). S6b: gamemode PutPlayerInVehicle kerusi 0 (OnNPCEnterVehicle) = main rakaman pemandu mc_drive.rec berulang
// (maju, berhenti, undur balik); RemovePlayerFromVehicle (OnNPCExitVehicle) = kembali jalan. S8c: mesej
// "MC_S8C_SURF" = main mc_surf.rec sekali (menumpang atas bumbung Sultan yang telefon pandu, 40 s). S9f: mesej
// "MC_S9F_ARMS" = main mc_arms.rec sekali (RPG, bom tangan, molotov, flamethrower, satchel + detonator, 25 s). S9i:
// "MC_S9I_PARA" = main mc_para.rec sekali (turun 40 m dengan payung terjun, 17 s). S9j: "MC_S9J_LOW" = kerusi pemandu
// seterusnya main mc_low.rec sekali (Savanna berhidraulik: hon naik, roda depan / kiri / belakang kanan, hon turun,
// 14 s), lepas tu duduk diam sampai dikeluarkan. Compile di CI
// (.github/workflows/pawn.yml), .amx dalam artifact "amx" folder npcmodes.
#include <a_npc>

#define MODE_WALK 0    // mc_walk berulang
#define MODE_SHOW 1    // mc_show / mc_aim sekali, lepas tu jalan semula
#define MODE_DRIVE 2   // S6b: pemandu, mc_drive berulang
#define MODE_SEAT 3    // S6b: kerusi penumpang (NPC tiada rakaman penumpang: duduk diam)
#define MODE_LOW 4     // S9j: pemandu Savanna berhidraulik, mc_low sekali

main()
{
}

new Mode = MODE_WALK, ModeTick;
new bool:LowNext;  // S9j: kerusi pemandu seterusnya = mc_low (bukan mc_drive)

SetMode(mode)
{
    Mode = mode;
    ModeTick = GetTickCount();
}

public OnNPCSpawn()
{
    SetMode(MODE_WALK);
    StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_walk");
    return 1;
}

// S5b: gamemode (mc_test.pwn /s5b langkah 16) hantar "MC_S5B_SHOW": main rakaman mc_show (special action) sekali.
// S5c: /s5c langkah 6 hantar "MC_S5C_AIM": main rakaman mc_aim (senjata, bidik, tembak) sekali.
public OnClientMessage(color, text[])
{
    if (Mode == MODE_DRIVE || Mode == MODE_SEAT || Mode == MODE_LOW)
    {
        return 1;  // dalam kenderaan: rakaman on-foot tak dimain
    }
    if (!strcmp(text, "MC_S9J_LOW"))
    {
        LowNext = true;  // S9j /s9j langkah 2: PutPlayerInVehicle Savanna berhidraulik menyusul
    }
    else if (!strcmp(text, "MC_S5B_SHOW"))
    {
        SetMode(MODE_SHOW);
        StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_show");
    }
    else if (!strcmp(text, "MC_S5C_AIM"))
    {
        SetMode(MODE_SHOW);
        StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_aim");
    }
    else if (!strcmp(text, "MC_S9I_PARA"))
    {
        // S9i /s9i langkah 2: payung terjun (telefon cipta objek payung pada ped dia ikut animasi PARACHUTE)
        SetMode(MODE_SHOW);
        StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_para");
    }
    else if (!strcmp(text, "MC_S9F_ARMS"))
    {
        // S9f /s9f langkah 2: senjata projektil + kawasan ke timur (telefon buat roket / letupan / api sendiri)
        SetMode(MODE_SHOW);
        StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_arms");
    }
    else if (!strcmp(text, "MC_S8C_SURF"))
    {
        // S8c /s8c langkah 6: sync on-foot dengan id surf 2 (Sultan) + offset atas bumbung, telefon pandu Sultan
        SetMode(MODE_SHOW);
        StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_surf");
    }
    return 1;
}

// S6b: /s6b langkah 2 PutPlayerInVehicle(MC_Walker, Sultan, 0). samp-npc panggil ini bila terima RPC 70.
public OnNPCEnterVehicle(vehicleid, seatid)
{
    if (seatid == 0 && LowNext)
    {
        LowNext = false;
        SetMode(MODE_LOW);
        StartRecordingPlayback(PLAYER_RECORDING_TYPE_DRIVER, "mc_low");
    }
    else if (seatid == 0)
    {
        SetMode(MODE_DRIVE);
        StartRecordingPlayback(PLAYER_RECORDING_TYPE_DRIVER, "mc_drive");
    }
    else
    {
        SetMode(MODE_SEAT);
        StopRecordingPlayback();
    }
    return 1;
}

// S6b: /s6b langkah 5 RemovePlayerFromVehicle (RPC 71): kembali jalan
public OnNPCExitVehicle()
{
    SetMode(MODE_WALK);
    StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_walk");
    return 1;
}

public OnRecordingPlaybackEnd()
{
    // rakaman lama yang baru diganti (tukar mod kurang 1 s lalu): jangan mula semula apa-apa
    if (GetTickCount() - ModeTick < 1000)
    {
        return 1;
    }
    if (Mode == MODE_DRIVE)
    {
        StartRecordingPlayback(PLAYER_RECORDING_TYPE_DRIVER, "mc_drive");
        return 1;
    }
    if (Mode == MODE_SEAT || Mode == MODE_LOW)
    {
        return 1;  // S9j: mc_low sekali, duduk diam sampai RemovePlayerFromVehicle
    }
    SetMode(MODE_WALK);
    StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_walk");
    return 1;
}
