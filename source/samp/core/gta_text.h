// C++, source/samp/core/gta_text.h, semua platform.
// Teks skrin GTA dari server (S11a GameText, S11b TextDraw): dibersihkan macam R5 + client Android lama sebelum
// CFont GTA lukis. Teras sahaja (fungsi tulen, boleh diuji tanpa game).
#pragma once

#include <cstddef>
#include <string>

namespace mcsamp
{
// Teks server (cp1252, token GTA ~r~ ~n~ ...) -> teks selamat untuk CFont:
// 1. aksara kawalan 1..31 -> ruang (R5 CGame::DisplayGameText; \n juga: CFont tak kenal, baris baru GTA = ~n~);
// 2. "~k~~NAMA_KAWALAN~" -> nama kekunci pemain (PC) atau "(LABEL)" (client lama MC_ReplaceKeyTokens: GTA mudah alih tiada
//    CMessages::InsertPlayerControlKeysInString, CFont buang token = ruang kosong);
// 3. '~' tanpa pasangan -> ruang (client lama MC_FixTildes; open.mp wiki: tilde ganjil boleh crash);
// 4. ruang di hujung dibuang kecuali teks semua ruang (bug CFont GTA: ruang hujung = seluruh teks kosong).
// Dipotong pada max_length bait dulu.
std::string gta_screen_text(const char *text, size_t max_length);

// Baris chat server (SA-MP PC): aksara kawalan 1..31 -> ruang, "~k~~NAMA_KAWALAN~" -> "(LABEL)"
std::string chat_line_text(const char *text);

// Label 3D (SA-MP PC): "~k~~NAMA_KAWALAN~" -> "(LABEL)" hanya bila teks dan hasilnya kurang 400 aksara; \n kekal
std::string label_text(const char *text);
}  // namespace mcsamp
