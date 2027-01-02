// C++17, server/plugin/cef/cef.h, plugin server open.mp. Halaman web dalam game: fungsi PAWN yang sama dengan cef.inc samp-cef.
#pragma once

#include "../core/plugin.h"

#include <memory>

namespace malaycity
{
std::unique_ptr<System> make_cef();
}
