// C++, tools/gta_harness/texture_check.cpp, Linux x86_64 (dibina oleh run.sh; perlu libgles-dev, libegl-dev dan Mesa).
// Tekstur ikut nama (source/samp/game_mobile/texture_gta.cpp) dengan pangkalan tekstur GTA yang SEBENAR dan baris sebenar dari senarai di hosting.
// Nama yang sama ada dalam beberapa pangkalan dan TXD: server mesti dapat gambar TXD yang dia sebut, tak kira model apa yang GTA baru muat.
#define protected public
#define private public
#include "tools/gta_harness/harness.h"
#include "tools/gta_harness/screen.h"

#include "Code/ModelInfo/AtomicModelInfo.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Renderer/Streaming.h"
#include "Code/RwStuff/TxdStore.h"
#include "RWMBR/SDK/src/baraster.h"
#include "RWMBR/SDK/src/batextur.h"
#include "RWMBR/SDK/src/texdb/batexdb.h"

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

extern char gCdImageNames[][64];
namespace mcsamp
{
namespace game
{
RwTexture *find_sprite(const char *txd, const char *texture, const char **from);
RwTexture *find_texture(int model, const char *txd, const char *texture, const char **from);
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active() { return 1; }
extern "C" int mc_samp_on() { return 1; }

namespace
{
// Baris sebenar dari texdb/<nama>/<nama>.txt (1 Jan 2027), lebar dan tinggi dikecilkan
struct Database
{
    const char *name;
    std::vector<const char *> lines;
    TextureDatabaseRuntime *db;
};
Database Databases[] = {
    {"txd", {"\"white\" format=4", "\"white_LD_SPAC\" \"affiliate=blkdot\"", "\"blkdot\" format=4", "\"cd10c\" hassibling=1", "\"cd10c_LD_DUAL\" alphamode=2", "\"smoke\" alphamode=2"}},
    {"samp", {"\"white\" \"affiliate=invisible\"", "\"White\" \"affiliate=invisible\"", "\"invisible\" alphamode=2", "\"easter_egg01\" camnorm=1", "\"711_walltemp\" camnorm=1",
              "\"concretenewb256\" \"affiliate=concrete12\"", "\"concrete12\" camnorm=1", "\"gtasamapbit1\" alphamode=2"}},
    {"mobile", {"\"white\" format=4", "\"WhiteCircle\" alphamode=2"}},
    {"gta3", {"\"white\" \"affiliate=kart924bit16\" hassibling=1", "\"kart924bit16\" format=4", "\"white_SFSE_hubstuff\" alphamode=2", "\"CJ_WOODDOOR3\" alphamode=2",
              "\"concretenewb256\" hassibling=1", "\"concretenewb256_LAn2\" format=4", "\"smoke\" alphamode=2", "\"Bow_Abattoir_Conc2\" format=4"}},
    {"gta_int", {"\"white\" format=4", "\"CJ_WOODDOOR3\" format=4", "\"711_walltemp\" format=4", "\"concretenewb256\" format=4", "\"Bow_Abattoir_Conc2\" format=4"}},
};
constexpr int Count = sizeof Databases / sizeof *Databases;

void build()
{
    for (Database &d : Databases)
    {
        TextureDatabaseRuntime *db = d.db = new TextureDatabaseRuntime(d.name);
        TextureCategory category = {};
        db->categories.Add(category);
        for (const char *line : d.lines)
        {
            char copy[256];
            strcpy(copy, line);
            db->LoadEntry(copy, true);
        }
        db->SortEntries(true);
        for (unsigned i = 0; i < db->entries.n(); ++i)
        {
            TextureDatabaseEntry &e = db->entries[i];
            if (e.IsAffiliate())
                continue;
            RwRaster *raster = RwRasterCreate(4, 4, 32, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);
            memset(RwRasterLock(raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH), 200, 4 * 4 * 4);
            RwRasterUnlock(raster);
            e.instance = RwTextureCreate(raster);
            RwTextureSetName(e.instance, e.name);
            raster->dbEntry = &e;
            e.status = S_FullyLoaded;
        }
        TextureDatabaseRuntime::loaded.Add(db);
    }
}

// "gta3/kart924bit16" untuk satu tekstur, "" = tiada
std::string place(const RwTexture *t)
{
    for (const Database &d : Databases)
        for (unsigned i = 0; t && i < d.db->entries.n(); ++i)
            if (!d.db->entries[i].IsAffiliate() && d.db->entries[i].instance == t)
                return std::string(d.name) + "/" + d.db->entries[i].name;
    return "";
}

void model(int id, int archive)
{
    CModelInfo::AddAtomicModel(id);
    CStreaming::ms_aInfoForModel[id].SetCdPosnAndSize(((uint32)archive << 24) | 5, 10);
}

// Apa-apa keadaan yang GTA boleh tinggalkan: beberapa pangkalan hidup, dalam turutan apa pun, dengan nama TXD apa pun
void leave_anything(unsigned &seed)
{
    TextureDatabaseRuntime::registered.Clear();
    for (int n = rand_r(&seed) % (Count + 1); n > 0; --n)
        TextureDatabaseRuntime::Register(Databases[rand_r(&seed) % Count].db);
    static const char *const Names[] = {"", "ld_spac", "LD_SPAC", "sfse_hubstuff", "SFSE_hubstuff", "LAn2"};
    TextureDatabaseRuntime::SetParentName(Names[rand_r(&seed) % 6]);
}

struct Wanted
{
    int model;  // 0 = sprite TextDraw
    const char *txd, *texture, *right, *what;
};
const Wanted Cases[] = {
    {0, "ld_spac", "white", "txd/white", "TextDraw LD_SPAC:white, the white box of most server screens"},
    {0, "LD_SPAC", "White", "txd/white", "the same in capitals"},
    {0, "ld_dual", "cd10c", "txd/cd10c_LD_DUAL", "a card that two TXDs have"},
    {0, "ld_card", "cd10c", "txd/cd10c", "the same card from the other TXD"},
    {0, "samaps", "gtasamapbit1", "samp/gtasamapbit1", "a sprite of SA-MP itself"},
    {0, "ld_spac", "nothing", "", "a sprite that does not exist"},
    {10765, "airportgnd_sfse", "white", "gta3/kart924bit16", "SetObjectMaterial white from a GTA model"},
    {3000, "sfse_hubstuff", "white", "gta3/white_SFSE_hubstuff", "white of another GTA model"},
    {3000, "SFSE_HUBSTUFF", "WHITE", "gta3/white_SFSE_hubstuff", "the same in capitals"},
    {14000, "ab_wooziec", "711_walltemp", "gta_int/711_walltemp", "a wall from a GTA interior"},
    {19353, "all_walls", "711_walltemp", "samp/711_walltemp", "the same name from a SA-MP model"},
    {19000, "samp_black", "White", "samp/invisible", "the invisible white of SA-MP"},
    {19341, "egg_texts", "easter_egg01", "samp/easter_egg01", "the Easter egg"},
    {14000, "cj_doors", "cj_wooddoor3", "gta_int/CJ_WOODDOOR3", "a door from an interior, small letters"},
    {3000, "cj_doors", "CJ_WOODDOOR3", "gta3/CJ_WOODDOOR3", "a door from outside"},
    {3000, "lan2", "concretenewb256", "gta3/concretenewb256_LAn2", "concrete of one town"},
    {3000, "lan", "concretenewb256", "gta3/concretenewb256", "concrete of the others"},
    {19999, "airportgnd_sfse", "white", "gta3/kart924bit16", "a model number that does not exist"},
    {3000, "x", "easter_egg01", "samp/easter_egg01", "a texture that is not in the archive of that model"},
    {3000, "x", "nothing", "", "a texture that does not exist"},
};

void server_textures()
{
    namespace game = mcsamp::game;
    for (const Wanted &w : Cases)
    {
        unsigned seed = 1;
        int wrong = 0;
        std::string other;
        for (int n = 0; n < 400; ++n)
        {
            leave_anything(seed);
            const std::string parent = TextureDatabaseRuntime::curParentName;
            const unsigned on = TextureDatabaseRuntime::registered.n();
            const char *from = "";
            RwTexture *t = w.model ? game::find_texture(w.model, w.txd, w.texture, &from) : game::find_sprite(w.txd, w.texture, &from);
            const std::string got = place(t);
            const bool good = got == w.right && parent == TextureDatabaseRuntime::curParentName && on == TextureDatabaseRuntime::registered.n() &&
                              got.compare(0, strlen(from), from) == 0 && (!t || t->refCount == 2);
            if (!good && ++wrong == 1)
                other = got;
            if (t)
                RwTextureDestroy(t);
        }
        char text[300];
        snprintf(text, sizeof text, "%s: %s%s%s", w.what, *w.right ? w.right : "none", wrong ? ", not " : "", other.c_str());
        check(!wrong, text);
    }
}

// Model GTA dan SA-MP sendiri (CStreaming::ConvertBufferToObject): SetCurrentTxd, lalu RwTextureRead setiap bahan. Antara dua model, HUD
// (ikon senjata, petak radar) menghidupkan gta3 dan model kereta menghidupkan txd, dan tak mematikannya semula.
void models_loaded_by_gta()
{
    CTxdStore::Initialise();
    const int slot = CTxdStore::AddTxdSlot("some_txd", "txd", false);
    static const char *const Right[Count] = {"txd/white", "samp/invisible", "mobile/white", "gta3/kart924bit16", "gta_int/white"};
    TextureDatabaseRuntime::registered.Clear();
    unsigned seed = 2;
    int wrong = 0;
    for (int n = 0; n < 2000; ++n)
    {
        const int which = rand_r(&seed) % Count;
        if (rand_r(&seed) % 2)
            TextureDatabaseRuntime::Register(TextureDatabaseRuntime::GetDatabase("gta3"));
        if (rand_r(&seed) % 4 == 0)
            TextureDatabaseRuntime::Register(TextureDatabaseRuntime::GetDatabase("txd"));
        CTxdStore::SetCurrentTxd(slot, Databases[which].name);
        RwTexture *t = RwTextureRead("white", "");
        wrong += place(t) != Right[which];
        if (t)
            RwTextureDestroy(t);
    }
    char text[200];
    snprintf(text, sizeof text, "models loaded one after another: %d of 2000 took a texture of the same name from another archive", wrong);
    check(!wrong, text);
}

// Tekstur yang dipakai semula sebelum sempat dipadam mesti boleh dipadam kemudian (kalau tak, memori penuh selepas lama bermain)
void used_again_and_freed()
{
    TextureDatabaseRuntime *db = TextureDatabaseRuntime::GetDatabase("gta3");
    unsigned seed = 3;
    std::vector<RwTexture *> held;
    for (int n = 0; n < 3000; ++n)
    {
        if (held.empty() || rand_r(&seed) % 2)
        {
            unsigned i;
            do
                i = rand_r(&seed) % db->entries.n();
            while (db->entries[i].IsAffiliate());
            RwTexture *t = db->GetRWTexture(i);
            t->refCount++;
            held.push_back(t);
        }
        else
        {
            std::swap(held[rand_r(&seed) % held.size()], held.back());
            RwTextureDestroy(held.back());
            held.pop_back();
        }
    }
    for (RwTexture *t : held)
        RwTextureDestroy(t);
    unsigned entries = 0;
    for (unsigned i = 0; i < db->entries.n(); ++i)
        entries += !db->entries[i].IsAffiliate();
    const unsigned waiting = db->deletionQueue.n();
    db->DeleteTextures(1 << 30);
    unsigned left = 0;
    for (unsigned i = 0; i < db->entries.n(); ++i)
        left += !db->entries[i].IsAffiliate() && db->entries[i].instance;
    char text[200];
    snprintf(text, sizeof text, "%u textures used and dropped again and again: %u can be freed, %u stay in memory for good", entries, waiting, left);
    check(waiting == entries && !left, text);
}
}  // namespace

int main()
{
    if (!start_engine())
        return 1;
    strcpy(gCdImageNames[0], "TEXDB\\GTA3.IMG");
    strcpy(gCdImageNames[1], "TEXDB\\GTA_INT.IMG");
    strcpy(gCdImageNames[2], "TEXDB\\SAMP.IMG");
    CModelInfo::Initialise();
    CStreamingInfo::SetArrayBase(CStreaming::ms_aInfoForModel);
    build();
    model(10765, 0), model(3000, 0), model(14000, 1), model(19353, 2), model(19000, 2), model(19341, 2);
    server_textures();
    models_loaded_by_gta();
    used_again_and_freed();
    printf("texture_check: %d checks failed\n", Failed);
    return Failed != 0;
}
