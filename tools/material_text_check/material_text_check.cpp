// C++17, tools/material_text_check/material_text_check.cpp, Linux (mesin pembangun / CI).
// S12e: lukis teks bahan objek dengan kod teras yang sama (source/samp/core/material_text.cpp, stb_truetype, fon
// Liberation dalam source/ui/mcui/f + fon data pilihan) tanpa GTA dan GPU. sheet.py tukar hasil jadi PNG atas papan dam
// (piksel telus nampak) untuk disemak dengan mata.
//
//   g++ -std=gnu++17 -O2 -funsigned-char -Isource/samp/include -Isource/samp/core tools/material_text_check/material_text_check.cpp
//       source/samp/core/material_text.cpp source/samp/core/text.cpp source/samp/core/stb_truetype_impl.cpp -o /tmp/mtc
//   mtc <ui folder> <data folder> <specs.txt> <folder hasil>
//   specs.txt: satu baris setiap teks "nama|saiz|fon|saiz fon|tebal|ARGB fon|ARGB latar|jajar|teks" (\n = baris baru,
//              \t = tab, heks tanpa 0x). Hasil: <nama>.rgba (lebar, tinggi u32 + RGBA) + satu baris log setiap teks.
#include "material_text.h"
#include "mc_samp.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace
{
std::string UiFolder, DataFolder;

std::vector<std::string> split(const std::string &s, char sep, size_t max_parts)
{
    std::vector<std::string> out;
    size_t start = 0;
    while (out.size() + 1 < max_parts)
    {
        const size_t p = s.find(sep, start);
        if (p == std::string::npos)
            break;
        out.push_back(s.substr(start, p - start));
        start = p + 1;
    }
    out.push_back(s.substr(start));
    return out;
}

std::string unescape(const std::string &s)
{
    std::string out;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '\\' && i + 1 < s.size())
        {
            const char n = s[++i];
            out += n == 'n' ? '\n' : n == 't' ? '\t' : n;
        }
        else
            out += s[i];
    }
    return out;
}
}  // namespace

extern "C" void mc_samp_log(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fputs("[SAMP] ", stdout);
    vfprintf(stdout, fmt, args);
    va_end(args);
    fputc('\n', stdout);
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

extern "C" void *mc_samp_platform_system_font(const char *, int, size_t *, int *, char *, size_t)  // telefon
{
    return nullptr;
}

extern "C" int mc_samp_platform_data_path(const char *relative, char *out, size_t size)
{
    return snprintf(out, size, "%s/%s", DataFolder.c_str(), relative) < (int)size;
}

int main(int argc, char **argv)
{
    if (argc != 5)
    {
        fprintf(stderr, "usage: %s <ui folder> <data folder> <specs.txt> <out folder>\n", argv[0]);
        return 2;
    }
    UiFolder = argv[1];
    DataFolder = argv[2];
    std::ifstream in(argv[3]);
    std::string line;
    int failed = 0;
    while (std::getline(in, line))
    {
        if (line.empty() || line[0] == '#')
            continue;
        const std::vector<std::string> p = split(line, '|', 9);
        if (p.size() != 9)
        {
            fprintf(stderr, "bad line: %s\n", line.c_str());
            return 2;
        }
        mcsamp::MaterialTextSpec s;
        s.size = (uint8_t)atoi(p[1].c_str());
        s.font = p[2];
        s.font_size = (uint8_t)atoi(p[3].c_str());
        s.bold = atoi(p[4].c_str()) != 0;
        s.font_argb = (uint32_t)strtoul(p[5].c_str(), nullptr, 16);
        s.back_argb = (uint32_t)strtoul(p[6].c_str(), nullptr, 16);
        s.align = (uint8_t)atoi(p[7].c_str());
        s.text = unescape(p[8]);
        mcsamp::MaterialTextImage im;
        const bool ok = mcsamp::material_text_render(s, im);
        if (!ok)
            failed++;
        printf("%s: %s %dx%d font %s %.1f px, %d line(s), %d glyph(s), ink (%d, %d)-(%d, %d) %s, key %016llx\n",
               p[0].c_str(), ok ? "drawn" : "FAILED", im.width, im.height,
               im.font_file.empty() ? "-" : im.font_file.c_str(), im.pixel_size, im.lines, im.glyphs, im.ink_x0,
               im.ink_y0, im.ink_x1, im.ink_y1, mcsamp::material_text_placement(im).c_str(),
               (unsigned long long)mcsamp::material_text_key(s));
        const std::string path = std::string(argv[4]) + "/" + p[0] + ".rgba";
        FILE *f = fopen(path.c_str(), "wb");
        if (!f)
            return 2;
        const uint32_t wh[2] = {(uint32_t)im.width, (uint32_t)im.height};
        fwrite(wh, sizeof(wh), 1, f);
        fwrite(im.rgba.data(), 1, im.rgba.size(), f);
        fclose(f);
    }
    return failed ? 1 : 0;
}
