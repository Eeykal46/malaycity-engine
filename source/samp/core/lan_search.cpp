// C++, source/samp/core/lan_search.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Cari server SA-MP dalam WiFi yang sama. Query SA-MP (sama tab "LAN" client PC): "SAMP" + IP 4 bait + port 2 bait
// (little-endian) + 'i'. Jawapan: kepala 11 bait yang sama, u8 kata laluan, u16 pemain, u16 maks, u32 + nama server,
// u32 + gamemode, u32 + bahasa. Dihantar unicast ke setiap alamat subnet (bukan siaran, lihat lan_search.h).
#include "lan_search.h"

#include "samp_core.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifndef _WIN32
#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
// getifaddrs baru ada sejak Android 7 (API 24): untuk Android 5 dan 6 senarai antara muka dibaca dengan ioctl
#if defined(__ANDROID__) && __ANDROID_API__ < 24
#define MC_INTERFACES_IOCTL
#include <sys/ioctl.h>
#else
#include <ifaddrs.h>
#endif
#endif

namespace
{
std::mutex Lock;
bool Found = false;
bool Taken = false;
bool Started = false;
mcsamp::LanServer Result;
std::string Status = "not started";
std::string Brief = "search started";  // untuk teks status ringkas (garis debug atas skrin)
mcsamp::LanState State = mcsamp::LanState::Searching;

void set_status(const std::string &s, const std::string &brief, mcsamp::LanState state)
{
    std::lock_guard<std::mutex> k(Lock);
    Status = s;
    Brief = brief;
    State = state;
}

#ifndef _WIN32
struct Subnet
{
    std::string name;
    uint32_t ip;    // susunan hos
    uint32_t mask;  // susunan hos
};

// Antara muka selular, VPN dan dalaman diabaikan: hanya WiFi / Ethernet / hotspot.
bool interfaces_counted(const char *name)
{
    static const char *const IgnoredIfaces[] = {"lo", "pdp_ip", "utun", "ipsec", "rmnet", "ccmni", "llw", "awdl", "tun", "dummy",
                                       "v4-"};
    for (const char *a : IgnoredIfaces)
        if (strncmp(name, a, strlen(a)) == 0)
            return false;
    return true;
}

void add_subnet(std::vector<Subnet> &v, const char *name, unsigned int flags, uint32_t ip, uint32_t mask)
{
    if (!(flags & IFF_UP) || (flags & IFF_LOOPBACK) || !interfaces_counted(name))
        return;
    if (mask == 0xFFFFFFFFu || (ip & 0xFFFF0000u) == 0xA9FE0000u)  // /32, atau 169.254 (tiada DHCP)
        return;
    if (mask < 0xFFFFFC00u)  // subnet lebih besar dari /22: imbas /24 sekeliling IP sendiri sahaja
        mask = 0xFFFFFF00u;
    v.push_back({name, ip, mask});
}

std::vector<Subnet> subnet_list()
{
    std::vector<Subnet> v;
#ifdef MC_INTERFACES_IOCTL
    const int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0)
        return v;
    ifreq list[32];
    ifconf conf;
    memset(&conf, 0, sizeof(conf));
    conf.ifc_len = sizeof(list);
    conf.ifc_req = list;
    if (ioctl(s, SIOCGIFCONF, &conf) == 0)
        for (int i = 0; i < conf.ifc_len / (int)sizeof(ifreq); i++)
        {
            ifreq flags = list[i], mask = list[i];
            if (list[i].ifr_addr.sa_family != AF_INET || ioctl(s, SIOCGIFFLAGS, &flags) != 0 || ioctl(s, SIOCGIFNETMASK, &mask) != 0)
                continue;
            add_subnet(v, list[i].ifr_name, (unsigned short)flags.ifr_flags,
                       ntohl(((sockaddr_in *)&list[i].ifr_addr)->sin_addr.s_addr),
                       ntohl(((sockaddr_in *)&mask.ifr_netmask)->sin_addr.s_addr));
        }
    close(s);
#else
    ifaddrs *ifaces = nullptr;
    if (getifaddrs(&ifaces) != 0)
        return v;
    for (ifaddrs *i = ifaces; i; i = i->ifa_next)
    {
        if (!i->ifa_addr || !i->ifa_netmask || i->ifa_addr->sa_family != AF_INET)
            continue;
        add_subnet(v, i->ifa_name, i->ifa_flags, ntohl(((sockaddr_in *)i->ifa_addr)->sin_addr.s_addr),
                   ntohl(((sockaddr_in *)i->ifa_netmask)->sin_addr.s_addr));
    }
    freeifaddrs(ifaces);
#endif
    return v;
}

std::string ip_text(uint32_t ip)
{
    char b[16];
    snprintf(b, sizeof(b), "%u.%u.%u.%u", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
    return b;
}

int bit_mask(uint32_t mask)
{
    int n = 0;
    while (mask & 0x80000000u)
    {
        n++;
        mask <<= 1;
    }
    return n;
}

uint32_t read32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

bool read_info(const uint8_t *b, int n, mcsamp::LanServer &s)
{
    if (n < 11 + 5 + 8 || memcmp(b, "SAMP", 4) != 0 || b[10] != 'i')
        return false;
    int o = 11;
    s.password = b[o] != 0;
    o += 1;
    s.players = b[o] | (b[o + 1] << 8);
    o += 2;
    s.max_players = b[o] | (b[o + 1] << 8);
    o += 2;
    auto text = [&](char *out, size_t size) {
        if (o + 4 > n)
            return false;
        const uint32_t length = read32(b + o);
        o += 4;
        if (length > (uint32_t)(n - o))
            return false;
        const size_t copy_len = length < size - 1 ? length : size - 1;
        memcpy(out, b + o, copy_len);
        out[copy_len] = 0;
        o += (int)length;
        return true;
    };
    return text(s.name, sizeof(s.name)) && text(s.gamemode, sizeof(s.gamemode));
}

void scan(int port)
{
    const int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0)
    {
        set_status("UDP socket failed", "UDP socket failed", mcsamp::LanState::Failed);
        mc_samp_log("WiFi server search: UDP socket failed");
        return;
    }
    for (unsigned attempts = 1;; attempts++)
    {
        const auto start_time = std::chrono::steady_clock::now();
        const std::vector<Subnet> subnet = subnet_list();
        unsigned address = 0, sent = 0;
        std::string interfaces;
        for (const Subnet &s : subnet)
        {
            const uint32_t net_addr = s.ip & s.mask, broadcast = net_addr | ~s.mask;
            for (uint32_t h = net_addr + 1; h < broadcast; h++)
            {
                if (h == s.ip)
                    continue;
                address++;
                uint8_t q[11];
                memcpy(q, "SAMP", 4);
                q[4] = (uint8_t)(h >> 24);
                q[5] = (uint8_t)(h >> 16);
                q[6] = (uint8_t)(h >> 8);
                q[7] = (uint8_t)h;
                q[8] = (uint8_t)(port & 0xFF);
                q[9] = (uint8_t)((port >> 8) & 0xFF);
                q[10] = 'i';
                sockaddr_in a;
                memset(&a, 0, sizeof(a));
                a.sin_family = AF_INET;
                a.sin_port = htons((uint16_t)port);
                a.sin_addr.s_addr = htonl(h);
                if (sendto(sock, q, sizeof(q), 0, (sockaddr *)&a, sizeof(a)) == (ssize_t)sizeof(q))
                    sent++;
            }
            interfaces += (interfaces.empty() ? "" : ", ") + s.name + " " + ip_text(s.ip) + "/" + std::to_string(bit_mask(s.mask));
        }
        char st[200];
        snprintf(st, sizeof(st), "%s, %u/%u addresses port %d, attempt %u", interfaces.empty() ? "no WiFi" : interfaces.c_str(),
                 sent, address, port, attempts);
        std::string brief = !address     ? "no WiFi, join the same WiFi as the laptop"
                              : !sent ? "allow Local Network (Settings > MalayCity)"
                                          : "attempt " + std::to_string(attempts) + ", " + std::to_string(address) + " addresses";
        set_status(st, brief, !address ? mcsamp::LanState::NoWifi
                                : !sent ? mcsamp::LanState::NoPermission
                                            : mcsamp::LanState::Searching);
        if (attempts <= 3 || attempts % 20 == 0)
            mc_samp_log("WiFi server search: %s%s", st,
                        address && !sent ? " (all sends failed: Local Network permission not granted?)" : "");

        // tunggu jawapan sampai 1.5 s
        while (std::chrono::steady_clock::now() - start_time < std::chrono::milliseconds(1500))
        {
            const int remaining = (int)std::chrono::duration_cast<std::chrono::milliseconds>(
                                 std::chrono::milliseconds(1500) - (std::chrono::steady_clock::now() - start_time))
                                 .count();
            pollfd p;
            p.fd = sock;
            p.events = POLLIN;
            p.revents = 0;
            if (poll(&p, 1, remaining > 0 ? remaining : 0) <= 0)
                break;
            uint8_t b[2048];
            sockaddr_in from_addr;
            socklen_t length = sizeof(from_addr);
            const int n = (int)recvfrom(sock, b, sizeof(b), 0, (sockaddr *)&from_addr, &length);
            mcsamp::LanServer s;
            if (n <= 0 || !read_info(b, n, s))
                continue;
            inet_ntop(AF_INET, &from_addr.sin_addr, s.ip, sizeof(s.ip));
            s.port = ntohs(from_addr.sin_port);
            {
                std::lock_guard<std::mutex> k(Lock);
                Result = s;
                Found = true;
                Status = std::string("found ") + s.ip + ":" + std::to_string(s.port);
            }
            // log terus dari thread: network_process (yang log "jumpa server WiFi") cuma jalan bila game dah mula
            mc_samp_log("WiFi server search: reply from %s:%d (attempt %u)", s.ip, (int)s.port, attempts);
            close(sock);
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    }
}
#endif
}  // namespace

namespace mcsamp
{
bool lan_search_start(int port)
{
#ifdef _WIN32
    // PC (F6): Winsock + GetAdaptersAddresses belum ditulis
    (void)port;
    set_status("WiFi search not available on this platform yet", "WiFi search not available on this platform yet", mcsamp::LanState::Failed);
    return false;
#else
    {
        std::lock_guard<std::mutex> k(Lock);
        if (Started)
            return true;
        Started = true;
    }
    std::thread(scan, port).detach();
    return true;
#endif
}

bool lan_search_result(LanServer &result)
{
    std::lock_guard<std::mutex> k(Lock);
    if (!Found || Taken)
        return false;
    Taken = true;
    result = Result;
    return true;
}

LanState lan_search_state()
{
    std::lock_guard<std::mutex> k(Lock);
    return State;
}

void lan_search_status(char *out, unsigned size, bool brief)
{
    std::lock_guard<std::mutex> k(Lock);
    snprintf(out, size, "%s", brief ? Brief.c_str() : Status.c_str());
}
}  // namespace mcsamp
