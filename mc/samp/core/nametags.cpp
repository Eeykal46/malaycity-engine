// C++, mc/samp/core/nametags.cpp, semua platform (tiada kod GTA)
// Nametag S3 gaya B (nametags.h). Ukuran = CSS demo tools/demo/demo_nametag.html (.tB): nama font 700 9.5px, garis
// text-shadow 1px x 6 arah, .bars margin-top 2px lebar 40px, .bb tinggi 5px border 1px #000, perisai #323232/#C8C8C8
// margin-bottom 1px, nyawa #4B0B14/#B9221E. Kotak nama 11 px CSS dengan garis dasar 8 px dari atas: diukur dalam
// Chrome untuk Liberation Sans Bold 9.5px pada skala 1, 2, 2.5, 3, 3.5, 4, 5 (Blink bundar ukuran fon pada saiz CSS:
// tinggi baris dari hhea, garis dasar dari typo ascent/descent). Semua kedudukan = px CSS x skala, dibundar.
#include "nametags.h"

#include "mc_samp.h"

#include <cmath>
#include <cstdio>

namespace mcsamp
{
namespace
{
const char *const FontAsset = "mcui/f/LiberationSans-Bold.ttf";
constexpr float DemoHeight = 390.0f;  // skrin demo (px CSS)
constexpr float FontSize = 9.5f;
constexpr float NameLine = 11.0f, NameBaseline = 8.0f;  // kotak nama + garis dasar (Chrome, lihat atas)
constexpr float BarWidth = 40.0f, BarHeight = 5.0f, BarGap = 1.0f, Border = 1.0f, Outline = 1.0f;
constexpr float BarTop = NameLine + 2.0f;  // .bars margin-top 2px
constexpr uint32_t Black = 0x000000FF;
constexpr uint32_t ArmourBack = 0x323232FF, ArmourFill = 0xC8C8C8FF;
constexpr uint32_t HealthBack = 0x4B0B14FF, HealthFill = 0xB9221EFF;

Font TagFont;
bool FontFailed;

float px(float css, float scale)
{
    return std::round(css * scale);
}

// bar berbingkai: kotak luar hitam, dalam latar, isi ikut nilai (0..100) dari kiri
void bar(float x0, float y0, float x1, float y1, float b, float value, uint32_t back, uint32_t fill, TagDraw &out)
{
    out.rects.push_back({x0, y0, x1, y1, Black});
    const float ix0 = x0 + b, iy0 = y0 + b, ix1 = x1 - b, iy1 = y1 - b;
    if (ix1 <= ix0 || iy1 <= iy0)
        return;
    out.rects.push_back({ix0, iy0, ix1, iy1, back});
    if (value > 100.0f)
        value = 100.0f;
    if (value > 0.0f)
    {
        const float fx1 = std::round(ix0 + (ix1 - ix0) * value / 100.0f);
        if (fx1 > ix0)
            out.rects.push_back({ix0, iy0, fx1, iy1, fill});
    }
}

void text(const Font &f, float x, float baseline, const char *s, uint32_t rgba, TagDraw &out)
{
    const float aw = (float)f.atlas_width(), ah = (float)f.atlas_height();
    float pen = x;
    for (const unsigned char *p = (const unsigned char *)s; *p; ++p)
    {
        const Glyph &g = f.glyph(*p);
        const int w = g.x1 - g.x0, h = g.y1 - g.y0;
        if (w > 0 && h > 0)
        {
            const float gx = std::round(pen) + (float)g.x0, gy = baseline + (float)g.y0;
            out.glyphs.push_back({gx, gy, gx + (float)w, gy + (float)h, g.ax / aw, g.ay / ah, (g.ax + w) / aw,
                                  (g.ay + h) / ah, rgba});
        }
        pen += g.advance;
        if (p[1])
            pen += f.kern(p[0], p[1]);
    }
}
}  // namespace

float nametag_scale(float screen_height)
{
    return screen_height > 0.0f ? screen_height / DemoHeight : 1.0f;
}

Font *nametag_font(float screen_height)
{
    if (FontFailed)
        return nullptr;
    if (!TagFont.loaded() && !TagFont.load(FontAsset))
    {
        FontFailed = true;
        mc_samp_log("nametags: font missing, name tags are not drawn");
        return nullptr;
    }
    if (!TagFont.bake(FontSize * nametag_scale(screen_height)))
        return nullptr;
    return &TagFont;
}

void nametag_layout(const Font &font, float scale, float ax, float ay, const Nametag &tag, TagDraw &out)
{
    out.clear();
    // nama: tengah pada ax, garis dasar 8 px CSS bawah atas kotak
    const float top = std::round(ay);
    const float baseline = top + px(NameBaseline, scale);
    const float x = ax - font.measure(tag.text) * 0.5f;
    const float o = std::fmax(1.0f, px(Outline, scale));
    static const float Dirs[6][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}};  // text-shadow demo
    for (const auto &d : Dirs)
        text(font, x + d[0] * o, baseline + d[1] * o, tag.text, Black, out);
    text(font, x, baseline, tag.text, tag.rgba, out);

    // bar: perisai (kalau ada) atas, nyawa bawah, tengah pada ax
    const float b = std::fmax(1.0f, px(Border, scale));
    const float x0 = std::round(ax - BarWidth * 0.5f * scale), x1 = std::round(ax + BarWidth * 0.5f * scale);
    float y = BarTop;  // px CSS dari atas kotak
    if (tag.armour > 0.0f)
    {
        bar(x0, top + px(y, scale), x1, top + px(y + BarHeight, scale), b, tag.armour, ArmourBack, ArmourFill, out);
        y += BarHeight + BarGap;
    }
    bar(x0, top + px(y, scale), x1, top + px(y + BarHeight, scale), b, tag.health < 0.0f ? 0.0f : tag.health,
        HealthBack, HealthFill, out);
}
}  // namespace mcsamp
