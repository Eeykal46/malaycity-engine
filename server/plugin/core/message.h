// C++17, server/plugin/core/message.h, plugin server open.mp (Windows + Linux, 32-bit).
// Satu mesej antara plugin dan app, kedua-dua arah, dalam RPC MessageRpc:
//   u8 nombor sistem, u8 nombor mesej, kemudian isinya. Nombor little-endian; teks = panjang (u8 atau u16) + bait UTF-8.
// App membacanya dengan source/malaycity/core/message.h (fail sendiri, susunan yang sama).
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace malaycity
{
constexpr int MessageRpc = 250;

class Writer
{
public:
    Writer(uint8_t system, uint8_t message)
    {
        u8(system);
        u8(message);
    }

    void u8(uint8_t value) { bytes_.push_back(value); }
    void u16(uint16_t value) { little(value, 2); }
    void u32(uint32_t value) { little(value, 4); }
    void i32(int32_t value) { little((uint32_t)value, 4); }
    void f32(float value)
    {
        uint32_t bits;
        memcpy(&bits, &value, 4);
        little(bits, 4);
    }
    void text8(std::string_view text) { text_(text.substr(0, 0xFF), 1); }
    void text16(std::string_view text) { text_(text.substr(0, 0xFFFF), 2); }

    std::vector<uint8_t> &bytes() { return bytes_; }

private:
    void little(uint32_t value, int size)
    {
        for (int i = 0; i < size; ++i)
            bytes_.push_back((uint8_t)(value >> 8 * i));
    }
    void text_(std::string_view text, int length_size)
    {
        little((uint32_t)text.size(), length_size);
        bytes_.insert(bytes_.end(), text.begin(), text.end());
    }

    std::vector<uint8_t> bytes_;
};

// Setiap bacaan yang melebihi mesej memberi 0 / kosong, dan ok() jadi palsu
class Reader
{
public:
    Reader(const uint8_t *data, size_t size) : at_(data), end_(data + size) {}

    bool ok() const { return ok_; }
    uint8_t u8() { return (uint8_t)little(1); }
    uint16_t u16() { return (uint16_t)little(2); }
    uint32_t u32() { return little(4); }
    int32_t i32() { return (int32_t)little(4); }
    float f32()
    {
        const uint32_t bits = little(4);
        float value;
        memcpy(&value, &bits, 4);
        return value;
    }
    std::string text8() { return text_(u8()); }
    std::string text16() { return text_(u16()); }

private:
    bool has(size_t size)
    {
        if ((size_t)(end_ - at_) < size)
            ok_ = false;
        return ok_;
    }
    uint32_t little(int size)
    {
        uint32_t value = 0;
        if (!has((size_t)size))
            return 0;
        for (int i = 0; i < size; ++i)
            value |= (uint32_t)*at_++ << 8 * i;
        return value;
    }
    std::string text_(size_t size)
    {
        if (!has(size))
            return {};
        std::string text(reinterpret_cast<const char *>(at_), size);
        at_ += size;
        return text;
    }

    const uint8_t *at_, *end_;
    bool ok_ = true;
};
}  // namespace malaycity
