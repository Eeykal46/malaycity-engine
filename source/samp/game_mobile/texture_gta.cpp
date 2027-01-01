// C++, source/samp/game_mobile/texture_gta.cpp, semua platform (source GTA mudah alih 2.10)
// Tekstur ikut nama TXD + nama tekstur, macam SA-MP PC: sprite TextDraw "ld_spac:white" (S11b) dan bahan objek SetObjectMaterial (S12d).
//
// Telefon tiada fail TXD. Semua tekstur duduk dalam beberapa pangkalan (texdb): gta3, gta_int, samp, txd (sprite models/txd), mobile ...
// Nama yang sama dalam beberapa TXD dengan gambar berlainan disimpan "tekstur_TXD" (974 nama dalam gta3). 88 nama ada dalam gta3 dan
// gta_int dengan gambar berlainan; 274 nama GTA ada juga dalam samp, dengan mutu dan cahaya lain ("camnormals").
//
// Dulu (sampai 1 Jan 2027) kita guna TextureDatabaseRuntime::GetTexture: ia mencari dalam SEMUA pangkalan yang kebetulan hidup dan mengambil
// yang terakhir. "white" ada dalam lima pangkalan dan yang dalam samp ialah gambar telus: kotak "LD_SPAC:white" server dan dinding berwarna
// hilang, atau tidak, ikut model apa yang GTA muat sesaat sebelum tu. Sekarang satu pangkalan dalam satu masa: tempat model yang server sebut
// (arkibnya), kemudian yang lain ikut susunan tetap. Huruf besar / kecil tak dikira (PC pun tak), yang sama tepat didahulukan.
// Ujian: tools/gta_harness/texture_check.cpp.
#include "remote_gta.h"

#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Renderer/Streaming.h"
#include "RWMBR/SDK/src/texdb/batexdb.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <strings.h>
#include <utility>
#include <vector>

namespace
{
// Nama setiap pangkalan ikut hash huruf kecil (12,445 nama gta3 = 100 KB). Dibina sekali: senarai pangkalan tak berubah selepas dimuat.
struct Names
{
    TextureDatabaseRuntime *db;
    std::vector<std::pair<uint32_t, uint32_t>> entries;  // hash -> nombor entri, tersusun
};
std::vector<Names> Known;

uint32_t hash_of(const char *name)
{
    uint32_t h = 2166136261u;
    for (; *name; ++name)
        h = (h ^ (uint32_t)std::tolower((unsigned char)*name)) * 16777619u;
    return h;
}

const Names &names_of(TextureDatabaseRuntime *db)
{
    for (const Names &n : Known)
        if (n.db == db)
            return n;
    Names n{db, {}};
    n.entries.reserve(db->entries.n());
    for (unsigned i = 0; i < db->entries.n(); ++i)
        if (db->entries[i].name)
            n.entries.push_back({hash_of(db->entries[i].name), i});
    std::sort(n.entries.begin(), n.entries.end());
    Known.push_back(std::move(n));
    return Known.back();
}

int find(TextureDatabaseRuntime *db, const std::string &name)
{
    const std::vector<std::pair<uint32_t, uint32_t>> &entries = names_of(db).entries;
    const uint32_t hash = hash_of(name.c_str());
    int found = -1;
    for (auto it = std::lower_bound(entries.begin(), entries.end(), std::make_pair(hash, 0u)); it != entries.end() && it->first == hash; ++it)
    {
        const char *known = db->entries[it->second].name;
        if (!strcmp(known, name.c_str()))
            return (int)it->second;
        if (found < 0 && !strcasecmp(known, name.c_str()))
            found = (int)it->second;
    }
    return found;
}

// TextureDatabaseRuntime::GetEntry + GetTexture untuk satu pangkalan: "affiliate" = nama lain untuk gambar yang sama, "hassibling" = ada
// gambar lain dengan nama yang sama, disimpan "tekstur_TXD"
int entry_of(TextureDatabaseRuntime *db, const std::string &texture, const std::string &txd)
{
    bool others = false;
    const int plain = find(db, texture);
    int entry = plain;
    for (int step = 0; entry >= 0 && step < 8; ++step)
    {
        others = others || db->entries[entry].HasSiblings();
        if (!db->entries[entry].IsAffiliate())
            break;
        entry = find(db, db->entries[entry].matchingName);
    }
    if ((plain < 0 || others) && !txd.empty())
    {
        int own = find(db, texture + "_" + txd);
        for (int step = 0; own >= 0 && step < 8 && db->entries[own].IsAffiliate(); ++step)
            own = find(db, db->entries[own].matchingName);
        if (own >= 0)
            entry = own;
    }
    return entry >= 0 && !db->entries[entry].IsAffiliate() ? entry : -1;
}

RwTexture *texture_in(const char *database, const std::string &texture, const std::string &txd)
{
    TextureDatabaseRuntime *db = TextureDatabaseRuntime::GetDatabase(database);
    const int entry = db ? entry_of(db, texture, txd) : -1;
    RwTexture *t = entry >= 0 ? db->GetRWTexture(entry) : NULL;
    if (t)
        t->refCount++;  // macam RwTextureRead: dipegang sampai RwTextureDestroy
    return t;
}

template <size_t Count>
RwTexture *first_of(const char *const (&databases)[Count], const std::string &texture, const std::string &txd, const char **from)
{
    for (const char *name : databases)
        if (RwTexture *t = texture_in(name, texture, txd))
        {
            *from = name;
            return t;
        }
    return NULL;
}
}  // namespace

namespace mcsamp
{
namespace game
{
// SA-MP PC membuka models/txd/<txd>.txd: dalam pangkalan "txd". Selebihnya: TXD SA-MP sendiri, kemudian apa-apa yang ada nama tu.
RwTexture *find_sprite(const char *txd, const char *texture, const char **from)
{
    static const char *const Order[] = {"txd", "samp", "mobile", "gta3", "gta_int", "menu", "player", "cutscene"};
    return first_of(Order, texture, txd, from);
}

// SetObjectMaterial: tekstur duduk dalam TXD model yang server sebut, jadi dalam pangkalan arkib model tu (gta3.img, gta_int.img, samp.img)
RwTexture *find_texture(int model, const char *txd, const char *texture, const char **from)
{
    static const char *const Order[] = {"gta3", "gta_int", "samp", "txd", "mobile", "menu", "player", "cutscene"};
    if (model > 0 && model < NUM_MODEL_INFOS && CModelInfo::GetModelInfo(model))
    {
        static char archive[64];
        strncpy(archive, CStreaming::GetModelCDName(model), sizeof(archive) - 1);
        if (RwTexture *t = texture_in(archive, texture, txd))
        {
            *from = archive;
            return t;
        }
    }
    return first_of(Order, texture, txd, from);
}
}  // namespace game
}  // namespace mcsamp
