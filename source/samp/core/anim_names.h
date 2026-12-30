// C++, source/samp/core/anim_names.h, semua platform (tiada kod GTA).
// S5b: jadual ID animasi SA-MP 0.3.7 (anim_names.cpp) + bendera animasi sync on-foot. Nilai u32 dalam paket 207 =
// ID (16 bit bawah) | bendera << 16. Bendera ikut client SA-MP PC 0.3.7-R5 (client Android lama
// CPlayerPed::GetNetworkAnimation / PlayNetworkAnimation): bit 0-7 delta, 8 loop, 9 lockX, 10 lockY, 11 freeze,
// 12-13 masa (0 = 0, 1 = -1, 2 = > 0), bit 15 = animasi asli GTA (jalan / lari / berdiri: pemain lain tak main
// semula).
#pragma once
#include <cstdint>

namespace mcsamp
{
constexpr uint16_t AnimCount = 1811;
extern const char *const AnimNames[AnimCount + 1];  // 0 = "", 1..1811 = "PUSTAKA:NAMA"

// "PUSTAKA:NAMA" untuk ID (1..1811), nullptr kalau luar jadual.
const char *anim_full_name(uint16_t id);
// Pecah ID kepada pustaka + nama (huruf asal jadual). false kalau luar jadual.
bool anim_split(uint16_t id, char *lib, unsigned lib_size, char *name, unsigned name_size);
// ID untuk pustaka + nama (tak kira huruf besar/kecil), 0 kalau tiada dalam jadual.
uint16_t anim_id(const char *lib, const char *name);

constexpr uint32_t AnimNativeFlag = 0x8000u;  // bit 15 bendera = animasi asli GTA
struct AnimFlags
{
    float delta = 4.0f;
    bool loop = false, lock_x = false, lock_y = false, freeze = false;
    int32_t time = 0;  // 0, -1 atau 1 (cuma tanda: masa sebenar tak dihantar dalam sync)
    bool native = false;
};
uint16_t anim_flags_encode(const AnimFlags &f);
AnimFlags anim_flags_decode(uint16_t flags);
}  // namespace mcsamp
