// C++, source/samp/core/text.cpp, semua platform.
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
uint32_t unicode_cp1252(unsigned char c)
{
    if (c >= 0x80 && c < 0xA0)
        return Cp1252High[c - 0x80];
    return c;
}

std::string json_cp1252(const char *text, size_t max_length, bool lines)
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
        else if (lines && (c == '\n' || c == '\t'))
            s += c == '\n' ? "\\n" : "\\t";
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

std::string utf8_cp1252(const char *text, size_t max_length)
{
    std::string s;
    for (size_t i = 0; text && text[i] && i < max_length; i++)
    {
        const uint8_t c = (uint8_t)text[i];
        if (c < 0x20 || c == 0x7F)
            continue;
        if (c < 0x80)
            s += (char)c;
        else if (c < 0xA0)
        {
            if (Cp1252High[c - 0x80])
                append_utf8(s, Cp1252High[c - 0x80]);
        }
        else
            append_utf8(s, c);
    }
    return s;
}

std::string json_utf8(const char *text, size_t max_length)
{
    std::string s = "\"";
    const uint8_t *p = (const uint8_t *)(text ? text : "");
    for (size_t used = 0; *p;)
    {
        const uint8_t c = *p;
        if (c < 0x80)
        {
            ++p;
            if (c < 0x20 || c == 0x7F)
                continue;
            if (++used > max_length)
                break;
            if (c == '"' || c == '\\')
                s += '\\';
            s += (char)c;
            continue;
        }
        const size_t n = c >= 0xC2 && c < 0xE0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
        bool ok = n > 0;
        for (size_t k = 1; ok && k < n; ++k)
            ok = (p[k] & 0xC0) == 0x80;
        // U+2028 / U+2029: sah dalam JSON, tapi pemisah baris dalam JavaScript lama
        if (!ok || (c == 0xE2 && p[1] == 0x80 && (p[2] == 0xA8 || p[2] == 0xA9)))
        {
            p += ok ? n : 1;
            continue;
        }
        used += n;
        if (used > max_length)
            break;
        s.append((const char *)p, n);
        p += n;
    }
    s += '"';
    return s;
}

std::string cp1252_utf8(const char *text, size_t max_bytes)
{
    std::string s;
    const uint8_t *p = (const uint8_t *)(text ? text : "");
    while (*p && s.size() < max_bytes)
    {
        uint32_t code = *p;
        int n = 1;
        if (code >= 0x80)
        {
            n = (code & 0xE0) == 0xC0 ? 2 : (code & 0xF0) == 0xE0 ? 3 : (code & 0xF8) == 0xF0 ? 4 : 0;
            bool ok = n > 0;
            uint32_t v = n == 2 ? code & 0x1F : n == 3 ? code & 0x0F : code & 0x07;
            for (int k = 1; ok && k < n; k++)
            {
                if ((p[k] & 0xC0) != 0x80)
                    ok = false;
                else
                    v = v << 6 | (p[k] & 0x3F);
            }
            if (!ok)
            {
                ++p;  // bait rosak
                continue;
            }
            code = v;
        }
        p += n;
        if (code < 0x20 || code == 0x7F)
            continue;
        char out = '?';
        if (code < 0x80 || (code >= 0xA0 && code <= 0xFF))
            out = (char)code;
        else
            for (int k = 0; k < 32; k++)
                if (Cp1252High[k] == code)
                {
                    out = (char)(0x80 + k);
                    break;
                }
        s += out;
    }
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
