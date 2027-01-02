// C++17, server/plugin/core/text.h, plugin server open.mp.
// Teks skrip PAWN ialah bait, dan skrip lama ditulis dalam kod halaman Windows. Di rangkaian dan di halaman web semuanya UTF-8.
#pragma once

#include <string>

namespace malaycity
{
enum CodePage
{
    WindowsRussian = 1251,
    WindowsWest = 1252,
    Utf8 = 65001
};

// Kod halaman yang plugin faham
bool code_page_known(int page);

// Dari skrip: yang sudah UTF-8 sah dibiarkan, selain tu dibaca ikut kod halaman
std::string to_utf8(const std::string &script, int page);

// Ke skrip: aksara yang tiada dalam kod halaman jadi '?'. Utf8 = tak diubah
std::string from_utf8(const std::string &utf8, int page);
}  // namespace malaycity
