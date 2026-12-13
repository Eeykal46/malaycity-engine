// PAWN, mc/samp/test/npc/mc_walk.pwn, skrip NPC samp-server 0.3.7 (samp-npc), include a_npc.
// Ujian S3: NPC MC_Walker (ConnectNPC dalam mc_test.pwn bila server.cfg maxnpc 1) main rakaman on-foot
// npcmodes/recordings/mc_walk.rec (jana dengan npc/make_rec.py) berulang-ulang: jalan ke timur di jalan depan rumah
// CJ, berhenti, lari balik ke barat. S5b: mesej "MC_S5B_SHOW" dari gamemode = main mc_show.rec sekali (special
// action), kemudian kembali jalan. Compile di CI (.github/workflows/pawn.yml), .amx dalam artifact "amx" folder
// npcmodes.
#include <a_npc>

main()
{
}

new bool:ShowOn, ShowTick;

public OnNPCSpawn()
{
    StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_walk");
    return 1;
}

// S5b: gamemode (mc_test.pwn /s5b langkah 16) hantar "MC_S5B_SHOW": main rakaman mc_show (special action) sekali
public OnClientMessage(color, text[])
{
    if (!strcmp(text, "MC_S5B_SHOW"))
    {
        ShowOn = true;
        ShowTick = GetTickCount();
        StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_show");
    }
    return 1;
}

public OnRecordingPlaybackEnd()
{
    // rakaman jalan yang diganti mc_show tamat serta-merta: jangan mula semula mc_walk
    if (ShowOn && GetTickCount() - ShowTick < 1000)
    {
        return 1;
    }
    ShowOn = false;
    StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_walk");
    return 1;
}
