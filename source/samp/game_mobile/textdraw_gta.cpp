// C++, source/samp/game_mobile/textdraw_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S11b jambatan TextDraw (teras textdraws.cpp simpan + kira susun atur). Tiada hook. Dilukis setiap frame dalam pas 2D
// GTA (pintu #2 mc_samp_draw_2d, lepas nametag, sebelum CFont::RenderFontBuffer), id 0..2303 ikut turutan macam R5
// CTextDrawPool::Draw:
//   fon 0-3: CFont ikut R5 CTextDraw::Draw (skala lebar / tinggi berasingan, warna, orientasi, wrap = saiz teks x,
//   centre = saiz teks y, kotak = latar CFont, proporsional, garis atau bayang, gaya fon) lalu PrintString
//   fon 4: sprite "txd:tekstur" dari pangkalan tekstur GTA mudah alih (nama induk = txd, macam CTxdStore::SetCurrentTxd),
//   CSprite2d::Draw (x, y)..(x + saiz x, y + saiz y) warna huruf, tapis linear
//   fon 5 (model, S11d): model_preview_gta.cpp lukis ke tekstur dalam pintu #1 (textdraw_render_previews, 4 setiap
//   frame, had 100, gagal sementara dicuba lagi setiap ~2 s), dilukis di sini macam sprite dengan v terbalik (tekstur
//   sasaran GL)
// Teks CFont dibuffer (dilukis masa RenderFontBuffer), kotak + sprite terus: susunan lapisan sama dengan PC.
// S11c: jari atas textdraw boleh pilih dalam mod pilih = warna hover server ganti warna huruf (teks + sprite, R5
// Native0B2DA0 / Native0B2C90); saiz skrin untuk kotak boleh pilih teras + sentuhan mcui.
#include "../core/game.h"
#include "../core/textdraws.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Maths/Rect.h"
#include "Code/Renderer/font.h"
#include "Code/Renderer/sprite2d.h"
#include "Code/skeleton/skeleton.h"
#include "RWMBR/SDK/src/texdb/batexdb.h"

#include <cctype>
#include <cstring>
#include <string>

namespace
{
using mcsamp::MaxTextDraws;
using mcsamp::TextDraw;
using mcsamp::TextDrawLayout;

// CFont mudah alih cuma ada SetScale(tinggi) (lebar = 0.54 x tinggi); R5 guna SetScale(x, y) PC = Details.ScaleX /
// ScaleY berasingan. Details protected: dicapai lewat kelas terbitan (C++ biasa, bukan hook).
struct FontState : CFont
{
    static void scale(float x, float y)
    {
        Details.ScaleX = x;
        Details.ScaleY = y;
    }
    static CFontDetails save()
    {
        return Details;
    }
    static void restore(const CFontDetails &d)
    {
        Details = d;
    }
};

RwTexture *Sprites[MaxTextDraws];  // fon 4: tekstur dipegang (refCount + 1) sampai textdraw disorok / teks bertukar
                                   // fon 5: tekstur gambar model kita sendiri (RwTextureDestroy = buang sasaran)
CSprite2d Drawer;                  // mpTexture dipinjam setiap lukisan lalu NULL (destruktor tak musnahkan tekstur)
unsigned SpriteLogs;

// S11d gambar model fon 5
enum class Preview : uint8_t
{
    None,
    Pending,  // perlu dilukis (pintu #1)
    Retry,    // gagal sementara (kolam penuh, memori grafik, had gambar): cuba lagi selepas RetryFrames (R5 cuba setiap
              // frame selagi slot tekstur -1)
    Done,     // Sprites[i] = tekstur (atau NULL kalau gagal tetap: tak dicuba lagi sampai textdraw bertukar)
};
Preview Previews[MaxTextDraws];
uint32_t RetryFrame[MaxTextDraws];
uint32_t Frame;                // kiraan panggilan textdraw_render_previews (satu setiap frame)
bool AnyPending;               // ada Pending atau Retry
int PreviewCount;              // tekstur gambar model hidup
// R5 g_textDrawTextures[200] dikongsi sprite + model. Telefon: setiap gambar model = tekstur RGBA 256 x 256 + penimbal
// warna FBO (~0.5 MB memori grafik): had 100 (50 MB paling banyak)
constexpr int MaxPreviews = 100;
constexpr int PreviewsPerFrame = 4;
constexpr uint32_t RetryFrames = 60;  // ~2 s pada 30 fps

CRGBA color_of(uint32_t abgr)  // ABGR: bait memori R, G, B, A (warna R5 dipakai terus sebagai CRGBA)
{
    return CRGBA((uint8)(abgr & 0xFF), (uint8)((abgr >> 8) & 0xFF), (uint8)((abgr >> 16) & 0xFF), (uint8)(abgr >> 24));
}

std::string lower(const std::string &s)
{
    std::string out = s;
    for (char &c : out)
        c = (char)std::tolower((unsigned char)c);
    return out;
}

// Pangkalan tekstur GTA mudah alih: TXD PC models/txd (LD_SPAC, LD_BEAT ...) dalam "txd", SA-MP dalam "samp" (pintu
// mc_samp_load_texdb), HUD dalam "mobile". Tekstur bernama sama dalam beberapa TXD disimpan "tekstur_txd": nama induk
// = txd (TextureDatabaseRuntime::GetTexture guna curParentName, macam CTxdStore::SetCurrentTxd), dipulihkan selepas.
RwTexture *find_sprite(const std::string &txd, const std::string &texture, const char **from)
{
    static const char *const Databases[] = {"txd", "samp", "mobile", "gta3", "gta_int", "menu", "player", "cutscene"};
    char saved[sizeof(TextureDatabaseRuntime::curParentName)];
    memcpy(saved, TextureDatabaseRuntime::curParentName, sizeof(saved));
    RwTexture *found = NULL;
    for (const char *name : Databases)
    {
        TextureDatabaseRuntime *db = TextureDatabaseRuntime::GetDatabase(name);
        if (!db)
            continue;
        const bool was = TextureDatabaseRuntime::IsRegistered(db);
        if (!was)
            TextureDatabaseRuntime::Register(db);
        TextureDatabaseRuntime::SetParentName(txd.c_str());  // < 64 aksara (teras semak)
        found = TextureDatabaseRuntime::GetTexture(texture.c_str());
        if (!found)
        {
            TextureDatabaseRuntime::SetParentName(lower(txd).c_str());
            found = TextureDatabaseRuntime::GetTexture(lower(texture).c_str());
        }
        if (!was)
            TextureDatabaseRuntime::Unregister(db);
        if (found)
        {
            *from = name;
            break;
        }
    }
    memcpy(TextureDatabaseRuntime::curParentName, saved, sizeof(saved));
    if (found)
        found->refCount++;  // macam MobileMenu GetTexture: kita pegang sampai RwTextureDestroy
    return found;
}

void release_sprite(int index)
{
    if (Sprites[index])
    {
        RwTextureDestroy(Sprites[index]);
        Sprites[index] = NULL;
        if (Previews[index] == Preview::Done)
            PreviewCount--;
    }
    Previews[index] = Preview::None;
}

void load_sprite(int index, const TextDraw &t)
{
    std::string txd, texture;
    if (!mcsamp::textdraw_sprite_name(t.text, txd, texture))
        return;  // teras dah log nama tak sah; R5: tiada tekstur = tiada lukisan
    const char *from = NULL;
    Sprites[index] = find_sprite(txd, texture, &from);
    if (++SpriteLogs <= 40)
    {
        if (Sprites[index])
            mc_samp_log("TextDraw sprite %d: \"%s\" found (texture database %s)", index, t.text.c_str(), from);
        else
            mc_samp_log("TextDraw sprite %d: \"%s\" not found in the texture databases (txd, samp, mobile, gta3, "
                        "gta_int, menu, player, cutscene): nothing drawn, like SA-MP with a missing TXD",
                        index, t.text.c_str());
    }
}

void draw_text(const TextDraw &t, const TextDrawLayout &l, uint32_t color)
{
    if (t.text.empty())
        return;  // R5: teks kosong = tiada kotak, tiada teks
    GxtChar text[mcsamp::TextDrawTextMax + 1];
    size_t n = 0;
    for (; n < t.text.size() && n < (size_t)mcsamp::TextDrawTextMax; ++n)
        text[n] = (GxtChar)(uint8_t)t.text[n];  // bait cp1252 0..255 (macam GameText S11a)
    text[n] = 0;
    FontState::scale(l.scale_x, l.scale_y);
    CFont::SetAlphaFade(255.0f);
    CFont::SetColor(color_of(color));
    CFont::SetJustify(false);
    CFont::SetOrientation((uint8)l.orientation);
    CFont::SetWrapx(l.wrap_x);
    CFont::SetCentreSize(l.centre_size);
    // bukan R5 (PC guna nilai sisa HUD GTA): kanan = kotak dari tepi kiri skrin, tiada balut (HUD GTA guna 0)
    CFont::SetRightJustifyWrap(0.0f);
    CFont::SetBackground(t.box(), false);
    CFont::SetBackgroundColor(color_of(t.box_abgr));
    CFont::SetProportional(t.proportional());
    CFont::SetDropColor(color_of(t.background_abgr));
    if (t.outline)
        CFont::SetEdge((int8)t.outline);
    else
        CFont::SetDropShadowPosition((int8)t.shadow);
    CFont::SetFontStyle(t.style);
    CFont::PrintString(l.x, l.y, text);
    CFont::SetEdge(0);
}

void draw_sprite(int index, const TextDrawLayout &l, uint32_t color, bool target)
{
    if (!Sprites[index])
        return;
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);  // R5 ClientSetRenderState(9, 2)
    Drawer.mpTexture = Sprites[index];
    // CRect(kiri, bawah, kanan, atas): "bawah" = y kecil = UV v 0 (sprite tegak, macam HUD GTA). Tekstur sasaran render
    // GL (fon 5) terbalik menegak: v 0 di bawah (client Android lama uv_reflected)
    if (target)
        Drawer.Draw(CRect(l.left, l.bottom, l.right, l.top), color_of(color));
    else
        Drawer.Draw(CRect(l.left, l.top, l.right, l.bottom), color_of(color));
    Drawer.mpTexture = NULL;
}
}  // namespace

namespace mcsamp
{
namespace game
{
void textdraw_changed(uint16_t index)
{
    if (index >= MaxTextDraws)
        return;
    release_sprite(index);
    const TextDraw *t = textdraw(index);
    if (t && t->style == 4)
        load_sprite(index, *t);  // R5 CTextDraw::SetText fon 4: tekstur dimuat semula
    else if (t && t->style == 5)
    {
        Previews[index] = Preview::Pending;  // R5 Native0B30A0 bila slot tekstur -1: dilukis sebelum dipapar
        AnyPending = true;
    }
}

void textdraw_render_previews()
{
    ++Frame;
    if (!AnyPending)
        return;
    int rendered = 0;
    bool left = false;
    for (int i = 0; i < MaxTextDraws; ++i)
    {
        if (Previews[i] != Preview::Pending && Previews[i] != Preview::Retry)
            continue;
        const TextDraw *t = textdraw(i);
        if (!t || t->style != 5)
        {
            Previews[i] = Preview::None;
            continue;
        }
        if (Previews[i] == Preview::Retry && (int32_t)(Frame - RetryFrame[i]) < 0)
        {
            left = true;  // belum masa cuba lagi
            continue;
        }
        if (rendered >= PreviewsPerFrame)
        {
            left = true;  // baki frame seterusnya (model dimuat serentak: elak tersangkut lama)
            break;
        }
        rendered++;
        if (PreviewCount >= MaxPreviews)
        {
            // R5: slot tekstur penuh = slot -1 = dicuba lagi; di sini cuba lagi bila gambar lain dibuang
            if (++SpriteLogs <= 40)
                mc_samp_log("TextDraw %d model preview: %d model previews in use already (phone limit %d, graphics "
                            "memory): drawn when another one is removed",
                            i, PreviewCount, MaxPreviews);
            Previews[i] = Preview::Retry;
            RetryFrame[i] = Frame + RetryFrames;
            left = true;
            continue;
        }
        bool retry = false;
        Sprites[i] = model_preview_render(i, *t, retry);
        if (Sprites[i])
        {
            Previews[i] = Preview::Done;
            PreviewCount++;
        }
        else if (retry)
        {
            Previews[i] = Preview::Retry;
            RetryFrame[i] = Frame + RetryFrames;
            left = true;
        }
        else
            Previews[i] = Preview::Done;
    }
    AnyPending = left;
}

void screen_size(float &w, float &h)
{
    w = (float)RsGlobal.screenWidth;
    h = (float)RsGlobal.screenHeight;
}

void draw_textdraws()
{
    if (textdraws_hidden())
        return;
    const float sw = (float)RsGlobal.screenWidth, sh = (float)RsGlobal.screenHeight;
    bool any = false;
    CFontDetails saved;
    for (int i = 0; i < MaxTextDraws; ++i)
    {
        const TextDraw *t = textdraw(i);
        if (!t || t->style > 5)
            continue;  // fon 6+ tiada dalam SA-MP
        if (!any)
        {
            any = true;
            saved = FontState::save();  // keadaan CFont GTA dipulihkan selepas (teks dibuffer bawa keadaan sendiri)
        }
        const TextDrawLayout l = textdraw_layout(*t, sw, sh);
        const uint32_t color = textdraw_hovered(i) ? textdraw_hover_abgr() : t->letter_abgr;
        if (t->style >= 4)
            draw_sprite(i, l, color, t->style == 5);  // fon 5 sebelum dilukis ke tekstur: kosong (R5 slot -1)
        else
            draw_text(*t, l, color);
    }
    if (any)
        FontState::restore(saved);
}
}  // namespace game
}  // namespace mcsamp

namespace mcsamp
{
namespace game
{
// S12d bahan objek: carian sama dengan sprite fon 4 (txd = nama induk, semua pangkalan tekstur)
RwTexture *find_texture(const char *txd, const char *texture, const char **from)
{
    const char *where = "";
    RwTexture *t = find_sprite(txd ? txd : "", texture ? texture : "", &where);
    if (from)
        *from = where;
    return t;
}
}  // namespace game
}  // namespace mcsamp
