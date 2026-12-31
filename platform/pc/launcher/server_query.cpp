// C++17, platform/pc/launcher/server_query.cpp, Windows (PC). Lihat server_query.h.
// Paket: "SAMP" + 4 bait IP + port (little endian) + 'i'. Jawapan: 11 bait kepala yang sama + data.
#include "server_query.h"

#include "json.h"

#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>

#include <cstdlib>
#include <cstring>

namespace mcpc
{
namespace
{
const int Header = 11;
const char *const Offline = "{\"online\":false}";

unsigned u16(const unsigned char *b)
{
    return b[0] | (unsigned)b[1] << 8;
}

bool ipv4(const std::string &host, in_addr &out)  // paket SA-MP cuma ada 4 bait alamat
{
    addrinfo wanted, *found = nullptr;
    memset(&wanted, 0, sizeof(wanted));
    wanted.ai_family = AF_INET;
    wanted.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(host.c_str(), nullptr, &wanted, &found) != 0 || !found)
        return false;
    out = reinterpret_cast<const sockaddr_in *>(found->ai_addr)->sin_addr;
    freeaddrinfo(found);
    return true;
}

std::string server_name(const unsigned char *text, size_t size)  // SA-MP: Windows-1252, bukan UTF-8
{
    wchar_t wide[512];
    char out[1600];
    const int n = MultiByteToWideChar(1252, 0, (const char *)text, (int)size, wide, 512);
    const int m = n > 0 ? WideCharToMultiByte(CP_UTF8, 0, wide, n, out, sizeof(out), nullptr, nullptr) : 0;
    return std::string(out, (size_t)(m > 0 ? m : 0));
}

bool read_answer(const unsigned char *b, int size, unsigned long ping, std::string &out)
{
    if (size < Header + 9 || b[10] != 'i')
        return false;
    const unsigned char *d = b + Header;
    const size_t length = u16(d + 5) | (size_t)u16(d + 7) << 16, room = (size_t)size - Header - 9;
    const std::string name = length <= room && length <= 512 ? server_name(d + 9, length) : "";
    out = "{\"online\":true,\"players\":" + std::to_string(u16(d + 1)) + ",\"max\":" + std::to_string(u16(d + 3)) + ",\"ping\":" +
          std::to_string(ping) + ",\"hostname\":" + Json::quote(name) + ",\"password\":" + (d[0] ? "true" : "false") + "}";
    return true;
}
}  // namespace

bool split_address(const std::string &address, std::string &host, int &port)
{
    const size_t colon = address.rfind(':');
    host = address.substr(0, colon);
    port = colon == std::string::npos ? 7777 : atoi(address.c_str() + colon + 1);
    return !host.empty() && port > 0 && port < 65536;
}

std::string query_server(const std::string &host, int port, int wait_ms)
{
    in_addr address;
    if (!ipv4(host, address))
        return Offline;
    for (int attempt = 0; attempt < 2; ++attempt)  // UDP hilang paket: satu cubaan beri "offline" palsu
    {
        const SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (s == INVALID_SOCKET)
            break;
        const DWORD wait = (DWORD)wait_ms;
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&wait, sizeof(wait));
        sockaddr_in to;
        memset(&to, 0, sizeof(to));
        to.sin_family = AF_INET;
        to.sin_port = htons((u_short)port);
        to.sin_addr = address;
        unsigned char packet[Header] = {'S', 'A', 'M', 'P'}, answer[2048];
        memcpy(packet + 4, &address, 4);
        packet[8] = (unsigned char)port;
        packet[9] = (unsigned char)(port >> 8);
        packet[10] = 'i';
        const ULONGLONG sent = GetTickCount64();
        int size = -1;
        // connect: hanya jawapan dari server tu diterima
        if (connect(s, (const sockaddr *)&to, sizeof(to)) == 0 && send(s, (const char *)packet, Header, 0) == Header)
            size = recv(s, (char *)answer, sizeof(answer), 0);
        const unsigned long ping = (unsigned long)(GetTickCount64() - sent);
        closesocket(s);
        std::string out;
        if (read_answer(answer, size, ping, out))
            return out;
    }
    return Offline;
}
}  // namespace mcpc
