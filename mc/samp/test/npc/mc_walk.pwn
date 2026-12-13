// PAWN, mc/samp/test/npc/mc_walk.pwn, skrip NPC samp-server 0.3.7 (samp-npc), include a_npc.
// Ujian S3: NPC MC_Walker (ConnectNPC dalam mc_test.pwn bila server.cfg maxnpc 1) main rakaman on-foot
// npcmodes/recordings/mc_walk.rec (jana dengan npc/make_rec.py) berulang-ulang: jalan ke timur di jalan depan rumah
// CJ, berhenti, lari balik ke barat. Compile di CI (.github/workflows/pawn.yml), .amx dalam artifact "amx" folder
// npcmodes.
#include <a_npc>

main()
{
}

public OnNPCSpawn()
{
    StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_walk");
    return 1;
}

public OnRecordingPlaybackEnd()
{
    StartRecordingPlayback(PLAYER_RECORDING_TYPE_ONFOOT, "mc_walk");
    return 1;
}
