// C++, source/samp/game_mobile/nametags_gta.cpp, semua platform mobile (source GTA 2.10)
// S3 nametag gaya B (pilihan user 13 Dis 2026) dilukis dalam pas 2D GTA: pintu mc_samp_draw_2d (Render2dStuff, lepas
// HUD + butang sentuh, sebelum CFont::RenderFontBuffer, jadi teks GTA kekal di atas). Susun atur dari teras
// (source/samp/core/nametags.cpp, sama dengan alat semak tools/nametag_check). Tekstur atlas fon dicipta macam plat nombor
// GTA (CCustomCarPlateMgr: RwRasterCreate 8888, lock tulis, RwTextureCreate), RGB putih + alfa liputan glyph; segi
// empat CSprite2d::DrawRect, glyph CSprite2d::AddToBuffer (satu kumpulan setiap tag, 1 texel = 1 piksel).
// Kedudukan ikut SA-MP / client lama (playertags.cpp): tulang 8 (BONETAG_JAW enum DWARF; mod PC panggil BONE_HEAD),
// z + 0.25 + jarak x 0.0475, CSprite::CalcScreenCoors, buang kalau z < 1. Jarak lukis + garis pandang (bangunan +
// objek, disimpan 150 ms setiap pemain) ikut InitGame. Pemain jauh dilukis dulu, dekat di atas.
// S4: gelembung chat (RPC 59, source/samp/core/chat.cpp) atas nametag di titik sauh yang sama, ikut jarak gelembung sendiri
// (bukan jarak / garis pandang nametag), juga bila nametag disorok.
// S15b: label 3D server (source/samp/core/labels.cpp pilih + letak) dengan fon + atlas yang sama, semua label satu kumpulan.
// S19b: teks + garis bantuan /dl dan /ctd (source/samp/core/debug_text.cpp) dilukis bersama label.
#include "remote_gta.h"

#include "mc_samp.h"
#include "../core/chat.h"
#include "../core/debug_text.h"
#include "../core/game.h"
#include "../core/labels.h"
#include "../core/nametags.h"
#include "../core/network.h"
#include "../core/remote_players.h"
#include "../core/text.h"

#include "Code/Core/Camera.h"
#include "Code/Core/World.h"
#include "Code/Peds/Ped.h"
#include "Code/Renderer/Sprite.h"
#include "Code/Renderer/sprite2d.h"
#include "Code/skeleton/skeleton.h"
#include "RWMBR/SDK/src/baraster.h"
#include "RWMBR/SDK/src/batextur.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace
{
constexpr uint32_t BoneTag = 8;      // SA-MP GetBonePosition(8)
constexpr uint32_t LosCacheMs = 150;  // client lama MALAYCITY (29 Okt, prestasi)

struct Los
{
    uint32_t time = 0;
    bool clear = false;
};

struct Visible
{
    float dist, x, y;
    bool has_tag, has_bubble;
    mcsamp::Nametag tag;
    mcsamp::ChatBubble bubble;
};

RwTexture *Atlas;
unsigned AtlasGeneration;
bool AtlasFailed;
Los LosCache[mcsamp::MaxPlayers];
Visible List[mcsamp::MaxPlayers];
mcsamp::TagDraw Draw;
unsigned DrawnLogs, BubbleLogs;

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

CRGBA color(uint32_t rgba)
{
    return CRGBA((uint8)(rgba >> 24), (uint8)(rgba >> 16), (uint8)(rgba >> 8), (uint8)rgba);
}

bool upload(const mcsamp::Font &font)
{
    if (Atlas && AtlasGeneration == font.generation())
        return true;
    if (AtlasFailed)
        return false;
    if (Atlas)
    {
        RwTextureDestroy(Atlas);
        Atlas = NULL;
    }
    const int w = font.atlas_width(), h = font.atlas_height();
    Atlas = mcsamp::game::alpha_texture(font.atlas(), w, h);
    if (!Atlas)
    {
        AtlasFailed = true;
        mc_samp_log("nametags: atlas texture %dx%d could not be created, name tags are not drawn", w, h);
        return false;
    }
    AtlasGeneration = font.generation();
    mc_samp_log("nametags: atlas texture %dx%d (font %.1f px, screen %dx%d)", w, h, font.size(),
                (int)RsGlobal.screenWidth, (int)RsGlobal.screenHeight);
    return true;
}

bool line_of_sight(uint16_t id, const CVector &head, const CVector &camera, uint32_t now)
{
    Los &c = LosCache[id];
    if (c.time == 0 || now - c.time > LosCacheMs)
    {
        c.clear = CWorld::GetIsLineOfSightClear(head, camera, true, false, false, true, false, false, false);
        c.time = now ? now : 1;
    }
    return c.clear;
}

// Glyph atlas nametag dikumpul dalam penimbal CSprite2d (dilukis sendiri bila penuh) antara begin dan end
void glyphs_begin()
{
    if (!CSprite2d::IsVertexBufferEmpty())
        CSprite2d::RenderVertexBuffer();
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)RwTextureGetRaster(Atlas));
}

void glyphs_add(const mcsamp::TagDraw &d, float dx, float dy)
{
    for (const mcsamp::TagGlyph &g : d.glyphs)
        CSprite2d::AddToBuffer(CRect(g.x0 + dx, g.y0 + dy, g.x1 + dx, g.y1 + dy), color(g.rgba), g.u0, g.v0, g.u1, g.v0,
                               g.u0, g.v1, g.u1, g.v1);
}

void glyphs_end()
{
    CSprite2d::RenderVertexBuffer();
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
}

// garis dunia setebal 1 px demo; satu hujung di belakang kamera = tak dilukis (SA-MP PC)
void draw_line(const mcsamp::DebugLine &l)
{
    float x0, y0, x1, y1;
    if (!mcsamp::game::world_to_screen(l.from, x0, y0) || !mcsamp::game::world_to_screen(l.to, x1, y1))
        return;
    const float dx = x1 - x0, dy = y1 - y0, length = std::sqrt(dx * dx + dy * dy);
    if (!(length >= 0.5f))
        return;
    const float half = 0.5f * std::fmax(1.0f, mcsamp::nametag_scale((float)RsGlobal.screenHeight));
    const float ox = -dy / length * half, oy = dx / length * half;
    CSprite2d::Draw2DPolygon(x0 + ox, y0 + oy, x1 + ox, y1 + oy, x0 - ox, y0 - oy, x1 - ox, y1 - oy, color(l.color));
}

void draw_one(const mcsamp::TagDraw &d)
{
    for (const mcsamp::TagRect &r : d.rects)
        CSprite2d::DrawRect(CRect(r.x0, r.y0, r.x1, r.y1), color(r.rgba));
    if (d.glyphs.empty())
        return;
    glyphs_begin();
    glyphs_add(d, 0.0f, 0.0f);
    glyphs_end();
}
}  // namespace

namespace mcsamp
{
namespace game
{
// atlas alfa 8-bit -> tekstur RW 8888 (RGB putih: susunan bait RGBA / BGRA tak penting, alfa bait ke-4 dua-dua)
RwTexture *alpha_texture(const uint8_t *alpha, int width, int height)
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
    {
        RwUInt8 *row = pixels + (size_t)y * stride;
        for (int x = 0; x < width; ++x)
        {
            row[x * 4 + 0] = 255;
            row[x * 4 + 1] = 255;
            row[x * 4 + 2] = 255;
            row[x * 4 + 3] = alpha[(size_t)y * width + x];
        }
    }
    RwRasterUnlock(raster);
    RwTexture *t = RwTextureCreate(raster);
    if (!t)
    {
        RwRasterDestroy(raster);
        return NULL;
    }
    RwTextureSetFilterMode(t, rwFILTERLINEAR);
    RwTextureSetAddressing(t, rwTEXTUREADDRESSCLAMP);
    return t;
}

bool remote_head(uint16_t id, float pos[3])
{
    CPed *ped = remote_ped_of(id);
    if (!ped || !ped->GetRwObject())
        return false;
    RwV3d bone = {0.0f, 0.0f, 0.0f};
    ped->GetBonePosition(bone, BoneTag, false);
    pos[0] = bone.x;
    pos[1] = bone.y;
    pos[2] = bone.z;
    return true;
}

bool sight_clear(const float from[3], const float to[3])
{
    return CWorld::GetIsLineOfSightClear(CVector(from[0], from[1], from[2]), CVector(to[0], to[1], to[2]), true, false,
                                         false, true, false, false, false);
}

void draw_labels()
{
    if (state() != State::Connected)
        return;
    const std::vector<LabelSpot> &spots = labels_visible();
    for (const DebugLine &l : debug_lines())
        draw_line(l);
    if (spots.empty())
        return;
    const float sh = (float)RsGlobal.screenHeight, scale = nametag_scale(sh);
    const Font *font = nametag_font(sh);
    if (!font || !upload(*font))
        return;
    glyphs_begin();
    for (const LabelSpot &s : spots)
    {
        label_layout(*font, scale, s.label->text.c_str(), s.label->color, Draw);
        glyphs_add(Draw, std::round(s.x), std::round(s.y));
    }
    glyphs_end();
}

void draw_nametags()
{
    const ServerSettings &t = settings();
    if (state() != State::Connected || remote_streamed_count() == 0)
        return;
    const float sw = (float)RsGlobal.screenWidth, sh = (float)RsGlobal.screenHeight;
    Font *font = nametag_font(sh);
    if (!font || !upload(*font))
        return;
    const CVector camera = TheCamera.GetPosition();
    const uint32_t now = now_ms();
    int count = 0;
    for (int id = 0; id < MaxPlayers; ++id)
    {
        Visible &v = List[count];
        v.has_tag = nametag_of((uint16_t)id, v.tag);  // ShowNameTags + RPC 80 + dalam strim
        v.has_bubble = remote_streamed((uint16_t)id) && chat_bubble((uint16_t)id, v.bubble);
        if (!v.has_tag && !v.has_bubble)
            continue;
        CPed *ped = remote_ped_of((uint16_t)id);
        if (!ped || !ped->GetRwObject() || !ped->GetIsOnScreen())
            continue;
        const float dist = (ped->GetPosition() - camera).Magnitude();
        v.has_tag = v.has_tag && dist <= t.nametag_distance;
        v.has_bubble = v.has_bubble && dist <= v.bubble.distance;
        if (!v.has_tag && !v.has_bubble)
            continue;
        RwV3d bone = {0.0f, 0.0f, 0.0f};
        ped->GetBonePosition(bone, BoneTag, false);
        const CVector head(bone.x, bone.y, bone.z);
        if (v.has_tag && t.nametag_los && !line_of_sight((uint16_t)id, head, camera, now))
            v.has_tag = false;
        if (!v.has_tag && !v.has_bubble)
            continue;
        RwV3d anchor = {bone.x, bone.y, bone.z + 0.25f + dist * 0.0475f}, out = {0.0f, 0.0f, 0.0f};
        CSprite::CalcScreenCoors(anchor, &out, NULL, NULL, false, false);
        if (out.z < 1.0f || out.x < -sw * 0.5f || out.x > sw * 1.5f || out.y < -sh * 0.5f || out.y > sh * 1.5f)
            continue;
        v.dist = dist;
        v.x = out.x;
        v.y = out.y;
        ++count;
    }
    if (!count)
        return;
    std::sort(List, List + count, [](const Visible &a, const Visible &b) { return a.dist > b.dist; });
    const float scale = nametag_scale(sh);
    int bubble = -1;  // gelembung paling dekat (log)
    for (int i = 0; i < count; ++i)
    {
        const Visible &v = List[i];
        Draw.clear();
        if (v.has_tag)
            nametag_layout(*font, scale, v.x, v.y, v.tag, Draw);
        if (v.has_bubble)
        {
            bubble_layout(*font, scale, v.x, v.y, v.bubble.text, v.bubble.rgba, Draw);
            bubble = i;
        }
        draw_one(Draw);
    }
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);  // Render2dStuff: CFont::RenderFontBuffer perlu
    if (DrawnLogs < 3)
    {
        ++DrawnLogs;
        const Visible &n = List[count - 1];
        mc_samp_log("nametags: %d drawn (nearest \"%s\"%s at %.1f m, screen %.0f,%.0f, scale %.2f)", count,
                    n.has_tag ? n.tag.text : "-", n.has_bubble ? " + chat bubble" : "", n.dist, n.x, n.y, scale);
    }
    if (bubble >= 0 && BubbleLogs < 3)
    {
        ++BubbleLogs;
        mc_samp_log("chat bubble drawn: \"%s\" at %.1f m, screen %.0f,%.0f",
                    utf8_cp1252(List[bubble].bubble.text).c_str(), List[bubble].dist, List[bubble].x, List[bubble].y);
    }
}
}  // namespace game
}  // namespace mcsamp
