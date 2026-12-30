// C++, source/samp/core/font.cpp, semua platform (tiada kod GTA)
// Atlas glyph stb_truetype untuk teks SA-MP sendiri (font.h). Glyph dilukis pada kedudukan piksel penuh (tiada anjakan
// subpiksel), satu glyph satu texel: tekstur 1:1, tak kabur walaupun penapis linear.
#include "font.h"

#include "mc_samp.h"
#include "text.h"

#include "../vendor/stb/stb_truetype.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace mcsamp
{
namespace
{
constexpr int First = 32, Count = 224;  // cp1252 32..255 (gelembung chat server Portugis / Sepanyol / Turki ada aksen)
constexpr int Padding = 2;             // piksel kosong antara glyph dalam atlas (penapis linear)
constexpr int16_t KernUnknown = INT16_MIN;

stbtt_fontinfo *info_of(std::vector<uint8_t> &v)
{
    return reinterpret_cast<stbtt_fontinfo *>(v.data());
}

const stbtt_fontinfo *info_of(const std::vector<uint8_t> &v)
{
    return reinterpret_cast<const stbtt_fontinfo *>(v.data());
}

int next_pow2(int v)
{
    int p = 1;
    while (p < v)
        p <<= 1;
    return p;
}

// Liputan 6 salinan glyph yang beralih o piksel, digabung macam dilukis satu atas satu: 1 - (1 - a1)(1 - a2)...
void bake_outline(const uint8_t *glyph, int w, int h, int o, uint8_t *out, int stride)
{
    static const int Dirs[6][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}};
    for (int y = 0; y < h + 2 * o; ++y)
        for (int x = 0; x < w + 2 * o; ++x)
        {
            float clear = 1.0f;
            for (const int *d : Dirs)
            {
                const int gx = x - o - d[0] * o, gy = y - o - d[1] * o;
                if (gx >= 0 && gy >= 0 && gx < w && gy < h)
                    clear *= 1.0f - glyph[(size_t)gy * stride + gx] / 255.0f;
            }
            out[(size_t)y * stride + x] = (uint8_t)(255.0f * (1.0f - clear) + 0.5f);
        }
}
}  // namespace

bool Font::load(const char *asset_path)
{
    size_t size = 0;
    void *bytes = mc_samp_platform_load_asset(asset_path, &size);
    if (!bytes || size < 12)
    {
        free(bytes);
        mc_samp_log("font: %s not found in the app bundle", asset_path);
        return false;
    }
    Data.assign((const uint8_t *)bytes, (const uint8_t *)bytes + size);
    free(bytes);
    Info.assign(sizeof(stbtt_fontinfo), 0);
    const int offset = stbtt_GetFontOffsetForIndex(Data.data(), 0);
    if (offset < 0 || !stbtt_InitFont(info_of(Info), Data.data(), offset))
    {
        mc_samp_log("font: %s is not a TrueType font (%u bytes)", asset_path, (unsigned)size);
        Data.clear();
        Info.clear();
        return false;
    }
    Kerning.assign((size_t)Count * Count, KernUnknown);
    Size = 0.0f;
    mc_samp_log("font: %s loaded (%u bytes)", asset_path, (unsigned)size);
    return true;
}

bool Font::bake(float em_px, int outline_px, const Shape *shapes, int shape_count)
{
    if (!loaded() || em_px < 4.0f || em_px > 200.0f || outline_px < 0 || outline_px > 32)
        return false;
    if (std::fabs(em_px - Size) < 0.001f && outline_px == OutlinePx && !Atlas.empty())
        return true;
    stbtt_fontinfo *info = info_of(Info);
    Scale = stbtt_ScaleForMappingEmToPixels(info, em_px);
    int asc = 0, desc = 0, gap = 0;
    stbtt_GetFontVMetrics(info, &asc, &desc, &gap);
    Ascent = (int)std::lround(asc * Scale);
    Descent = (int)std::lround(-desc * Scale);
    LineGap = (int)std::lround(gap * Scale);

    // susun glyph dalam rak (kiri ke kanan, baris baru bila penuh): glyph biasa dulu, lepas tu garis luar
    int width = em_px > 60.0f ? 1024 : 512, x = Padding, y = Padding, row = 0;
    auto place = [&](Glyph &g) {
        const int w = g.x1 - g.x0, h = g.y1 - g.y0;
        if (w <= 0 || h <= 0)
            return;
        if (x + w + Padding > width)
        {
            x = Padding;
            y += row + Padding;
            row = 0;
        }
        g.ax = x;
        g.ay = y;
        x += w + Padding;
        if (h > row)
            row = h;
    };
    for (int i = 0; i < Count; ++i)
    {
        Glyph &g = Glyphs[i];
        g = Glyph();
        const int c = (int)unicode_cp1252((unsigned char)(First + i));  // 0 = tiada aksara
        g.present = c == ' ' || (c != 0 && c != 0x7F && stbtt_FindGlyphIndex(info, c) != 0);
        if (!g.present)
            continue;
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(info, c, &adv, &lsb);
        g.advance = adv * Scale;
        stbtt_GetCodepointBitmapBoxSubpixel(info, c, Scale, Scale, 0.0f, 0.0f, &g.x0, &g.y0, &g.x1, &g.y1);
        place(g);
    }
    for (int i = 0; i < Count; ++i)
    {
        Glyph &o = Outlines[i];
        o = Glyphs[i];
        if (outline_px == 0 || o.x1 <= o.x0 || o.y1 <= o.y0)
            continue;
        o.x0 -= outline_px;
        o.y0 -= outline_px;
        o.x1 += outline_px;
        o.y1 += outline_px;
        place(o);
    }
    Shapes.clear();
    for (int i = 0; i < shape_count; ++i)
    {
        Glyph g;
        if (shapes[i].width > 0 && shapes[i].height > 0 && shapes[i].width + 2 * Padding <= width)
        {
            g.present = true;
            g.x1 = shapes[i].width;
            g.y1 = shapes[i].height;
            place(g);
        }
        Shapes.push_back(g);
    }
    const int height = next_pow2(y + row + Padding);
    AtlasW = width;
    AtlasH = height;
    Atlas.assign((size_t)width * height, 0);
    for (int i = 0; i < Count; ++i)
    {
        const Glyph &g = Glyphs[i];
        const int w = g.x1 - g.x0, h = g.y1 - g.y0;
        if (w <= 0 || h <= 0)
            continue;
        stbtt_MakeCodepointBitmapSubpixel(info, &Atlas[(size_t)g.ay * width + g.ax], w, h, width, Scale, Scale, 0.0f,
                                          0.0f, (int)unicode_cp1252((unsigned char)(First + i)));
        if (outline_px > 0)
            bake_outline(&Atlas[(size_t)g.ay * width + g.ax], w, h, outline_px,
                         &Atlas[(size_t)Outlines[i].ay * width + Outlines[i].ax], width);
    }
    for (int i = 0; i < shape_count; ++i)
        if (Shapes[(size_t)i].present)
            shapes[i].paint(&Atlas[(size_t)Shapes[(size_t)i].ay * width + Shapes[(size_t)i].ax], width, shapes[i].width, shapes[i].height);
    Missing = Glyphs['?' - First];
    MissingOutline = Outlines['?' - First];
    OutlinePx = outline_px;
    Size = em_px;
    ++Generation;
    mc_samp_log("font: atlas %dx%d for %.1f px (ascent %d, descent %d, line gap %d)", AtlasW, AtlasH, em_px, Ascent,
                Descent, LineGap);
    return true;
}

const Glyph &Font::glyph(unsigned char c) const
{
    if (c < First || !Glyphs[c - First].present)
        return Missing;
    return Glyphs[c - First];
}

const Glyph &Font::outline(unsigned char c) const
{
    if (c < First || !Outlines[c - First].present)
        return MissingOutline;
    return Outlines[c - First];
}

float Font::kern(unsigned char a, unsigned char b) const
{
    if (!loaded() || a < First || b < First)
        return 0.0f;
    int16_t &k = Kerning[(size_t)(a - First) * Count + (b - First)];
    if (k == KernUnknown)
        k = (int16_t)stbtt_GetCodepointKernAdvance(info_of(Info), (int)unicode_cp1252(a), (int)unicode_cp1252(b));
    return k * Scale;
}

float Font::measure(const char *text) const
{
    float w = 0.0f;
    for (const unsigned char *p = (const unsigned char *)text; p && *p; ++p)
    {
        w += glyph(*p).advance;
        if (p[1])
            w += kern(p[0], p[1]);
    }
    return w;
}
}  // namespace mcsamp
