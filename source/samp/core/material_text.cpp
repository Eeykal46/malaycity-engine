// C++, source/samp/core/material_text.cpp, semua platform (tiada kod GTA)
// S12e teks bahan objek: lukis teks jadi gambar RGBA (material_text.h). Rujukan (baca sahaja): client Android lama
// samp/game/materialtextgenerator.cpp + game/object.cpp ProcessMaterialText + gui/imguirenderer.cpp drawText /
// calculateTextSize; R5 saco/game/util.cpp GetColorFromEmbedCode; SA-MP wiki / open.mp docs SetObjectMaterialText
// (teks maks 2048, saiz fon maks 255, lalai Arial 24 tebal, jajar lalai kiri, "Color embedding can be used").
// Saiz + warna ikut SA-MP PC 0.3.7 (catatan world-entities.md RPC 44, diukur): D3DXCreateFont tinggi = saiz fon, iaitu
// tinggi sel ascent + descent (stbtt_ScaleForPixelHeight; client Android lama x 0.75, teks peta jadi kecil); baris =
// satu tinggi sel; tiada kerning; latar 0 = telus, latar lain = legap walau alfa 00; lepas {RRGGBB} alfa sentiasa FF.
#include "material_text.h"

#include "mc_samp.h"
#include "text.h"

#include "../vendor/stb/stb_truetype.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <set>

namespace mcsamp
{
namespace
{
constexpr int DefaultFontSize = 16;             // saiz fon 0: GDI lfHeight 0 = tinggi lalai (sel ~16 px)
constexpr size_t MaxFontBytes = 32u << 20;      // fail fon data lebih 32 MB = abai
constexpr unsigned MaxFaceLogs = 40;            // log pilihan fon (sekali setiap nama fon)

// client lama GetMaterialSize (sizes[14][2], indeks saiz / 10 - 1)
const int Sizes[14][2] = {{32, 32},   {64, 32},   {64, 64},   {128, 32},  {128, 64},  {128, 128}, {256, 32},
                          {256, 64},  {256, 128}, {256, 256}, {512, 64},  {512, 128}, {512, 256}, {512, 512}};

struct LoadedFont
{
    bool tried = false, ok = false;
    bool symbol = false;  // cmap simbol Microsoft (3, 0) sahaja: aksara di U+F000 + bait (macam GDI)
    bool exact = true;    // false = fon lain yang Windows guna bila nama yang diminta tak dipasang
    std::vector<uint8_t> data;
    stbtt_fontinfo info;
    std::string name;  // untuk log
};
std::map<std::string, std::unique_ptr<LoadedFont>> Fonts;  // "asset:<laluan>" / "data:<laluan>" / "windows:<nama>|<b atau r>"

enum Family
{
    Sans,
    Serif,
    Mono,
    Symbol,  // Webdings dsb.: tiada ganti dalam app
    Weapon,  // GTAWEAPON3 (gtaweap3.ttf, sama fail dengan kill feed S9c)
};

// Nama fon Windows (huruf kecil) -> fail dalam C:\Windows\Fonts (huruf kecil) + keluarga ganti Liberation.
// heavy = fon tebal sendiri (Arial Black, Impact): ganti Liberation guna Bold walaupun tebal 0.
struct WindowsFont
{
    const char *face, *regular, *bold;
    Family family;
    bool heavy;
};
const WindowsFont WindowsFonts[] = {
    {"arial", "arial.ttf", "arialbd.ttf", Sans, false},
    {"arial black", "ariblk.ttf", nullptr, Sans, true},
    {"arial narrow", "arialn.ttf", "arialnb.ttf", Sans, false},
    {"comic sans ms", "comic.ttf", "comicbd.ttf", Sans, false},
    {"verdana", "verdana.ttf", "verdanab.ttf", Sans, false},
    {"tahoma", "tahoma.ttf", "tahomabd.ttf", Sans, false},
    {"trebuchet ms", "trebuc.ttf", "trebucbd.ttf", Sans, false},
    {"calibri", "calibri.ttf", "calibrib.ttf", Sans, false},
    {"segoe ui", "segoeui.ttf", "segoeuib.ttf", Sans, false},
    {"microsoft sans serif", "micross.ttf", nullptr, Sans, false},
    {"impact", "impact.ttf", nullptr, Sans, true},
    {"times new roman", "times.ttf", "timesbd.ttf", Serif, false},
    {"times", "times.ttf", "timesbd.ttf", Serif, false},
    {"georgia", "georgia.ttf", "georgiab.ttf", Serif, false},
    {"palatino linotype", "pala.ttf", "palab.ttf", Serif, false},
    {"book antiqua", "bkant.ttf", "antquab.ttf", Serif, false},
    {"cambria", "cambria.ttc", "cambriab.ttf", Serif, false},
    {"courier new", "cour.ttf", "courbd.ttf", Mono, false},
    {"courier", "cour.ttf", "courbd.ttf", Mono, false},
    {"lucida console", "lucon.ttf", nullptr, Mono, false},
    {"consolas", "consola.ttf", "consolab.ttf", Mono, false},
    {"webdings", "webdings.ttf", nullptr, Symbol, false},
    {"wingdings", "wingding.ttf", nullptr, Symbol, false},
    {"wingdings 2", "wingdng2.ttf", nullptr, Symbol, false},
    {"wingdings 3", "wingdng3.ttf", nullptr, Symbol, false},
    {"marlett", "marlett.ttf", nullptr, Symbol, false},
    {"symbol", "symbol.ttf", nullptr, Symbol, false},
    {"gtaweapon3", "gtaweap3.ttf", nullptr, Weapon, false},
};

const char *const Liberation[3][2] = {
    {"mcui/f/LiberationSans-Regular.ttf", "mcui/f/LiberationSans-Bold.ttf"},
    {"mcui/f/LiberationSerif-Regular.ttf", "mcui/f/LiberationSerif-Bold.ttf"},
    {"mcui/f/LiberationMono-Regular.ttf", "mcui/f/LiberationMono-Bold.ttf"},
};

std::set<std::string> LoggedFaces;

std::string lower_trim(const std::string &s)
{
    size_t a = 0, b = s.size();
    while (a < b && (unsigned char)s[a] <= ' ')
        ++a;
    while (b > a && (unsigned char)s[b - 1] <= ' ')
        --b;
    std::string out = s.substr(a, b - a);
    for (char &c : out)
        c = (char)tolower((unsigned char)c);
    return out;
}

unsigned u16(const std::vector<uint8_t> &d, size_t p)
{
    return p + 2 <= d.size() ? (unsigned)(d[p] << 8 | d[p + 1]) : 0u;
}

uint32_t u32(const std::vector<uint8_t> &d, size_t p)
{
    return p + 4 <= d.size() ? ((uint32_t)d[p] << 24 | (uint32_t)d[p + 1] << 16 | (uint32_t)d[p + 2] << 8 | d[p + 3])
                             : 0u;
}

// Fon simbol (Webdings, Wingdings, gtaweap3) cuma ada cmap (3, 0) + Mac (1, 0); stb_truetype v1.19 terima Unicode
// sahaja. Rekod (3, 0) ditukar jadi (3, 1) dalam salinan kita: jadual sama yang GDI guna (kod U+F000 + bait).
bool patch_symbol_cmap(std::vector<uint8_t> &d, int offset)
{
    const unsigned tables = u16(d, (size_t)offset + 4);
    for (unsigned i = 0; i < tables; ++i)
    {
        const size_t rec = (size_t)offset + 12 + 16 * (size_t)i;
        if (rec + 16 > d.size())
            return false;
        if (memcmp(&d[rec], "cmap", 4) != 0)
            continue;
        const size_t cmap = u32(d, rec + 8);
        const unsigned n = u16(d, cmap + 2);
        for (unsigned k = 0; k < n; ++k)
        {
            const size_t e = cmap + 4 + 8 * (size_t)k;
            if (e + 8 > d.size())
                return false;
            if (u16(d, e) == 3 && u16(d, e + 2) == 0)
            {
                d[e + 2] = 0;
                d[e + 3] = 1;
                return true;
            }
        }
        return false;
    }
    return false;
}

// Fail dari folder data (SAMP/fonts/...), NULL kalau tiada / terlalu besar. Pemanggil free.
void *read_data(const char *relative, size_t *size)
{
    *size = 0;
    char path[1024];
    if (!mc_samp_platform_data_path(relative, path, sizeof(path)))
        return nullptr;
    FILE *f = fopen(path, "rb");
    if (!f)
        return nullptr;
    void *buf = nullptr;
    long n = 0;
    if (fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) > 0 && (size_t)n <= MaxFontBytes && fseek(f, 0, SEEK_SET) == 0)
    {
        buf = malloc((size_t)n);
        if (buf && fread(buf, 1, (size_t)n, f) == (size_t)n)
            *size = (size_t)n;
        else
        {
            free(buf);
            buf = nullptr;
        }
    }
    fclose(f);
    return buf;
}

// Setiap fon dimuat sekali (berjaya atau tidak, tak dicuba lagi dalam sesi)
LoadedFont &font_slot(const std::string &key)
{
    std::unique_ptr<LoadedFont> &slot = Fonts[key];
    if (!slot)
        slot.reset(new LoadedFont());
    return *slot;
}

// bytes = seluruh fail (penimbal malloc, diambil alih), start = tempat fon ni di dalamnya
LoadedFont *read_font(LoadedFont &f, void *bytes, size_t size, int start)
{
    f.data.assign((const uint8_t *)bytes, (const uint8_t *)bytes + size);
    free(bytes);
    const int offset = start >= 0 && f.data.size() >= (size_t)start + 12 ? start : -1;
    if (offset < 0)
    {
        mc_samp_log("material text: %s is not a TrueType font (%u bytes), ignored", f.name.c_str(), (unsigned)size);
        f.data.clear();
        return nullptr;
    }
    if (!stbtt_InitFont(&f.info, f.data.data(), offset))
    {
        if (!patch_symbol_cmap(f.data, offset) || !stbtt_InitFont(&f.info, f.data.data(), offset))
        {
            mc_samp_log("material text: %s has no character map we can read, ignored", f.name.c_str());
            f.data.clear();
            return nullptr;
        }
        f.symbol = true;
    }
    f.ok = true;
    mc_samp_log("material text: font %s loaded (%u bytes%s)", f.name.c_str(), (unsigned)size,
                f.symbol ? ", symbol character map" : "");
    return &f;
}

// data_folder = folder data user, lain = aset app
LoadedFont *load_font(bool data_folder, const std::string &relative)
{
    LoadedFont &f = font_slot((data_folder ? "data:" : "asset:") + relative);
    if (f.tried)
        return f.ok ? &f : nullptr;
    f.tried = true;
    size_t size = 0;
    void *bytes = data_folder ? read_data(relative.c_str(), &size) : mc_samp_platform_load_asset(relative.c_str(), &size);
    if (!bytes)
        return nullptr;  // tiada fail: biasa untuk fon data (tak dilog di sini)
    f.name = (data_folder ? "data " : "") + relative;
    return read_font(f, bytes, size, size >= 12 ? stbtt_GetFontOffsetForIndex((const uint8_t *)bytes, 0) : -1);
}

// PC: fon yang Windows pilih untuk nama ni, sama dengan SA-MP PC. Telefon: tiada
LoadedFont *load_windows_font(const std::string &face, bool bold)
{
    LoadedFont &f = font_slot("windows:" + face + (bold ? "|b" : "|r"));
    if (f.tried)
        return f.ok ? &f : nullptr;
    f.tried = true;
    size_t size = 0;
    int start = 0;
    char chosen[64] = "";
    void *bytes = mc_samp_platform_system_font(face.c_str(), bold, &size, &start, chosen, sizeof(chosen));
    if (!bytes)
        return nullptr;
    f.name = std::string("Windows ") + chosen;
    f.exact = lower_trim(chosen) == face;
    return read_font(f, bytes, size, start);
}

struct Choice
{
    LoadedFont *font = nullptr;  // null = tiada glyph (fon simbol tiada di telefon / fon app hilang)
    bool symbol_missing = false;
};

// Pilih fon: fon Windows (PC), lepas tu fail Windows dalam folder data SAMP/fonts/, lepas tu Liberation dalam app.
Choice choose_font(const std::string &face_in, bool bold)
{
    const std::string face = lower_trim(face_in);
    const WindowsFont *known = nullptr;
    for (const WindowsFont &w : WindowsFonts)
        if (face == w.face)
            known = &w;
    // Liberation dibuat dengan lebar huruf yang sama
    const bool same = face == "arial" || face == "times new roman" || face == "times" || face == "courier new" || face == "courier";
    Choice c;
    std::string why;
    LoadedFont *installed = load_windows_font(face, bold);
    if (installed && installed->exact)
        c.font = installed;
    else if (known)
    {
        if (bold && known->bold)
        {
            c.font = load_font(true, std::string("SAMP/fonts/") + known->bold);
            if (!c.font)  // ejaan dalam data SA-MP mobile: arial_bold.ttf
            {
                const std::string regular = known->regular;
                c.font = load_font(true, "SAMP/fonts/" + regular.substr(0, regular.find('.')) + "_bold.ttf");
            }
        }
        if (!c.font)
            c.font = load_font(true, std::string("SAMP/fonts/") + known->regular);
        if (!c.font && known->family == Weapon)
        {
            // sama macam kill feed S9c: data SAMP/fonts/gtaweap3.ttf, data gtaweap3.ttf, aset app mcui/f/gtaweap3.ttf
            c.font = load_font(true, "gtaweap3.ttf");
            if (!c.font)
                c.font = load_font(false, "mcui/f/gtaweap3.ttf");
        }
    }
    else if (!face.empty() && face.size() < 48)
        c.font = load_font(true, "SAMP/fonts/" + face + ".ttf");  // fon lain: nama fon huruf kecil + .ttf
    if (c.font)
        why = c.font == installed ? "installed in Windows" : "file in the data folder";
    else if (known && (known->family == Symbol || known->family == Weapon))
    {
        c.symbol_missing = true;
        why = std::string("symbol font, put ") + (known->family == Weapon ? "gtaweap3.ttf" : known->regular) +
              " in SAMP/fonts/ of the data folder to draw it; only the background is drawn";
    }
    else if (installed && !same)
    {
        c.font = installed;
        why = "not installed, what Windows uses instead";
    }
    else
    {
        const int family = known ? (int)known->family : (int)Sans;
        const bool use_bold = bold || (known && known->heavy);
        c.font = load_font(false, Liberation[family][use_bold ? 1 : 0]);
        if (!c.font)
            c.font = load_font(false, Liberation[Sans][use_bold ? 1 : 0]);
        if (!c.font)
            c.font = load_font(false, Liberation[Sans][1]);  // fon nametag S3, sentiasa ada
        why = !c.font ? "no font file in the app"
              : same  ? "same letter widths as the Windows font"
              : known ? (known->heavy ? "nearest Liberation font, bold for a heavy font" : "nearest Liberation font")
                      : "unknown font, Windows uses a default font too";
    }
    const std::string logged = face + (bold ? "|b" : "|r");
    if (LoggedFaces.size() < MaxFaceLogs && LoggedFaces.insert(logged).second)
        mc_samp_log("material text: font \"%s\"%s -> %s (%s)", face_in.c_str(), bold ? " bold" : "",
                    c.font ? c.font->name.c_str() : "nothing", why.c_str());
    return c;
}

// R5 GetColorFromEmbedCode: '{' + 6 digit heks + '}'
bool embed_code(const char *p, uint32_t &rgb)
{
    if (p[0] != '{')
        return false;
    uint32_t v = 0;
    for (int i = 1; i <= 6; ++i)
    {
        const char c = p[i];
        const int d = c >= '0' && c <= '9'   ? c - '0'
                      : c >= 'a' && c <= 'f' ? c - 'a' + 10
                      : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                             : -1;
        if (d < 0)
            return false;
        v = v << 4 | (uint32_t)d;
    }
    if (p[7] != '}')
        return false;
    rgb = v;
    return true;
}

struct Cell
{
    int glyph;  // 0 = tiada glyph (aksara tiada dalam fon: kotak kosong sahaja, tak dilukis)
    float advance;
    uint32_t argb;
    bool tab;
};

struct Line
{
    std::vector<Cell> cells;
    float width = 0.0f;
};

int glyph_of(const LoadedFont &f, unsigned char byte)
{
    if (f.symbol)
    {
        const int g = stbtt_FindGlyphIndex(&f.info, 0xF000 + byte);
        return g ? g : stbtt_FindGlyphIndex(&f.info, byte);
    }
    const uint32_t code = unicode_cp1252(byte);
    return code ? stbtt_FindGlyphIndex(&f.info, (int)code) : 0;
}

// Tindih "over" alfa lurus: piksel tekstur (R, G, B, A) <- warna ARGB x liputan glyph
void blend(uint8_t *px, uint32_t argb, unsigned coverage)
{
    const unsigned as = coverage * ((argb >> 24) & 0xFF) / 255;
    if (!as)
        return;
    const unsigned ad = px[3];
    const unsigned wd = ad * (255 - as) / 255;
    const unsigned ao = as + wd;
    const unsigned rs = (argb >> 16) & 0xFF, gs = (argb >> 8) & 0xFF, bs = argb & 0xFF;
    px[0] = (uint8_t)((rs * as + px[0] * wd + ao / 2) / ao);
    px[1] = (uint8_t)((gs * as + px[1] * wd + ao / 2) / ao);
    px[2] = (uint8_t)((bs * as + px[2] * wd + ao / 2) / ao);
    px[3] = (uint8_t)ao;
}
}  // namespace

bool material_text_size_valid(int size)
{
    return size >= 10 && size < 150;
}

void material_text_pixels(int size, int &width, int &height)
{
    int i = size / 10 - 1;
    i = i < 0 ? 0 : i > 13 ? 13 : i;
    width = Sizes[i][0];
    height = Sizes[i][1];
}

uint64_t material_text_key(const MaterialTextSpec &s)
{
    uint64_t h = 1469598103934665603ull;
    auto mix = [&h](const void *p, size_t n) {
        const uint8_t *b = (const uint8_t *)p;
        for (size_t i = 0; i < n; ++i)
        {
            h ^= b[i];
            h *= 1099511628211ull;
        }
    };
    const std::string face = lower_trim(s.font);
    const uint8_t bold = s.bold ? 1 : 0;
    const uint32_t n = (uint32_t)s.text.size();
    mix(&s.size, 1);
    mix(face.data(), face.size());
    mix("\0", 1);
    mix(&s.font_size, 1);
    mix(&bold, 1);
    mix(&s.font_argb, 4);
    mix(&s.back_argb, 4);
    mix(&s.align, 1);
    mix(&n, 4);
    mix(s.text.data(), s.text.size());
    return h;
}

bool material_text_render(const MaterialTextSpec &spec, MaterialTextImage &out)
{
    out = MaterialTextImage();
    material_text_pixels(spec.size, out.width, out.height);
    const int W = out.width, H = out.height;
    out.rgba.assign((size_t)W * H * 4, 0);
    // Latar telus: RGB = warna huruf pertama supaya tepi glyph tak gelap bila penapis linear campur piksel telus (alfa 0
    // tetap tak nampak)
    const uint32_t bg = spec.back_argb;
    uint32_t fill_rgb = bg ? bg : spec.font_argb;
    for (const char *p = spec.text.c_str(); !bg && *p; ++p)
    {
        if (*p == '{' && strlen(p) >= 8 && embed_code(p, fill_rgb))
            p += 7;
        else if ((unsigned char)*p > ' ')
            break;
    }
    for (size_t i = 0; i < (size_t)W * H; ++i)
    {
        uint8_t *p = &out.rgba[i * 4];
        p[0] = (uint8_t)(fill_rgb >> 16);
        p[1] = (uint8_t)(fill_rgb >> 8);
        p[2] = (uint8_t)fill_rgb;
        p[3] = bg ? 255 : 0;
    }

    const Choice choice = choose_font(spec.font, spec.bold);
    out.symbol_missing = choice.symbol_missing;
    if (!choice.font)
        return choice.symbol_missing;
    const LoadedFont &f = *choice.font;
    out.font_file = f.name;
    const float px = (float)(spec.font_size ? spec.font_size : DefaultFontSize);
    out.pixel_size = px;
    const float scale = stbtt_ScaleForPixelHeight(&f.info, px);
    int ascent = 0, descent = 0, gap = 0;
    stbtt_GetFontVMetrics(&f.info, &ascent, &descent, &gap);

    // baris + warna (kod warna dibuang)
    std::vector<Line> lines(1);
    uint32_t color = spec.font_argb;
    const char *text = spec.text.c_str();
    const size_t length = std::min(spec.text.size(), (size_t)MaterialTextMaxChars);
    for (size_t i = 0; i < length; ++i)
    {
        const unsigned char c = (unsigned char)text[i];
        uint32_t rgb = 0;
        if (c == '{' && i + 8 <= length && embed_code(text + i, rgb))
        {
            color = 0xFF000000u | rgb;
            i += 7;
            continue;
        }
        if (c == '\n')
        {
            lines.emplace_back();
            continue;
        }
        if (c == '\r')
            continue;
        Line &line = lines.back();
        if (c == '\t')
        {
            line.cells.push_back({0, px, color, true});
            line.width += px;
            continue;
        }
        if (c < 32)
            continue;
        const int g = glyph_of(f, c);
        int advance = 0, bearing = 0;
        stbtt_GetGlyphHMetrics(&f.info, g, &advance, &bearing);
        const float a = advance * scale;
        line.cells.push_back({g, a, color, false});
        line.width += a;
    }
    out.lines = (int)lines.size();

    // kedudukan (client lama: kiri = atas kiri, tengah = tengah-tengah, kanan = atas kanan; setiap baris dijajar)
    const float block_h = px * (float)lines.size();
    const float top = spec.align == 1 ? ((float)H - block_h) * 0.5f : 0.0f;
    std::vector<uint8_t> bitmap;
    for (size_t li = 0; li < lines.size(); ++li)
    {
        const Line &line = lines[li];
        float x = spec.align == 1 ? ((float)W - line.width) * 0.5f : spec.align == 2 ? (float)W - line.width : 0.0f;
        const int baseline = (int)std::lround(top + px * (float)li + (float)ascent * scale);
        for (const Cell &cell : line.cells)
        {
            const float pen = x;
            x += cell.advance;
            if (cell.tab || !cell.glyph || ((cell.argb >> 24) & 0xFF) == 0)
                continue;
            const int ix = (int)std::floor(pen);
            const float shift = pen - (float)ix;
            int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
            stbtt_GetGlyphBitmapBoxSubpixel(&f.info, cell.glyph, scale, scale, shift, 0.0f, &x0, &y0, &x1, &y1);
            const int gw = x1 - x0, gh = y1 - y0;
            if (gw <= 0 || gh <= 0 || gw > 4096 || gh > 4096)
                continue;
            const int ox = ix + x0, oy = baseline + y0;
            if (ox >= W || oy >= H || ox + gw <= 0 || oy + gh <= 0)
                continue;  // luar tekstur (teks panjang dipotong macam PC)
            bitmap.assign((size_t)gw * gh, 0);
            stbtt_MakeGlyphBitmapSubpixel(&f.info, bitmap.data(), gw, gh, gw, scale, scale, shift, 0.0f, cell.glyph);
            bool inked = false;
            for (int y = 0; y < gh; ++y)
            {
                const int ty = oy + y;
                if (ty < 0 || ty >= H)
                    continue;
                for (int xx = 0; xx < gw; ++xx)
                {
                    const int tx = ox + xx;
                    const unsigned cov = bitmap[(size_t)y * gw + xx];
                    if (tx < 0 || tx >= W || !cov)
                        continue;
                    blend(&out.rgba[((size_t)ty * W + tx) * 4], cell.argb, cov);
                    inked = true;
                    if (out.ink_x1 < out.ink_x0)
                    {
                        out.ink_x0 = out.ink_x1 = tx;
                        out.ink_y0 = out.ink_y1 = ty;
                    }
                    out.ink_x0 = std::min(out.ink_x0, tx);
                    out.ink_x1 = std::max(out.ink_x1, tx);
                    out.ink_y0 = std::min(out.ink_y0, ty);
                    out.ink_y1 = std::max(out.ink_y1, ty);
                }
            }
            if (inked)
                out.glyphs++;
        }
    }
    return true;
}

std::string material_text_placement(const MaterialTextImage &im)
{
    if (im.ink_x1 < im.ink_x0)
        return "no ink";
    const int left = im.ink_x0, right = im.width - 1 - im.ink_x1;
    const int up = im.ink_y0, down = im.height - 1 - im.ink_y1;
    // tolak ansur 3 px atau 1/32 saiz (glyph tak simetri: ruang sisi kiri / kanan huruf berbeza)
    const int th = std::max(3, im.width / 32), tv = std::max(3, im.height / 32);
    const char *h = std::abs(left - right) <= th ? "centre" : left < right ? "left" : "right";
    const char *v = std::abs(up - down) <= tv ? "middle" : up < down ? "top" : "bottom";
    return std::string(h) + " " + v;
}
}  // namespace mcsamp
