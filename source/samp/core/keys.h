// C++, source/samp/core/keys.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S5b panel kekunci SA-MP (mcui, butang C13 "Armor Plate" app Android lama, user pilih 13 Dis 2026): ALT, F, H, Y, N,
// 2 jadi kekunci SA-MP dalam sync on-foot (server: OnPlayerKeyStateChange, GetPlayerKeys). F juga hentikan special
// action (special_action.cpp). TAB = senarai pemain (mcui terus). ESC (S11) dan G (S6) ditambah bila fasa siap.
// Tiada kod GTA. Thread game sahaja.
#pragma once

#include <cstdint>

namespace mcsamp
{
struct OnFoot;

// Butang panel ditekan (mcui event "key", nama "alt" "f" "h" "y" "n" "2"). Kekunci dihantar sebagai ditekan selama
// 150 ms (denyut), cukup untuk sekurang-kurangnya satu paket sync: kekunci berubah = sync dihantar terus.
void key_press(const char *name);
// Setiap frame bila tersambung: F, G, H papan kekunci PC / gamepad buat kerja yang sama dengan butang skrin (kekunci sync
// sendiri datang terus dari pad: pad_keys_gta.cpp)
void keys_process();
// Sync on-foot pemain sendiri: kekunci panel yang masih ditekan ditambah ke kekunci + kekunci tambahan (YES / NO /
// CTRL_BACK, 2 bit atas bait senjata, macam client lama GetAdditionalKeys).
// KEY_CROUCH 200 ms setiap kali cangkung bertukar.
void keys_fill_onfoot(OnFoot &d);
void keys_not_on_foot();  // dalam kenderaan / mati: cangkung dilupakan
// S6a: sama untuk sync pemandu 200 / penumpang 211 (kekunci + bait senjata dengan kekunci tambahan)
void keys_fill(uint16_t &keys, uint8_t &weapon);
// S8d: kiraan tekanan butang panel sejak app mula (H penumpang = drive-by: banding dengan kiraan lepas)
unsigned key_presses(const char *name);
void keys_reset();  // putus / gmx
}  // namespace mcsamp
