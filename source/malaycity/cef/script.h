// C++17, source/malaycity/cef/script.h, semua platform. Nilai C++ sebagai kod JavaScript.
#pragma once

#include <string>

namespace malaycity
{
std::string script_text(const std::string &text);  // dengan tanda petik; juga JSON yang sah
std::string script_number(float value);            // perpuluhan paling pendek yang balik kepada float yang sama: 0.1, bukan 0.100000001
}  // namespace malaycity
