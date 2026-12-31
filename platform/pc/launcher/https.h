// C++17, platform/pc/launcher/https.h, Windows (PC). HTTP(S) launcher lewat WinHTTP: TLS, sijil akar dan proksi milik Windows sendiri.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

namespace mcpc
{
struct HttpRequest
{
    std::string url;
    int64_t from = 0;  // > 0: Range "bytes=<from>-"
    int connect_ms = 15000, read_ms = 30000;
    // Kepala jawapan: kod HTTP dan Content-Range ("" = tiada). false = berhenti (tetapkan error sendiri)
    std::function<bool(int code, const std::string &range)> head;
    // Setiap ketul badan. false = berhenti
    std::function<bool(const char *data, size_t size)> body;
};

// true = badan penuh diterima. error: sebab, untuk log dan pemain
bool http_get(const HttpRequest &request, std::string &error);
// Fail teks kecil; kod selain 200 = gagal ("HTTP 404")
bool http_text(const std::string &url, std::string &text, std::string &error, int connect_ms = 15000, int read_ms = 30000);
}  // namespace mcpc
