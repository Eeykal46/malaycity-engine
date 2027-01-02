// C++17, platform/pc/cpp/mc_pc_web.h, Windows (PC). Halaman dari server di atas lapisan mcui (mc_pc_ui.cpp), untuk mc_pc_web.cpp.
#pragma once

#include "web_pages.h"

// Dibuat kali pertama dipanggil; setup.script, loaded dan said diisi pemanggil, selebihnya mc_pc_ui.cpp. null = PC ni tiada WebView2. Thread
// tetingkap
mcpc::WebPages *mc_pc_ui_pages(mcpc::WebPages::Setup setup);

void mc_pc_web_frame();  // arahan dari thread game dijalankan. Thread tetingkap, setiap pusingan gelung acara
