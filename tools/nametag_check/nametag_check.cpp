// C++17, tools/nametag_check/nametag_check.cpp, Linux (mesin pembangun / CI).
// Lukis nametag S3 gaya B dengan kod teras yang sama (source/samp/core font.cpp + nametags.cpp, atlas stb_truetype) atas
// gambar latar mentah RGBA, tanpa GTA dan GPU: segi empat diisi, glyph dicampur alfa (macam CSprite2d: SRCALPHA /
// INVSRCALPHA, tekstur putih x warna). check.py banding hasil dengan demo Chrome (tools/demo/demo_nametag.html ?v=B).
//
//   g++ -std=gnu++17 -O2 -funsigned-char -Isource/samp/include -Isource/samp/core tools/nametag_check/nametag_check.cpp
//       source/samp/core/font.cpp source/samp/core/nametags.cpp source/samp/core/text.cpp source/samp/core/stb_truetype_impl.cpp
//       -o /tmp/nametag_check
//   nametag_check <ui folder> <latar.rgba> <lebar> <tinggi> <tag.txt> <hasil.rgba>
//   tag.txt: satu baris setiap tag "ax ay nyawa perisai RRGGBBAA teks..." (piksel skrin, titik sauh = tengah atas);
//            "idle " di depan = dengan ikon AFK S19a
//            atau gelembung chat S4 "bubble ax ay RRGGBBAA teks..." (titik sauh nametag; gelembung di atasnya)
//            atau label 3D S15b "label ax ay RRGGBBAA teks..." (tengah atas teks; "|" = baris baru)
#include "font.h"
#include "mc_samp.h"
#include "nametags.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{
std::string UiFolder;

void blend(std::vector<uint8_t> &img, int w, int h, int x, int y, uint32_t rgba, float a)
{
    if (x < 0 || y < 0 || x >= w || y >= h || a <= 0.0f)
        return;
    uint8_t *p = &img[((size_t)y * w + x) * 4];
    const float c[3] = {(float)(rgba >> 24 & 0xFF), (float)(rgba >> 16 & 0xFF), (float)(rgba >> 8 & 0xFF)};
    for (int i = 0; i < 3; ++i)
        p[i] = (uint8_t)(c[i] * a + p[i] * (1.0f - a) + 0.5f);
}
}  // namespace

extern "C" void mc_samp_log(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
}

extern "C" void *mc_samp_platform_load_asset(const char *path, size_t *size)
{
    const std::string full = UiFolder + "/" + path;
    FILE *f = fopen(full.c_str(), "rb");
    if (!f)
        return nullptr;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    void *buf = n > 0 ? malloc((size_t)n) : nullptr;
    if (buf && fread(buf, 1, (size_t)n, f) != (size_t)n)
    {
        free(buf);
        buf = nullptr;
    }
    fclose(f);
    if (buf && size)
        *size = (size_t)n;
    return buf;
}

int main(int argc, char **argv)
{
    if (argc != 7)
    {
        fprintf(stderr, "usage: %s <ui folder> <bg.rgba> <width> <height> <tags.txt> <out.rgba>\n", argv[0]);
        return 2;
    }
    UiFolder = argv[1];
    const int w = atoi(argv[3]), h = atoi(argv[4]);
    std::vector<uint8_t> img((size_t)w * h * 4);
    FILE *f = fopen(argv[2], "rb");
    if (!f || fread(img.data(), 1, img.size(), f) != img.size())
    {
        fprintf(stderr, "cannot read %s\n", argv[2]);
        return 1;
    }
    fclose(f);
    mcsamp::Font *font = mcsamp::nametag_font((float)h);
    if (!font)
        return 1;
    const float scale = mcsamp::nametag_scale((float)h);
    FILE *t = fopen(argv[5], "r");
    if (!t)
        return 1;
    char line[512];
    mcsamp::TagDraw draw;
    int tags = 0;
    while (fgets(line, sizeof(line), t))
    {
        float ax = 0, ay = 0, health = 0, armour = 0;
        unsigned rgba = 0;
        int used = 0;
        if (!strncmp(line, "bubble ", 7))
        {
            if (sscanf(line + 7, "%f %f %x %n", &ax, &ay, &rgba, &used) < 3)
                continue;
            char text[160];
            snprintf(text, sizeof(text), "%s", line + 7 + used);
            text[strcspn(text, "\r\n")] = 0;
            draw.clear();
            mcsamp::bubble_layout(*font, scale, ax, ay, text, rgba, draw);
        }
        else if (!strncmp(line, "label ", 6))
        {
            if (sscanf(line + 6, "%f %f %x %n", &ax, &ay, &rgba, &used) < 3)
                continue;
            char *text = line + 6 + used;
            text[strcspn(text, "\r\n")] = 0;
            for (char *p = text; (p = strchr(p, '|'));)
                *p = '\n';
            mcsamp::label_layout(*font, scale, text, rgba, draw);
            for (mcsamp::TagGlyph &g : draw.glyphs)
            {
                g.x0 += std::round(ax);
                g.x1 += std::round(ax);
                g.y0 += std::round(ay);
                g.y1 += std::round(ay);
            }
        }
        else
        {
            const bool idle = !strncmp(line, "idle ", 5);
            const char *rest = line + (idle ? 5 : 0);
            if (sscanf(rest, "%f %f %f %f %x %n", &ax, &ay, &health, &armour, &rgba, &used) < 5)
                continue;
            mcsamp::Nametag tag;
            tag.idle = idle;
            snprintf(tag.text, sizeof(tag.text), "%s", rest + used);
            tag.text[strcspn(tag.text, "\r\n")] = 0;
            tag.rgba = rgba;
            tag.health = health;
            tag.armour = armour;
            mcsamp::nametag_layout(*font, scale, ax, ay, tag, draw);
        }
        for (const mcsamp::TagRect &r : draw.rects)
            for (int y = (int)r.y0; y < (int)r.y1; ++y)
                for (int x = (int)r.x0; x < (int)r.x1; ++x)
                    blend(img, w, h, x, y, r.rgba, (r.rgba & 0xFF) / 255.0f);
        const int aw = font->atlas_width(), ah = font->atlas_height();
        for (const mcsamp::TagGlyph &g : draw.glyphs)
        {
            const int gx = (int)g.x0, gy = (int)g.y0, gw = (int)(g.x1 - g.x0), gh = (int)(g.y1 - g.y0);
            const int u = (int)(g.u0 * aw + 0.5f), v = (int)(g.v0 * ah + 0.5f);
            for (int y = 0; y < gh; ++y)
                for (int x = 0; x < gw; ++x)
                {
                    const float cov = font->atlas()[(size_t)(v + y) * aw + u + x] / 255.0f;
                    blend(img, w, h, gx + x, gy + y, g.rgba, cov * (g.rgba & 0xFF) / 255.0f);
                }
        }
        ++tags;
    }
    fclose(t);
    f = fopen(argv[6], "wb");
    if (!f || fwrite(img.data(), 1, img.size(), f) != img.size())
        return 1;
    fclose(f);
    printf("%d tags drawn, font %.1f px, line %d (ascent %d descent %d gap %d), atlas %dx%d\n", tags, font->size(),
           font->line_height(), font->ascent(), font->descent(), font->line_gap(), font->atlas_width(),
           font->atlas_height());
    return 0;
}
