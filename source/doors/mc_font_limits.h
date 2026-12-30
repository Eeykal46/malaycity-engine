// C++, source/doors/mc_font_limits.h, semua platform (source GTA 2.10).
// Pintu data untuk salinan Code/Renderer/font.cpp (audit S0-S14, 22 Dis 2026). Teks TextDraw SA-MP sampai 799 aksara, tapi
// penimbal CFont cukup untuk teks GTA sahaja (paling panjang 400):
//   fontBuffer[512]   : satu baris lebih 486 aksara (tiada ~n~, tiada balut) ditulis melepasi hujung: memori statik rosak;
//   NewTempChars[400] : bila baris berbalut dan teks ada warna (~r~, ~w~ ...), BAKI teks disalin ke sini: tindanan rosak
//                       = crash pada panel maklumat / peraturan server yang panjang dan berwarna.
// SA-MP PC tampal had yang sama (CFont::ProcessCurrentString guna penimbal samp.dll yang lebih besar). Logik GTA kekal
// (ujian &fontBuffer[512] / &NewTempChars[400] tak berubah), cuma memori di belakangnya cukup untuk teks paling panjang.
// Baris pintu kedua (dalam CFont::ProcessCurrentString, lepas tatasusunan tempatan GTA): #define NewTempChars McFontLine.
#pragma once

static GxtChar McFontBuffer[4096] __attribute__((aligned(8)));
static GxtChar McFontLine[4096];

#define fontBuffer McFontBuffer
