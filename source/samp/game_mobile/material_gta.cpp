// C++, source/samp/game_mobile/material_gta.cpp, semua platform (source GTA mudah alih 2.10)
// S12d bahan objek server (SetObjectMaterial jenis 1 + warna objek tulang S12c). Sebelum objek dilukis (pintu #45 dalam CObject::Render, #207
// dalam CVisibilityPlugins::RenderEntity untuk yang sedang pudar), bahan ke-i setiap atomik ditukar tekstur / warna; lepas dilukis semua
// dipulihkan (geometri model dikongsi semua salinan). Tekstur dicari ikut txd + nama dalam pangkalan tekstur mudah alih (find_texture).
//
// Warna (1 Jan 2027). Pelukis GTA mudah alih hanya mengira warna bahan untuk objek yang disinari matahari (verteks bernormal). Dinding dan
// lantai peta tiada normal: cahayanya sudah siap dalam verteks, dan warna bahannya tak pernah sampai ke kad grafik. Lebih teruk, tekstur
// bertanda "camnormals" (pokok; banyak tekstur SA-MP juga) dilukis HITAM bila warna bahannya berbeza daripada objek sebelumnya. Jadi warna
// server didarab di hujung sekali dengan apa-apa cahaya objek tu (MaterialDiffuse shader), pintu #205 dan #206. Ujian:
// tools/gta_harness/draw_check.cpp (pelukis dan shader GTA yang sebenar).
//
// S12e teks bahan: gambar RGBA dari teras (material_text.cpp) jadi tekstur macam plat nombor GTA (CCustomCarPlateMgr:
// RwRasterCreate 8888, lock tulis, RwTextureCreate; bait R, G, B, A = TF_RGBA_8888 / GL_RGBA RQES2Texture). Raster
// tanpa pangkalan tekstur + 8888 = campuran alfa + ujian alfa hidup (_rwGLHandleBlend): latar telus nampak telus.
// Tekstur teks sama (kunci teras) dikongsi semua objek; dibuang bila bahan terakhir yang guna dilepas.
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Objects/CutsceneObject.h"
#include "Code/Objects/Object.h"
#include "RWMBR/SDK/src/baraster.h"
#include "RWMBR/SDK/src/batextur.h"
#include "RWMBR/SDK/world/baclump.h"
#include "RWMBR/SDK/world/bageomet.h"
#include "RWMBR/SDK/world/bamateri.h"

#include <cstring>
#include <unordered_map>

extern RwRGBAReal openglAmbientLight;   // opengllights.cpp: cahaya sekeliling frame ni
void SetMaterialDirty(bool withValue);  // EmuLighting.cpp

namespace
{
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
    uint32_t tint;  // ABGR warna server, 0 = tiada
    bool unlit;     // geometrinya tak disinari langsung: hanya warna verteksnya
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
const SavedMaterial *Drawing;  // bahan yang sedang dilukis, kalau cahayanya dikira di sini; NULL = cara GTA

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

SavedMaterial *save(RpMaterial *m)
{
    for (int k = 0; k < SavedCount; k++)
        if (Saved[k].material == m)
            return &Saved[k];
    if (SavedCount >= 64)
        return NULL;
    SavedMaterial *saved = &Saved[SavedCount++];
    *saved = {m, m->texture, m->color, 0, false};
    return saved;
}

RpAtomic *apply_atomic(RpAtomic *atomic, void *)
{
    RpGeometry *g = atomic ? RpAtomicGetGeometry(atomic) : NULL;
    if (!g || !g->matList.materials)
        return atomic;
    const int n = g->matList.numMaterials;
    bool colour = false;
    for (int i = 0; i < n && i < Slots; i++)
    {
        RpMaterial *m = g->matList.materials[i];
        const Slot &s = Applying->slots[i];
        SavedMaterial *saved = m && (s.texture || s.abgr) ? save(m) : NULL;
        if (!saved)
            continue;
        if (s.texture && s.texture->raster)
            m->texture = s.texture;
        if (s.abgr)
        {
            m->color.red = (RwUInt8)(s.abgr & 0xFF);
            m->color.green = (RwUInt8)((s.abgr >> 8) & 0xFF);
            m->color.blue = (RwUInt8)((s.abgr >> 16) & 0xFF);
            m->color.alpha = (RwUInt8)((s.abgr >> 24) & 0xFF);
            saved->tint = s.abgr;
            colour = true;
        }
    }
    // Tanpa bendera cahaya GTA tak mengira bahan langsung. Cahaya dihidupkan untuk semua bahannya, tapi kosong: tinggal warna verteks.
    if (colour && !(g->flags & rpGEOMETRYLIGHT) && SavedGeometryCount < 16)
    {
        SavedGeometries[SavedGeometryCount++] = {g, g->flags};
        g->flags |= rpGEOMETRYLIGHT;
        for (int i = 0; i < n; i++)
            if (RpMaterial *m = g->matList.materials[i])
                if (SavedMaterial *saved = save(m))
                    saved->unlit = true;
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

// Pintu #45 (CObject::Render) dan #207 (CVisibilityPlugins::RenderEntity, objek yang sedang pudar masuk / keluar). Sebelum dilukis: bahan objek
// server ditukar (tekstur / warna).
extern "C" void mc_samp_object_render_begin(void *object)
{
    CEntity *e = (CEntity *)object;
    SavedCount = 0;
    SavedGeometryCount = 0;
    Applying = NULL;
    Drawing = NULL;
    if (Registry.empty() || !e || !mc_samp_active())
        return;
    auto it = Registry.find(e);
    RwObject *rw = it != Registry.end() ? e->GetRwObject() : NULL;
    if (!rw)
        return;
    Applying = &it->second;
    if (RwObjectGetType(rw) == rpATOMIC)
        apply_atomic((RpAtomic *)rw, NULL);
    else if (RwObjectGetType(rw) == rpCLUMP)
        RpClumpForAllAtomics((RpClump *)rw, apply_atomic, NULL);
}

// Selepas dilukis: bahan asal dipulihkan (geometri dikongsi model).
extern "C" void mc_samp_object_render_end(void *object)
{
    (void)object;
    for (int k = SavedCount - 1; k >= 0; k--)
    {
        Saved[k].material->texture = Saved[k].texture;
        Saved[k].material->color = Saved[k].color;
    }
    for (int k = SavedGeometryCount - 1; k >= 0; k--)
        SavedGeometries[k].geometry->flags = SavedGeometries[k].flags;
    if (Drawing)
        SetMaterialDirty(true);  // objek seterusnya menghantar cahayanya sendiri, walaupun nilainya kebetulan sama
    SavedCount = 0;
    SavedGeometryCount = 0;
    Applying = NULL;
    Drawing = NULL;
}

// Pintu #206, EmuShader (ImplShader.cpp). Warna server untuk shader tanpa cahaya berarah: GTA tak pernah menghantar diffuse untuknya, jadi
// nilainya sentiasa putih.
extern "C" const float *mc_samp_material_tint(void)
{
    static float color[4];
    const uint32_t tint = Drawing && Drawing->tint ? Drawing->tint : 0xFFFFFFFF;
    for (int i = 0; i < 4; i++)
        color[i] = (float)((tint >> (8 * i)) & 0xFF) / 255.0f;
    return color;
}

// Pintu #205. _rwOpenGLLightsSetMaterialProperties, selepas GTA mengira: bahan berwarna server mendapat cahaya penuh (tanpa warnanya), dan
// warnanya dalam diffuse, yang shader darab di hujung sekali.
extern "C" void mc_samp_material_light(const void *material, unsigned flags, float *diffuse, float *ambient)
{
    const SavedMaterial *before = Drawing;
    Drawing = NULL;
    for (int k = 0; k < SavedCount; k++)
        if (Saved[k].material == material && (Saved[k].tint || Saved[k].unlit))
            Drawing = &Saved[k];
    if (Drawing != before)
        SetMaterialDirty(true);  // dihantar walaupun cahayanya sama dengan bahan sebelumnya
    if (!Drawing)
        return;
    const RwSurfaceProperties &p = Drawing->material->surfaceProps;
    const float light[3] = {openglAmbientLight.red, openglAmbientLight.green, openglAmbientLight.blue};
    const float *tint = mc_samp_material_tint();
    for (int i = 0; i < 3; i++)
    {
        diffuse[i] = p.diffuse * tint[i];
        ambient[i] = Drawing->unlit ? 0.0f : p.ambient * light[i];
    }
    diffuse[3] = tint[3];
    // geometri dengan warna verteks: lut sinarnya dikira sekali di hujung shader (AlphaModulate)
    ambient[3] = flags & rpGEOMETRYPRELIT ? 1.0f : tint[3];
}

// Pintu #206. Geometri tanpa cahaya: shader biasa, tanpa matahari dan tanpa cahaya pokok (kedua-duanya membuang warna verteksnya).
extern "C" int mc_samp_material_unlit(void)
{
    return Drawing && Drawing->unlit ? 1 : 0;
}

// Pintu #206. Shader "camnormals": GTA mendarab lut sinar dua kali (geometri dengan warna verteks) atau tak langsung (tanpa).
extern "C" void mc_samp_material_opacity(float *opacity, const float *ambient)
{
    if (Drawing)
        *opacity = ambient[3];
}
