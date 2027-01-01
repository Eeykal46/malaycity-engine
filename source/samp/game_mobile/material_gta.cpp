// C++, source/samp/game_mobile/material_gta.cpp, semua platform mobile (source GTA 2.10)
// S12d bahan objek server (SetObjectMaterial jenis 1 + warna objek tulang S12c). Ikut client Android lama
// (game/hooks.cpp CObject_Render_hook + MC_ObjMatApplyCB: sebelum objek dilukis, bahan ke-i setiap atomik ditukar
// tekstur / warna, rpGEOMETRYMODULATEMATERIALCOLOR dihidupkan bila warna dipakai, lepas dilukis semua dipulihkan;
// geometri model dikongsi semua salinan) tetapi dari pintu #45 dalam CObject::Render (sebelum + selepas
// CEntity::Render), tiada hook. Tekstur dicari ikut txd + nama dalam pangkalan tekstur mudah alih (find_texture).
// S12e teks bahan: gambar RGBA dari teras (material_text.cpp) jadi tekstur macam plat nombor GTA (CCustomCarPlateMgr:
// RwRasterCreate 8888, lock tulis, RwTextureCreate; bait R, G, B, A = TF_RGBA_8888 / GL_RGBA RQES2Texture). Raster
// tanpa pangkalan tekstur + 8888 = campuran alfa + ujian alfa hidup (_rwGLHandleBlend): latar telus nampak telus.
// Tekstur teks sama (kunci teras) dikongsi semua objek; dibuang bila bahan terakhir yang guna dilepas.
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Objects/CutsceneObject.h"
#include "Code/Objects/Object.h"
#include "RWMBR/SDK/driver/mbr/baintogl.h"
#include "RWMBR/SDK/gl2toes2/emuinternal.h"
#include "RWMBR/SDK/gl2toes2/emushader.h"
#include "RWMBR/SDK/rq/RQTexture.h"
#include "RWMBR/SDK/rq/RQVector.h"
#include "RWMBR/SDK/src/texdb/batexdb.h"
#include "RWMBR/SDK/src/baraster.h"
#include "RWMBR/SDK/src/batextur.h"
#include "RWMBR/SDK/world/baclump.h"
#include "RWMBR/SDK/world/bageomet.h"
#include "RWMBR/SDK/world/bamateri.h"

#include "Code/Core/Timer.h"

#include <cstdlib>
#include <cstring>
#include <unordered_map>

RQVector &GetMaterialParameter(unsigned value);
const RQVector &GetAmbientLightColor();
extern EmuShader *curAssignedShader;
extern float colorInterp;
RwRGBA *GetExtraColorPtr(RpGeometry *pGeom);
const uint32 GetPipelineID(RpAtomic *pAtomic);
namespace
{
int TestMode;       // 0 = seperti biasa, 1 tanpa MODULATE, 2 tanpa warna, 3 tanpa tekstur
int TestOrder;
bool test_on()
{
    static const bool on = getenv("MC_TEST_MATERIALS") != NULL;
    return on;
}
constexpr int Slots = 16;  // MAX_OBJECT_MATERIAL_SLOTS

struct Slot
{
    RwTexture *texture = NULL;  // dipegang (refCount + 1) sampai diganti / objek dibuang
    uint32_t abgr = 0;          // 0 = warna asal
};
struct Entry
{
    Slot slots[Slots];
};
std::unordered_map<const CEntity *, Entry> Registry;
// S12e tekstur teks bahan: kunci -> tekstur (cache pegang satu rujukan, setiap slot satu lagi)
std::unordered_map<uint64_t, RwTexture *> TextTextures;
std::unordered_map<const RwTexture *, uint64_t> TextKeys;

// keadaan asal semasa satu objek dilukis (pulih dalam render_end)
struct SavedMaterial
{
    RpMaterial *material;
    RwTexture *texture;
    RwRGBA color;
};
struct SavedGeometry
{
    RpGeometry *geometry;
    RwUInt32 flags;
};
SavedMaterial Saved[64];
int SavedCount;
SavedGeometry SavedGeometries[16];
int SavedGeometryCount;
const Entry *Applying;

void release(Slot &s)
{
    if (s.texture)
    {
        RwTexture *t = s.texture;
        auto k = TextKeys.find(t);
        if (k != TextKeys.end() && t->refCount <= 2)
        {
            // slot terakhir yang guna tekstur teks ni: buang dari cache juga (rujukan cache + rujukan slot)
            TextTextures.erase(k->second);
            TextKeys.erase(k);
            RwTextureDestroy(t);
        }
        RwTextureDestroy(t);
    }
    s.texture = NULL;
    s.abgr = 0;
}

RwTexture *rgba_texture(int width, int height, const uint8_t *rgba)
{
    RwRaster *raster = RwRasterCreate(width, height, 32, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);
    RwUInt8 *pixels = raster ? RwRasterLock(raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH) : NULL;
    if (!pixels)
    {
        if (raster)
            RwRasterDestroy(raster);
        return NULL;
    }
    const int stride = RwRasterGetStride(raster);
    for (int y = 0; y < height; ++y)
        memcpy(pixels + (size_t)y * stride, rgba + (size_t)y * width * 4, (size_t)width * 4);
    RwRasterUnlock(raster);
    RwTexture *t = RwTextureCreate(raster);
    if (!t)
    {
        RwRasterDestroy(raster);
        return NULL;
    }
    RwTextureSetFilterMode(t, rwFILTERLINEAR);
    return t;
}

RpAtomic *apply_atomic(RpAtomic *atomic, void *)
{
    RpGeometry *g = atomic ? RpAtomicGetGeometry(atomic) : NULL;
    if (!g || !g->matList.materials)
        return atomic;
    int n = g->matList.numMaterials;
    if (n > Slots)
        n = Slots;
    bool colour = false;
    for (int i = 0; i < n; i++)
    {
        RpMaterial *m = g->matList.materials[i];
        const Slot &s = Applying->slots[i];
        if (!m || (!s.texture && !s.abgr))
            continue;
        if (test_on() && ((TestMode == 2 && !s.texture) || (TestMode == 3 && !s.abgr)))
            continue;
        bool seen = false;
        for (int k = 0; k < SavedCount; k++)
            seen = seen || Saved[k].material == m;
        if (!seen)
        {
            if (SavedCount >= 64)
                continue;
            Saved[SavedCount++] = {m, m->texture, m->color};
        }
        if (s.texture && s.texture->raster && !(test_on() && TestMode == 3))
            m->texture = s.texture;
        if (s.abgr && !(test_on() && TestMode == 2))
        {
            m->color.red = (RwUInt8)(s.abgr & 0xFF);
            m->color.green = (RwUInt8)((s.abgr >> 8) & 0xFF);
            m->color.blue = (RwUInt8)((s.abgr >> 16) & 0xFF);
            m->color.alpha = (RwUInt8)((s.abgr >> 24) & 0xFF);
            colour = true;
        }
    }
    if (colour && !(test_on() && TestMode == 1) && !(g->flags & rpGEOMETRYMODULATEMATERIALCOLOR) && SavedGeometryCount < 16)
    {
        SavedGeometries[SavedGeometryCount++] = {g, g->flags};
        g->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
    }
    return atomic;
}
}  // namespace

namespace mcsamp
{
namespace game
{
void materials_set(const CEntity *e, int index, RwTexture *texture, uint32_t abgr)
{
    if (!e || index < 0 || index >= Slots)
    {
        if (texture)
            RwTextureDestroy(texture);
        return;
    }
    Entry &entry = Registry[e];
    release(entry.slots[index]);
    entry.slots[index].texture = texture;
    entry.slots[index].abgr = abgr;
    bool any = false;
    for (const Slot &s : entry.slots)
        any = any || s.texture || s.abgr;
    if (!any)
        Registry.erase(e);
}

// SetObjectMaterial model 0 (wiki SA-MP "Use 0 for alpha"; PC: tekstur "blanktex"): bahan tak nampak langsung. Banyak
// peta guna ni untuk buang sebahagian objek. Tekstur telus 4 x 4 (campuran alfa + ujian alfa: tiada kedalaman ditulis).
RwTexture *blank_texture()
{
    static const uint8_t Clear[4 * 4 * 4] = {};
    static RwTexture *blank;
    if (!blank)
        blank = rgba_texture(4, 4, Clear);
    if (blank)
        blank->refCount++;  // rujukan pemanggil (slot bahan)
    return blank;
}

RwTexture *text_texture_find(uint64_t key)
{
    auto it = TextTextures.find(key);
    if (it == TextTextures.end())
        return NULL;
    it->second->refCount++;  // rujukan pemanggil (slot bahan)
    return it->second;
}

RwTexture *text_texture_create(uint64_t key, int width, int height, const uint8_t *rgba)
{
    if (width <= 0 || height <= 0 || width > 1024 || height > 1024 || !rgba)
        return NULL;
    RwTexture *t = rgba_texture(width, height, rgba);
    if (!t)
        return NULL;
    auto old = TextTextures.find(key);
    if (old != TextTextures.end())
    {
        // tak dijangka (teras tanya cache dulu): tekstur lama kekal untuk slot yang guna, cache tunjuk yang baru
        TextKeys.erase(old->second);
        RwTextureDestroy(old->second);
    }
    TextTextures[key] = t;  // rujukan cache (RwTextureCreate)
    TextKeys[t] = key;
    t->refCount++;  // rujukan pemanggil (slot bahan)
    return t;
}

void materials_clear(const CEntity *e)
{
    auto it = Registry.find(e);
    if (it == Registry.end())
        return;
    for (Slot &s : it->second.slots)
        release(s);
    Registry.erase(it);
}
}  // namespace game
}  // namespace mcsamp

// Pintu #45 (S12d). CObject::Render, sebelum CEntity::Render: bahan objek server ditukar (tekstur / warna).
extern "C" void mc_samp_object_render_begin(void *object)
{
    CObject *o = (CObject *)object;
    SavedCount = 0;
    SavedGeometryCount = 0;
    Applying = NULL;
    if (Registry.empty() || !o || !mc_samp_active())
        return;
    auto it = Registry.find(o);
    RwObject *rw = it != Registry.end() ? o->GetRwObject() : NULL;
    if (!rw)
        return;
    Applying = &it->second;
    if (RwObjectGetType(rw) == rpATOMIC)
        apply_atomic((RpAtomic *)rw, NULL);
    else if (RwObjectGetType(rw) == rpCLUMP)
        RpClumpForAllAtomics((RpClump *)rw, apply_atomic, NULL);
}

// Pintu #45 (S12d). CObject::Render, selepas CEntity::Render: bahan asal dipulihkan (geometri dikongsi model).
static void tell(const char *when, CObject *o, bool swapped)
{
    RwObject *rw = o->GetRwObject();
    if (!rw || RwObjectGetType(rw) != rpATOMIC)
        return;
    RpAtomic *a = (RpAtomic *)rw;
    RpGeometry *g = RpAtomicGetGeometry(a);
    RpMaterial *m = g->matList.materials[0];
    const RwRaster *r = m->texture ? m->texture->raster : NULL;
    const _rwGlRasterExt *x = r ? RASTEREXTFROMRASTER(r) : NULL;
    const TextureDatabaseEntry *e = r ? r->dbEntry : NULL;
    const RQVector &amb = GetMaterialParameter(0x1200), &dif = GetMaterialParameter(0x1201), &emi = GetMaterialParameter(0x1600), &light = GetAmbientLightColor();
    mc_samp_log("TEST %s mode %d order %d object %u model %d %s pipe %08X flags %X night %d light object %d | material %d %d %d %d \"%s\" refs %d raster %p private %X "
                "%dx%d format %d entry status %d flags %X | shader %X material ambient %.2f %.2f %.2f diffuse %.2f %.2f %.2f emission %.2f light %.2f dn %.2f | rep %p",
                when, TestMode, TestOrder, (unsigned)mcsamp::game::object_id_of(o), o->GetModelIndex(), swapped ? "swapped" : "plain", (unsigned)GetPipelineID(a), (unsigned)g->flags,
                GetExtraColorPtr(g) != NULL, (int)o->m_nFlags.bLightObject, m->color.red, m->color.green, m->color.blue, m->color.alpha, m->texture ? m->texture->name : "none",
                m->texture ? (int)m->texture->refCount : 0, (void *)r, r ? (unsigned)r->privateFlags : 0, x && x->tex ? (int)x->tex->GetWidth() : 0, x && x->tex ? (int)x->tex->GetHeight() : 0,
                x && x->tex ? (int)x->tex->GetFormat() : -1, e ? (int)e->status : -1, e ? (unsigned)e->flags : 0, curAssignedShader ? curAssignedShader->GetFlags() : 0,
                amb.x, amb.y, amb.z, dif.x, dif.y, dif.z, emi.x, light.x, colorInterp, (void *)g->repEntry);
}

extern "C" void mc_samp_object_render_end(void *object)
{
    (void)object;
    if (test_on() && object && mc_samp_active())
    {
        static uint32 second;
        static bool talk;
        const uint32 now = CTimer::GetTimeInMilliseconds();
        static uint32 last;
        if (now != last)  // frame baru
        {
            last = now;
            TestOrder = 0;
            talk = now / 1000 != second;
            second = now / 1000;
            const int mode = (int)(now / 4000 % 4);
            if (mode != TestMode)
                mc_samp_log("TEST mode %d", mode);
            TestMode = mode;
        }
        ++TestOrder;
        if (talk && mcsamp::game::object_id_of((CObject *)object) != 0xFFFF)
            tell("drawn", (CObject *)object, SavedCount > 0);
    }
    for (int k = SavedCount - 1; k >= 0; k--)
    {
        Saved[k].material->texture = Saved[k].texture;
        Saved[k].material->color = Saved[k].color;
    }
    for (int k = SavedGeometryCount - 1; k >= 0; k--)
        SavedGeometries[k].geometry->flags = SavedGeometries[k].flags;
    SavedCount = 0;
    SavedGeometryCount = 0;
    Applying = NULL;
}
