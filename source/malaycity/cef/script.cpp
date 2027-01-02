// C++17, source/malaycity/cef/script.cpp, semua platform. Lihat script.h.
#include "script.h"

#include <cstdio>
#include <cstdlib>

namespace malaycity
{
// U+2028 dan U+2029 ialah akhir baris bagi WebView lama
std::string script_text(const std::string &text)
{
    std::string out = "\"";
    for (size_t i = 0; i < text.size(); ++i)
    {
        const unsigned char c = (unsigned char)text[i];
        if (c == '"' || c == '\\')
            (out += '\\') += (char)c;
        else if (c < 0x20 || c == '<')
        {
            char code[8];
            snprintf(code, sizeof(code), "\\u%04x", c);
            out += code;
        }
        else if (text.compare(i, 3, "\xE2\x80\xA8") == 0 || text.compare(i, 3, "\xE2\x80\xA9") == 0)
        {
            out += (unsigned char)text[i + 2] == 0xA8 ? "\\u2028" : "\\u2029";
            i += 2;
        }
        else
            out += (char)c;
    }
    return out + '"';
}

std::string script_number(float value)
{
    if (value != value)
        return "NaN";
    if (value - value != 0.0f)
        return value > 0 ? "Infinity" : "-Infinity";
    char text[32];
    for (int digits = 6; digits <= 9; ++digits)
    {
        snprintf(text, sizeof(text), "%.*g", digits, (double)value);
        if (strtof(text, nullptr) == value)
            break;
    }
    return text;
}
}  // namespace malaycity
