// C++17, platform/pc/setup/uninstaller.h, Windows (PC). Buang MALAYCITY dari Settings > Apps. Windows sendiri dah bertanya "Uninstall?", jadi di
// sini tiada tetingkap. Yang dibuang: app, data game, shortcut, daftar Windows. Yang kekal: gambar F8, simpanan GTA, fail posisi /save dan /rs,
// dan apa-apa dalam folder tu yang bukan milik MALAYCITY.
#pragma once

#include <windows.h>

#include <string>

namespace setup
{
// uninstall.exe dalam folder app: menjalankan salinannya dalam folder sementara, sebab Windows tak boleh membuang program yang sedang jalan
int uninstall();
// Salinan tu. first = proses uninstall.exe yang memulakannya, 0 = tiada
int remove_app(const std::string &folder, DWORD first);
}  // namespace setup
