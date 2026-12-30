// C++, source/samp/core/config_file.cpp, semua platform (tiada kod GTA)
// Peraturan baca + tulis ikut CConfig SA-MP PC (dashr9230/sa-mp saco/config.cpp; nota sa-engine phase3 trace-notes.md
// "sa-mp.cfg").
#include "config_file.h"

#include <cstdio>
#include <cstdlib>

namespace mcsamp
{
namespace
{
constexpr size_t MaxFile = 64 * 1024, MaxLine = 255, MaxKey = 40, MaxKeys = 512;

bool blank(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}
}  // namespace

const ConfigFile::Entry *ConfigFile::find(const char *key) const
{
    for (const Entry &e : entries_)
        if (e.key == key)
            return &e;
    return nullptr;
}

void ConfigFile::put(const std::string &key, const std::string &value)
{
    for (Entry &e : entries_)
        if (e.key == key)
        {
            e.value = value;
            return;
        }
    if (entries_.size() < MaxKeys)
        entries_.push_back(Entry{key, value});
}

void ConfigFile::parse(const std::string &text)
{
    for (size_t at = 0; at < text.size();)
    {
        size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = text.substr(at, end - at < MaxLine ? end - at : MaxLine);
        at = end + 1;

        size_t i = 0;
        while (i < line.size() && blank(line[i]))
            ++i;
        if (i == line.size() || line[i] == ';' || line[i] == '[')
            continue;
        std::string key;
        for (; i < line.size() && !blank(line[i]) && line[i] != '=' && line[i] != ';'; ++i)
            key += line[i] >= 'A' && line[i] <= 'Z' ? (char)(line[i] - 'A' + 'a') : line[i];
        while (i < line.size() && blank(line[i]))
            ++i;
        if (key.empty() || key.size() > MaxKey || i == line.size() || line[i] != '=')
            continue;
        ++i;
        while (i < line.size() && blank(line[i]))
            ++i;
        size_t last = line.size();
        while (last > i && blank(line[last - 1]))
            --last;
        if (last > i)
            put(key, line.substr(i, last - i));
    }
}

std::string ConfigFile::text() const
{
    std::string out;
    for (const Entry &e : entries_)
        out += e.key + "=" + e.value + "\r\n";
    return out;
}

bool ConfigFile::load(const char *path)
{
    entries_.clear();
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    std::string text(MaxFile, '\0');
    text.resize(fread(&text[0], 1, text.size(), f));
    fclose(f);
    parse(text);
    return true;
}

bool ConfigFile::save(const char *path) const
{
    // tulis ke fail sebelah dulu: app yang dimatikan di tengah jalan tak boleh hilangkan tetapan lama
    const std::string next = std::string(path) + ".new", out = text();
    FILE *f = fopen(next.c_str(), "wb");
    if (!f)
        return false;
    const bool written = fwrite(out.data(), 1, out.size(), f) == out.size();
    if (fclose(f) != 0 || !written)
    {
        remove(next.c_str());
        return false;
    }
#ifdef _WIN32
    remove(path);  // rename Windows tak ganti fail yang ada
#endif
    if (rename(next.c_str(), path) == 0)
        return true;
    remove(next.c_str());
    return false;
}

int ConfigFile::number(const char *key, int missing) const
{
    const Entry *e = find(key);
    if (!e)
        return missing;
    if (e->value[0] == '"' || e->value.find('.') != std::string::npos)
        return 0;
    return atoi(e->value.c_str());
}

std::string ConfigFile::string(const char *key) const
{
    const Entry *e = find(key);
    if (!e || e->value.size() < 2 || e->value[0] != '"' || e->value[e->value.size() - 1] != '"')
        return std::string();
    return e->value.substr(1, e->value.size() - 2);
}

void ConfigFile::set(const char *key, int value)
{
    put(key, std::to_string(value));
}
}  // namespace mcsamp
