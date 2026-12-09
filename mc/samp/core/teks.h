// C++, mc/samp/core/teks.h, semua platform.
// Teks dari server SA-MP ialah Windows-1252 (cp1252), macam client PC. UI mcui (JSON dalam WebView) perlukan UTF-8.
#pragma once

#include <cstddef>
#include <string>

namespace mcsamp
{
// Rentetan JSON (dengan tanda petik) dari teks cp1252: aksara kawalan dibuang, " \ dilepaskan, 0x80-0xFF ke UTF-8.
std::string json_cp1252(const char *teks, size_t panjang_maks = 4096);

// Salin teks untuk fon GTA (teks status 2D): ASCII boleh cetak sahaja, '~' (kod format GTA) jadi '-', lain jadi '?'.
void ascii_gta(const char *teks, char *keluar, size_t saiz);
}  // namespace mcsamp
