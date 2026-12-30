// C++, source/samp/core/text.h, semua platform.
// Teks dari server SA-MP ialah Windows-1252 (cp1252), macam client PC. UI mcui (JSON dalam WebView) perlukan UTF-8.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace mcsamp
{
// Rentetan JSON (dengan tanda petik) dari teks cp1252: aksara kawalan dibuang, " \ dilepaskan, 0x80-0xFF ke UTF-8.
// lines = true (S10 teks dialog): \n dan \t kekal (baris baru, lajur / jarak tab), aksara kawalan lain tetap dibuang.
std::string json_cp1252(const char *text, size_t max_length = 4096, bool lines = false);

// Salin teks untuk fon GTA (teks status 2D): ASCII boleh cetak sahaja, '~' (kod format GTA) jadi '-', lain jadi '?'.
void ascii_gta(const char *text, char *out, size_t size);

// S12e: satu bait cp1252 ke titik kod Unicode (0x80-0x9F ikut jadual Windows-1252; bait tiada aksara = 0).
uint32_t unicode_cp1252(unsigned char c);

// S4: teks cp1252 ke UTF-8 biasa (log), aksara kawalan dibuang.
std::string utf8_cp1252(const char *text, size_t max_length = 4096);

// S17b: rentetan JSON (dengan tanda petik) dari teks UTF-8 (tajuk radio): " \ dilepaskan, aksara kawalan dan bait rosak
// dibuang, dipotong pada sempadan aksara bila melebihi max_length bait.
std::string json_utf8(const char *text, size_t max_length = 4096);

// S4: teks UTF-8 (bar chat mcui) ke cp1252 untuk server: aksara tiada dalam cp1252 jadi '?', aksara kawalan dibuang,
// UTF-8 rosak dilangkau satu bait. Paling banyak max_bytes bait.
std::string cp1252_utf8(const char *text, size_t max_bytes);
}  // namespace mcsamp
