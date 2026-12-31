// C++17, platform/pc/setup/webview2_runtime.h, Windows (PC). Microsoft Edge WebView2 Runtime: launcher dan UI game memerlukannya. Windows 11 ada
// sendiri, kebanyakan Windows 10 pun; yang tiada dipasang di sini, untuk pengguna ni sahaja.
#pragma once

#include <atomic>
#include <functional>
#include <string>

namespace setup
{
std::string webview2_version();  // "" = tiada
// Pemasang kecil Microsoft dimuat turun, tandatangannya disemak, dijalankan tanpa tetingkap. waiting: dipanggil ~10 kali sesaat
bool install_webview2(const std::atomic<bool> &stop, const std::function<void()> &waiting);
}  // namespace setup
