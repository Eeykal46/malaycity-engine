// C++17, platform/pc/launcher/json.h, Windows (PC). Pembaca JSON kecil untuk launcher (manifest hosting, indeks fail).
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace mcpc
{
class Json
{
public:
    enum Type
    {
        Null,
        Bool,
        Number,
        String,
        Array,
        Object
    };

    // false = bukan JSON yang sah (atau ada sisa selepas nilai)
    static bool parse(std::string_view text, Json &out);
    static std::string quote(std::string_view text);  // teks jadi rentetan JSON, dengan tanda petik

    Type type() const { return type_; }
    const std::vector<Json> &items() const { return items_; }
    const std::map<std::string, Json> &members() const { return members_; }

    // Ahli objek; bukan objek atau tiada: nilai Null
    const Json &operator[](const char *key) const;
    std::string text(const char *missing = "") const;
    int64_t number(int64_t missing = 0) const;
    bool flag(bool missing = false) const;

private:
    struct Reader;
    Type type_ = Null;
    bool bool_ = false;
    double number_ = 0;
    std::string string_;
    std::vector<Json> items_;
    std::map<std::string, Json> members_;
};
}  // namespace mcpc
