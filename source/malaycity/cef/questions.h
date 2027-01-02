// C++17, source/malaycity/cef/questions.h, semua platform.
// Halaman yang mahu menggunakan mikrofon: pemain ditanya dulu, dalam kotak mcui #wa (pilihan user A, 2 Jan 2027). Jawapannya diingat untuk laman
// tu sampai app ditutup.
#pragma once

#include <string>

namespace malaycity
{
void page_asks(int page, const std::string &what, const std::string &site);  // page = nombor platform; jawapan: MC_WEB_ANSWER
void page_asks_no_more(int page);                                            // halaman ditutup atau membuka alamat lain
bool questions_ui(const std::string &event, const std::string &args);        // dari mcui. false = bukan untuk kita
}  // namespace malaycity
