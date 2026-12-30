// C++17, platform/pc/launcher/ini_file.cpp, Windows (PC). Lihat ini_file.h.
#include "ini_file.h"

#include <cstdio>

namespace mcpc
{
namespace
{
std::string trim(const std::string &s)
{
    size_t a = 0, b = s.size();
    while (a < b && (unsigned char)s[a] <= ' ')
        ++a;
    while (b > a && (unsigned char)s[b - 1] <= ' ')
        --b;
    return s.substr(a, b - a);
}
}  // namespace

IniFile IniFile::parse(const std::string &text)
{
    IniFile ini;
    for (size_t start = 0; start < text.size();)
    {
        size_t end = text.find_first_of("\r\n", start);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = trim(text.substr(start, end - start));
        start = end + 1;
        if (line.empty() || line[0] == ';' || line[0] == '#')
            continue;
        if (line.front() == '[' && line.back() == ']')
        {
            ini.sections_.push_back({trim(line.substr(1, line.size() - 2)), {}});
            continue;
        }
        const size_t eq = line.find('=');  // '=' pertama sahaja: nilai boleh ada '='
        if (eq == std::string::npos)
            continue;
        if (ini.sections_.empty())
            ini.sections_.push_back({"", {}});
        ini.sections_.back().items.emplace_back(trim(line.substr(0, eq)), trim(line.substr(eq + 1)));
    }
    return ini;
}

std::string IniFile::write() const
{
    std::string out;
    for (const Section &s : sections_)
    {
        if (!s.name.empty())
            out += "[" + s.name + "]\n";
        for (const auto &[key, value] : s.items)
            out += key + "=" + value + "\n";
        out += "\n";
    }
    return out;
}

const std::string *IniFile::get(const char *section, const char *key) const
{
    for (const Section &s : sections_)
        if (s.name == section)
            for (const auto &item : s.items)
                if (item.first == key)
                    return &item.second;
    return nullptr;
}

std::string IniFile::get(const char *section, const char *key, const char *missing) const
{
    const std::string *value = get(section, key);
    return value ? *value : missing;
}

void IniFile::put(const char *section, const char *key, const std::string &value)
{
    Section *found = nullptr;
    for (Section &s : sections_)
        if (!found && s.name == section)
            found = &s;
    if (!found)
    {
        sections_.push_back({section, {}});
        found = &sections_.back();
    }
    for (auto &item : found->items)
        if (item.first == key)
        {
            item.second = value;
            return;
        }
    found->items.emplace_back(key, value);
}

void IniFile::remove(const char *section, const char *key)
{
    for (Section &s : sections_)
        if (s.name == section)
            for (size_t i = s.items.size(); i--;)
                if (s.items[i].first == key)
                    s.items.erase(s.items.begin() + (std::ptrdiff_t)i);
}

bool read_text(const std::string &path, std::string &out)
{
    out.clear();
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return false;
    char block[16384];
    for (size_t n; (n = fread(block, 1, sizeof(block), f)) > 0;)
        out.append(block, n);
    const bool good = !ferror(f);
    fclose(f);
    return good;
}

void make_folders(const std::string &file)
{
    for (size_t i = file.find('/'); i != std::string::npos; i = file.find('/', i + 1))
        if (i && file[i - 1] != ':')
            mkdir(file.substr(0, i).c_str(), 0755);
}

bool write_text(const std::string &path, const std::string &text)
{
    make_folders(path);
    const std::string part = path + ".tmp";
    FILE *f = fopen(part.c_str(), "wb");
    if (!f)
        return false;
    const bool written = fwrite(text.data(), 1, text.size(), f) == text.size() && fflush(f) == 0 && _commit(_fileno(f)) == 0;
    if (fclose(f) != 0 || !written || rename(part.c_str(), path.c_str()) != 0)
    {
        ::remove(part.c_str());
        return false;
    }
    return true;
}
}  // namespace mcpc
