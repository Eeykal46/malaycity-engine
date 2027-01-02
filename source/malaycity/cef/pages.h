// C++17, source/malaycity/cef/pages.h, semua platform. Yang bahagian lain sistem cef perlukan daripada cef.cpp.
#pragma once

#include <string>

namespace malaycity
{
// Event kepada setiap halaman yang sudah siap dimuat. values = nilai JavaScript dipisah koma
void event_to_pages(const char *name, const std::string &values);
}  // namespace malaycity
