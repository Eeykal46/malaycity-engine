// C++17, platform/pc/launcher/microphone_test.h, PC. Tab Voice dalam tetapan launcher: mikrofon yang ada, dan ujian suara sendiri lewat jalan
// yang sama dengan voice chat dalam game (mc_microphone.h): yang kedengaran di sini, kedengaran di sana. Bunyi SDL dibuka kali pertama
// salah satu dipanggil dan kekal untuk game. Kedua-duanya boleh ambil masa: bukan dalam thread tetingkap, dan bukan serentak.
#pragma once

#include <atomic>
#include <functional>
#include <string>
#include <vector>

namespace mcpc
{
std::vector<std::string> microphones();

// Dengar 4 saat, kemudian mainkan balik. volume = Microphone Volume 0..200 %. report: kuat suara sekarang 0..100, ~20 kali sesaat.
// stop = true (thread lain): berhenti terus. false = mikrofon tak dapat dibuka
bool test_microphone(int volume, const std::atomic<bool> &stop, const std::function<void(bool playing, int level)> &report);
}  // namespace mcpc
