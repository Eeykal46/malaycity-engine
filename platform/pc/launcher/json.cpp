// C++17, platform/pc/launcher/json.cpp, Windows (PC). Lihat json.h.
#include "json.h"

#include <cstdio>
#include <cstdlib>

namespace mcpc
{
struct Json::Reader
{
    const char *p, *end;

    void space()
    {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
            ++p;
    }

    bool word(const char *w)
    {
        const char *q = p;
        for (; *w; ++w, ++q)
            if (q >= end || *q != *w)
                return false;
        p = q;
        return true;
    }

    static int hex(char c)
    {
        return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
    }

    bool four(unsigned &out)
    {
        out = 0;
        for (int i = 0; i < 4; ++i, ++p)
        {
            const int d = p < end ? hex(*p) : -1;
            if (d < 0)
                return false;
            out = out << 4 | (unsigned)d;
        }
        return true;
    }

    static void utf8(std::string &out, unsigned c)
    {
        if (c < 0x80)
            out += (char)c;
        else if (c < 0x800)
        {
            out += (char)(0xC0 | c >> 6);
            out += (char)(0x80 | (c & 63));
        }
        else if (c < 0x10000)
        {
            out += (char)(0xE0 | c >> 12);
            out += (char)(0x80 | (c >> 6 & 63));
            out += (char)(0x80 | (c & 63));
        }
        else
        {
            out += (char)(0xF0 | c >> 18);
            out += (char)(0x80 | (c >> 12 & 63));
            out += (char)(0x80 | (c >> 6 & 63));
            out += (char)(0x80 | (c & 63));
        }
    }

    bool string(std::string &out)
    {
        ++p;  // "
        while (p < end && *p != '"')
        {
            if ((unsigned char)*p < 0x20)
                return false;
            if (*p != '\\')
            {
                out += *p++;
                continue;
            }
            if (++p >= end)
                return false;
            const char c = *p++;
            switch (c)
            {
            case '"': case '\\': case '/': out += c; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u':
            {
                unsigned a, b;
                if (!four(a))
                    return false;
                if (a >= 0xD800 && a < 0xDC00)  // pasangan surrogate
                {
                    if (end - p < 6 || p[0] != '\\' || p[1] != 'u')
                        return false;
                    p += 2;
                    if (!four(b) || b < 0xDC00 || b > 0xDFFF)
                        return false;
                    a = 0x10000 + ((a - 0xD800) << 10) + (b - 0xDC00);
                }
                utf8(out, a);
                break;
            }
            default: return false;
            }
        }
        if (p >= end)
            return false;
        ++p;
        return true;
    }

    bool value(Json &out, int depth)
    {
        space();
        if (p >= end || depth > 64)
            return false;
        switch (*p)
        {
        case '{':
            out.type_ = Object;
            ++p;
            space();
            if (p < end && *p == '}')
                return ++p, true;
            for (;;)
            {
                space();
                std::string key;
                if (p >= end || *p != '"' || !string(key))
                    return false;
                space();
                if (p >= end || *p++ != ':' || !value(out.members_[key], depth + 1))
                    return false;
                space();
                if (p >= end)
                    return false;
                if (*p == '}')
                    return ++p, true;
                if (*p++ != ',')
                    return false;
            }
        case '[':
            out.type_ = Array;
            ++p;
            space();
            if (p < end && *p == ']')
                return ++p, true;
            for (;;)
            {
                out.items_.emplace_back();
                if (!value(out.items_.back(), depth + 1))
                    return false;
                space();
                if (p >= end)
                    return false;
                if (*p == ']')
                    return ++p, true;
                if (*p++ != ',')
                    return false;
            }
        case '"':
            out.type_ = String;
            return string(out.string_);
        case 't':
            out.type_ = Bool;
            out.bool_ = true;
            return word("true");
        case 'f':
            out.type_ = Bool;
            return word("false");
        case 'n':
            return word("null");
        default:
        {
            const char *q = p;
            while (q < end && ((*q >= '0' && *q <= '9') || *q == '-' || *q == '+' || *q == '.' || *q == 'e' || *q == 'E'))
                ++q;
            const std::string digits(p, q);
            char *stop = nullptr;
            out.type_ = Number;
            out.number_ = strtod(digits.c_str(), &stop);
            if (digits.empty() || !stop || *stop)
                return false;
            p = q;
            return true;
        }
        }
    }
};

bool Json::parse(std::string_view text, Json &out)
{
    out = Json();
    if (text.size() >= 3 && !text.compare(0, 3, "\xEF\xBB\xBF"))
        text.remove_prefix(3);
    Reader r{text.data(), text.data() + text.size()};
    if (!r.value(out, 0))
        return false;
    r.space();
    return r.p == r.end;
}

std::string Json::quote(std::string_view text)
{
    std::string out = "\"";
    for (const char c : text)
    {
        if (c == '"' || c == '\\')
            (out += '\\') += c;
        else if ((unsigned char)c < 0x20)
        {
            char code[8];
            snprintf(code, sizeof(code), "\\u%04x", c);
            out += code;
        }
        else
            out += c;
    }
    return out += '"';
}

const Json &Json::operator[](const char *key) const
{
    static const Json none;
    const auto it = members_.find(key);
    return it == members_.end() ? none : it->second;
}

std::string Json::text(const char *missing) const
{
    return type_ == String ? string_ : missing;
}

int64_t Json::number(int64_t missing) const
{
    if (type_ == Number)
        return (int64_t)number_;
    if (type_ == String)  // PHP kadang-kadang tulis nombor sebagai rentetan
    {
        char *stop = nullptr;
        const long long n = strtoll(string_.c_str(), &stop, 10);
        if (stop && stop != string_.c_str() && !*stop)
            return n;
    }
    return missing;
}

bool Json::flag(bool missing) const
{
    return type_ == Bool ? bool_ : missing;
}
}  // namespace mcpc
