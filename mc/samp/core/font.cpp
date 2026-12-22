// C++, mc/samp/core/font.cpp, semua platform (tiada kod GTA)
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
    Size = 0.0f;
    mc_samp_log("font: %s loaded (%u bytes)", asset_path, (unsigned)size);
    return true;
}

bool Font::bake(float em_px)
{
    if (!loaded() || em_px < 4.0f || em_px > 200.0f)
        return false;
    if (std::fabs(em_px - Size) < 0.001f && !Atlas.empty())
        return true;
    stbtt_fontinfo *info = info_of(Info);
    Scale = stbtt_ScaleForMappingEmToPixels(info, em_px);
    int asc = 0, desc = 0, gap = 0;
    stbtt_GetFontVMetrics(info, &asc, &desc, &gap);
    Ascent = (int)std::lround(asc * Scale);
    Descent = (int)std::lround(-desc * Scale);
    LineGap = (int)std::lround(gap * Scale);

    // susun glyph dalam rak (kiri ke kanan, baris baru bila penuh)
    int boxes[Count][4];
    int width = em_px > 60.0f ? 1024 : 512, x = Padding, y = Padding, row = 0;
    for (int i = 0; i < Count; ++i)
    {
        Glyph &g = Glyphs[i];
        g = Glyph();
        const int c = (int)unicode_cp1252((unsigned char)(First + i));  // 0 = tiada aksara
        int *b = boxes[i];
        b[0] = b[1] = b[2] = b[3] = 0;
        g.present = c == ' ' || (c != 0 && c != 0x7F && stbtt_FindGlyphIndex(info, c) != 0);
        if (!g.present)
            continue;
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(info, c, &adv, &lsb);
        g.advance = adv * Scale;
        stbtt_GetCodepointBitmapBoxSubpixel(info, c, Scale, Scale, 0.0f, 0.0f, &b[0], &b[1], &b[2], &b[3]);
        const int w = b[2] - b[0], h = b[3] - b[1];
        g.x0 = b[0];
        g.y0 = b[1];
        g.x1 = b[2];
        g.y1 = b[3];
        if (w <= 0 || h <= 0)
            continue;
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
    }
    Missing = Glyphs['?' - First];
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

float Font::kern(unsigned char a, unsigned char b) const
{
    if (!loaded())
        return 0.0f;
    return stbtt_GetCodepointKernAdvance(info_of(Info), (int)unicode_cp1252(a), (int)unicode_cp1252(b)) * Scale;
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
