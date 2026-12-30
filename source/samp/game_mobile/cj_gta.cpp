// C++, source/samp/game_mobile/cj_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a, PC)
// Skin 0 = CJ macam SA-MP PC. Model 0 dalam arkib GTA ("player.dff") hanya tulang dengan satu segi tiga: rupa CJ dibina dari fail baju
// (TEXDB\PLAYER.IMG). main.scm SA-MP memakaikan VEST, JEANS, SNEAKER dan mukanya, kemudian COMMAND_BUILD_PLAYER_MODEL, sekali masa game
// mula. Lepas tu model 0 siap untuk semua orang: pemain sendiri, pemain lain, NPC, aktor, gambar model.
// Client Android lama mematikan dua fungsi ni terus, jadi setiap orang dengan skin 0 halimunan.
#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/PedModelInfo.h"
#include "Code/Peds/PlayerPed.h"
#include "OSWrapper/OS_BASE/OS/OSFile.h"

namespace
{
bool Files;  // CClothes::Init dah jalan

bool exists(const char *name)
{
    OSFile f = NULL;
    if (OS_FileOpen(OSFDA_Storage, &f, name, OSFAT_Read) != OSFE_NoError || !f)
        return false;
    OS_FileClose(f);
    return true;
}

RpAtomic *add_vertices(RpAtomic *a, void *total)
{
    *(int *)total += RpGeometryGetNumVertices(RpAtomicGetGeometry(a));
    return a;
}

bool built()
{
    RpClump *clump = ((CPedModelInfo *)CModelInfo::GetModelInfo(0))->GetClump();
    int vertices = 0;
    if (clump)
        RpClumpForAllAtomics(clump, add_vertices, &vertices);
    return vertices > 100;
}
}  // namespace

// CClothes::Init: arkib + peraturan baju
extern "C" int mc_samp_cj_init(void)
{
    if (!mc_samp_active())
        return 1;
    Files = exists("TEXDB\\PLAYER.IMG") && exists("DATA\\CLOTHES.DAT");
    if (!Files)
        mc_samp_log("skin 0 (CJ): TEXDB\\PLAYER.IMG or DATA\\CLOTHES.DAT is missing, he cannot be built");
    return Files;
}

// CClothes::RebuildPlayer: sekali sahaja, untuk model 0. Selepas mati, tukar interior dan seumpamanya GTA minta lagi: SA-MP PC pun tak
// membina semula
extern "C" int mc_samp_cj_build(void *player, int archive)
{
    if (!mc_samp_active())
        return 1;
    CPlayerPed *p = (CPlayerPed *)player;
    if (!Files || !p || p->GetModelIndex() != 0 || !p->GetRwObject() || built())
        return 0;
    if (archive <= 0)  // CStreaming::AddImageToList: lapan tempat, 0 = penuh
    {
        mc_samp_log("skin 0 (CJ): no free archive slot for TEXDB\\PLAYER.IMG, he cannot be built");
        return 0;
    }
    mc_samp_log("skin 0 (CJ): built from the clothes files (vest, jeans, sneakers), like SA-MP on PC");
    return 1;
}
