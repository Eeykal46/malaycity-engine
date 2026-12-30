// C++, source/samp/core/nametags.cpp, semua platform (tiada kod GTA)
// Nametag S3 gaya B (nametags.h). Ukuran = CSS demo tools/demo/demo_nametag.html (.tB): nama font 700 9.5px, garis
// text-shadow 1px x 6 arah, .bars margin-top 2px lebar 40px, .bb tinggi 5px border 1px #000, perisai #323232/#C8C8C8
// margin-bottom 1px, nyawa #4B0B14/#B9221E. Kotak nama 11 px CSS dengan garis dasar 8 px dari atas: diukur dalam
// Chrome untuk Liberation Sans Bold 9.5px pada skala 1, 2, 2.5, 3, 3.5, 4, 5 (Blink bundar ukuran fon pada saiz CSS:
// tinggi baris dari hhea, garis dasar dari typo ascent/descent). Semua kedudukan = px CSS x skala, dibundar.
// Ikon AFK S19a gaya B "jubin launcher" (pilihan user 23 Dis 2026, demo &afk=B, .iB): 18 x 18 px, dua penjuru dipotong,
// latar gelap, bingkai + dua palang merah, 4 px di kiri nama; dilukis sendiri ke dalam atlas fon.
#include "nametags.h"

#include "mc_samp.h"

#include <cmath>
#include <cstdio>
#include <cstring>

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
constexpr float BubbleLine = 11.0f;  // tinggi baris gelembung chat + label 3D
constexpr uint32_t Black = 0x000000FF;
constexpr uint32_t ArmourBack = 0x323232FF, ArmourFill = 0xC8C8C8FF;
constexpr uint32_t HealthBack = 0x4B0B14FF, HealthFill = 0xB9221EFF;
constexpr float IdleSize = 18.0f, IdleGap = 4.0f, IdleTop = -1.0f;
constexpr uint32_t IdleBack = 0x0B0609EB, IdleLines = 0xFF2E4DFF;
constexpr float IdleBox = 36.0f;  // kotak lukisan demo (viewBox)

Font TagFont;
bool FontFailed;

float px(float css, float scale)
{
    return std::round(css * scale);
}

// jarak titik ke tepi jubin yang paling dekat, positif = di dalam (M9 1H35V27L27 35H1V9Z, cembung)
float idle_inside(float x, float y)
{
    constexpr float Slope = 0.70710678f;
    return std::fmin(std::fmin(std::fmin(x - 1.0f, 35.0f - x), std::fmin(y - 1.0f, 35.0f - y)),
                     std::fmin((x + y - 10.0f) * Slope, (62.0f - x - y) * Slope));
}

bool idle_back(float x, float y)
{
    return idle_inside(x, y) >= 0.0f;
}

bool idle_lines(float x, float y)  // bingkai 1.6 di tengah tepi + dua palang
{
    return std::fabs(idle_inside(x, y)) <= 0.8f || (y >= 10.0f && y <= 26.0f && ((x >= 11.0f && x <= 16.0f) || (x >= 20.0f && x <= 25.0f)));
}

template <bool (*Inside)(float, float)>
void paint_idle(uint8_t *out, int stride, int width, int height)
{
    constexpr int Samples = 8;  // setiap paksi
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
        {
            int n = 0;
            for (int j = 0; j < Samples; ++j)
                for (int i = 0; i < Samples; ++i)
                    n += Inside((x + (i + 0.5f) / Samples) * IdleBox / width, (y + (j + 0.5f) / Samples) * IdleBox / height);
            out[(size_t)y * stride + x] = (uint8_t)(n * 255 / (Samples * Samples));
        }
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

// satu aksara + warna (gelembung chat: kod {RRGGBB} dibuang, warna dibawa)
struct Cell
{
    unsigned char c;
    uint32_t rgba;
};

// "{RRGGBB}" di p (teks berakhir NUL: dibaca satu-satu, tak lepas hujung)
bool color_code(const char *p, uint32_t &rgb)
{
    if (p[0] != '{')
        return false;
    uint32_t v = 0;
    for (int i = 1; i < 7; ++i)
    {
        const char c = p[i];
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d < 0)
            return false;
        v = v << 4 | (uint32_t)d;
    }
    rgb = v;
    return p[7] == '}';
}

float cells_width(const Font &f, const std::vector<Cell> &line)
{
    float w = 0.0f;
    for (size_t i = 0; i < line.size(); ++i)
    {
        w += f.glyph(line[i].c).advance;
        if (i + 1 < line.size())
            w += f.kern(line[i].c, line[i + 1].c);
    }
    return w;
}

// glyph: pen + garis dasar; bentuk (ikon): penjuru kiri atas
void push_glyph(const Font &f, const Glyph &g, float pen, float baseline, uint32_t rgba, TagDraw &out)
{
    const int w = g.x1 - g.x0, h = g.y1 - g.y0;
    if (w <= 0 || h <= 0)
        return;
    const float aw = (float)f.atlas_width(), ah = (float)f.atlas_height();
    const float gx = std::round(pen) + (float)g.x0, gy = baseline + (float)g.y0;
    out.glyphs.push_back({gx, gy, gx + (float)w, gy + (float)h, g.ax / aw, g.ay / ah, (g.ax + w) / aw, (g.ay + h) / ah,
                          rgba});
}

// Satu baris: garis luar outline_rgba (0 = tiada) untuk semua aksara, lepas tu aksara berwarna di atasnya
void cells_text(const Font &f, float x, float baseline, const std::vector<Cell> &line, uint32_t outline_rgba, TagDraw &out)
{
    for (int pass = outline_rgba ? 0 : 1; pass < 2; ++pass)
    {
        float pen = x;
        for (size_t i = 0; i < line.size(); ++i)
        {
            push_glyph(f, pass ? f.glyph(line[i].c) : f.outline(line[i].c), pen, baseline, pass ? line[i].rgba : outline_rgba,
                       out);
            pen += f.glyph(line[i].c).advance;
            if (i + 1 < line.size())
                pen += f.kern(line[i].c, line[i + 1].c);
        }
    }
}
}  // namespace

void bubble_layout(const Font &font, float scale, float ax, float ay, const char *text, uint32_t rgba, TagDraw &out)
{
    constexpr float BubbleWidth = 120.0f, BubbleGap = 3.0f;
    // aksara + warna, kod {RRGGBB} dibuang (alfa ikut warna gelembung)
    std::vector<Cell> cells;
    uint32_t color = rgba;
    for (const char *p = text ? text : ""; *p; ++p)
    {
        uint32_t rgb;
        if (color_code(p, rgb))
        {
            color = rgb << 8 | (rgba & 0xFF);
            p += 7;
            continue;
        }
        const unsigned char c = (unsigned char)*p;
        cells.push_back({c >= 32 || c == '\n' ? c : (unsigned char)' ', color});
    }
    // balut ikut perkataan (macam CSS white-space normal): perkataan terlalu panjang dibiar melimpah; "\n" = baris baru
    const float max_w = BubbleWidth * scale;
    std::vector<std::vector<Cell>> lines(1);
    size_t i = 0;
    while (i < cells.size())
    {
        size_t j = i;
        while (j < cells.size() && cells[j].c != ' ' && cells[j].c != '\n')
            ++j;
        std::vector<Cell> word(cells.begin() + (long)i, cells.begin() + (long)j);
        std::vector<Cell> &line = lines.back();
        if (!line.empty())
        {
            std::vector<Cell> trial = line;
            trial.push_back({' ', word.empty() ? color : word.front().rgba});
            trial.insert(trial.end(), word.begin(), word.end());
            if (cells_width(font, trial) > max_w + 0.01f)
                lines.push_back(word);
            else
                line.swap(trial);
        }
        else
            line = word;
        if (j < cells.size() && cells[j].c == '\n')
            lines.emplace_back();
        i = j < cells.size() ? j + 1 : j;
    }
    while (lines.size() > 1 && lines.back().empty())
        lines.pop_back();
    if (lines.size() == 1 && lines[0].empty())
        return;
    const float line_h = BubbleLine * scale;
    const float top = std::round(ay) - std::round(BubbleGap * scale) - std::round(line_h * (float)lines.size());
    for (size_t k = 0; k < lines.size(); ++k)
        cells_text(font, ax - cells_width(font, lines[k]) * 0.5f,
                   top + std::round(line_h * (float)k) + px(NameBaseline, scale), lines[k], rgba & 0xFF, out);
}

void label_layout(const Font &font, float scale, const char *text, uint32_t rgba, TagDraw &out)
{
    out.clear();
    uint32_t color = rgba;
    std::vector<Cell> line;
    float baseline = px(NameBaseline, scale);
    int k = 0;
    for (const char *p = text ? text : "";; ++p)
    {
        uint32_t rgb;
        if (*p == '\n' || *p == 0)
        {
            cells_text(font, cells_width(font, line) * -0.5f, baseline, line, (rgba & 0xFF) == 0xFF ? Black : 0, out);
            line.clear();
            if (*p == 0)
                return;
            baseline = std::round(BubbleLine * scale * (float)++k) + px(NameBaseline, scale);
        }
        else if (color_code(p, rgb))
        {
            color = rgb << 8 | 0xFF;
            p += 7;
        }
        else if (*p != '\r')
            line.push_back({(unsigned char)*p >= 32 ? (unsigned char)*p : (unsigned char)' ', color});
    }
}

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
    const float scale = nametag_scale(screen_height);
    const int icon = (int)px(IdleSize, scale);
    const Font::Shape shapes[] = {{icon, icon, paint_idle<idle_back>}, {icon, icon, paint_idle<idle_lines>}};
    if (!TagFont.bake(FontSize * scale, (int)std::fmax(1.0f, px(Outline, scale)), shapes, 2))
        return nullptr;
    return &TagFont;
}

void nametag_layout(const Font &font, float scale, float ax, float ay, const Nametag &tag, TagDraw &out)
{
    out.clear();
    // nama: tengah pada ax, garis dasar 8 px CSS bawah atas kotak, garis hitam 6 arah (text-shadow demo) dalam atlas fon
    const float top = std::round(ay);
    std::vector<Cell> name;
    for (const char *p = tag.text; *p; ++p)
        name.push_back({(unsigned char)*p, tag.rgba});
    const float name_width = cells_width(font, name);
    if (tag.idle)
    {
        const float left = ax - std::fmax(name_width, BarWidth * scale) * 0.5f;
        const float x = left - px(IdleGap, scale) - px(IdleSize, scale);
        push_glyph(font, font.shape(0), x, top + px(IdleTop, scale), IdleBack, out);
        push_glyph(font, font.shape(1), x, top + px(IdleTop, scale), IdleLines, out);
    }
    cells_text(font, ax - name_width * 0.5f, top + px(NameBaseline, scale), name, Black, out);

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
