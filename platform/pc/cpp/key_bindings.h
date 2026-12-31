// C++17, platform/pc/cpp/key_bindings.h, PC. Kekunci yang pemain tukar dalam launcher (Settings > Controls, tab pilihan user 31 Dis 2026).
//
// Tiada jadual kekunci GTA atau SA-MP yang berubah. Sebaik satu kekunci atau butang tetikus ditekan, ia ditukar jadi kekunci ASAL yang
// kerjanya dia pilih (contoh Forward = E: menekan E ialah menekan W), dan yang tergusur mengambil tempatnya (menekan W ialah menekan E).
// Jadi setiap kekunci sentiasa ada tepat satu kerja, dan tiada kerja yang hilang.
#pragma once

#include <map>
#include <string>

namespace mcpc
{
// kerja ("forward", "fire", ...) -> kekunci: nama KeyboardEvent.code pelayar, atau "Mouse" + MouseEvent.button
using Keys = std::map<std::string, std::string>;

Keys usual_keys();
bool valid_keys(const Keys &keys);    // semua kerja ada, setiap kekunci dikenali, tiada yang berkongsi
std::string key_names_json();         // {"KeyW": "W", ...}: semua yang boleh dipilih, dengan nama untuk pemain
std::string keys_json(const Keys &keys);
void use_keys(const Keys &keys);      // sebelum game mula. Yang lain bertanya lewat mc_pc.h: mc_pc_key_meaning
std::string changed_keys_json();      // untuk halaman mcui: {"84": ["Y", 89], ...}, kod Windows kekunci asal -> yang perlu ditekan sekarang
}  // namespace mcpc
