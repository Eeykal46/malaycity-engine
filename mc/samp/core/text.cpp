// C++, mc/samp/core/text.cpp, semua platform.
#include "text.h"

#include <cstdint>
#include <cstdio>

namespace
{
// cp1252 0x80-0x9F ke titik kod Unicode (0 = tiada aksara, dibuang)
const uint16_t Cp1252High[32] = {
    0x20AC, 0,      0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0,      0x017D, 0,
    0,      0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0,      0x017E, 0x0178,
};

void append_utf8(std::string &s, uint32_t code)
{
    if (code < 0x80)
        s += (char)code;
    else if (code < 0x800)
    {
        s += (char)(0xC0 | (code >> 6));
        s += (char)(0x80 | (code & 0x3F));
    }
    else
    {
        s += (char)(0xE0 | (code >> 12));
        s += (char)(0x80 | ((code >> 6) & 0x3F));
        s += (char)(0x80 | (code & 0x3F));
    }
}
}  // namespace

namespace mcsamp
{
std::string json_cp1252(const char *text, size_t max_length)
{
    std::string s = "\"";
    for (size_t i = 0; text && text[i] && i < max_length; i++)
    {
        const uint8_t c = (uint8_t)text[i];
        if (c == '"' || c == '\\')
        {
            s += '\\';
            s += (char)c;
        }
        else if (c < 0x20 || c == 0x7F)
            continue;
        else if (c < 0x80)
            s += (char)c;
        else if (c < 0xA0)
        {
            if (Cp1252High[c - 0x80])
                append_utf8(s, Cp1252High[c - 0x80]);
        }
        else
            append_utf8(s, c);
    }
    s += '"';
    return s;
}

void ascii_gta(const char *text, char *out, size_t size)
{
    if (!out || !size)
        return;
    size_t n = 0;
    for (size_t i = 0; text && text[i] && n + 1 < size; i++)
    {
        const uint8_t c = (uint8_t)text[i];
        out[n++] = c == '~' ? '-' : (c >= 0x20 && c < 0x7F) ? (char)c : '?';
    }
    out[n] = 0;
}
}  // namespace mcsamp
