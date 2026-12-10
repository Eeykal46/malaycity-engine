// C++, mc/samp/core/cari_lan.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Cari server SA-MP dalam WiFi yang sama. Query SA-MP (sama tab "LAN" client PC): "SAMP" + IP 4 bait + port 2 bait
// (little-endian) + 'i'. Jawapan: kepala 11 bait yang sama, u8 kata laluan, u16 pemain, u16 maks, u32 + nama server,
// u32 + gamemode, u32 + bahasa. Dihantar unicast ke setiap alamat subnet (bukan siaran, lihat cari_lan.h).
#include "cari_lan.h"

#include "samp_teras.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifndef _WIN32
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace
{
std::mutex Kunci;
bool Jumpa = false;
bool Diambil = false;
bool Bermula = false;
mcsamp::ServerLan Hasil;
std::string Status = "belum mula";
std::string Ringkas = "mula cari";  // untuk teks status ringkas (garis debug atas skrin)
mcsamp::KeadaanLan Keadaan = mcsamp::KeadaanLan::Cari;

void set_status(const std::string &s, const std::string &ringkas, mcsamp::KeadaanLan keadaan)
{
    std::lock_guard<std::mutex> k(Kunci);
    Status = s;
    Ringkas = ringkas;
    Keadaan = keadaan;
}

#ifndef _WIN32
struct Subnet
{
    std::string nama;
    uint32_t ip;    // susunan hos
    uint32_t mask;  // susunan hos
};

// Antara muka selular, VPN dan dalaman diabaikan: hanya WiFi / Ethernet / hotspot.
bool antara_muka_dikira(const char *nama)
{
    static const char *const Abai[] = {"lo", "pdp_ip", "utun", "ipsec", "rmnet", "ccmni", "llw", "awdl", "tun", "dummy",
                                       "v4-"};
    for (const char *a : Abai)
        if (strncmp(nama, a, strlen(a)) == 0)
            return false;
    return true;
}

std::vector<Subnet> senarai_subnet()
{
    std::vector<Subnet> v;
    ifaddrs *senarai = nullptr;
    if (getifaddrs(&senarai) != 0)
        return v;
    for (ifaddrs *i = senarai; i; i = i->ifa_next)
    {
        if (!i->ifa_addr || !i->ifa_netmask || i->ifa_addr->sa_family != AF_INET)
            continue;
        if (!(i->ifa_flags & IFF_UP) || (i->ifa_flags & IFF_LOOPBACK) || !antara_muka_dikira(i->ifa_name))
            continue;
        Subnet s;
        s.nama = i->ifa_name;
        s.ip = ntohl(((sockaddr_in *)i->ifa_addr)->sin_addr.s_addr);
        s.mask = ntohl(((sockaddr_in *)i->ifa_netmask)->sin_addr.s_addr);
        if (s.mask == 0xFFFFFFFFu || (s.ip & 0xFFFF0000u) == 0xA9FE0000u)  // /32, atau 169.254 (tiada DHCP)
            continue;
        if (s.mask < 0xFFFFFC00u)  // subnet lebih besar dari /22: imbas /24 sekeliling IP sendiri sahaja
            s.mask = 0xFFFFFF00u;
        v.push_back(s);
    }
    freeifaddrs(senarai);
    return v;
}

std::string ip_teks(uint32_t ip)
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

uint32_t baca32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

bool baca_info(const uint8_t *b, int n, mcsamp::ServerLan &s)
{
    if (n < 11 + 5 + 8 || memcmp(b, "SAMP", 4) != 0 || b[10] != 'i')
        return false;
    int o = 11;
    s.kata_laluan = b[o] != 0;
    o += 1;
    s.pemain = b[o] | (b[o + 1] << 8);
    o += 2;
    s.maks = b[o] | (b[o + 1] << 8);
    o += 2;
    auto teks = [&](char *keluar, size_t saiz) {
        if (o + 4 > n)
            return false;
        const uint32_t panjang = baca32(b + o);
        o += 4;
        if (panjang > (uint32_t)(n - o))
            return false;
        const size_t salin = panjang < saiz - 1 ? panjang : saiz - 1;
        memcpy(keluar, b + o, salin);
        keluar[salin] = 0;
        o += (int)panjang;
        return true;
    };
    return teks(s.nama, sizeof(s.nama)) && teks(s.mod, sizeof(s.mod));
}

void imbas(int port)
{
    const int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0)
    {
        set_status("soket UDP gagal", "soket UDP gagal", mcsamp::KeadaanLan::Gagal);
        mc_samp_log("cari server WiFi: soket UDP gagal");
        return;
    }
    for (unsigned cubaan = 1;; cubaan++)
    {
        const auto mula = std::chrono::steady_clock::now();
        const std::vector<Subnet> subnet = senarai_subnet();
        unsigned alamat = 0, dihantar = 0;
        std::string tempat;
        for (const Subnet &s : subnet)
        {
            const uint32_t rangkaian = s.ip & s.mask, siaran = rangkaian | ~s.mask;
            for (uint32_t h = rangkaian + 1; h < siaran; h++)
            {
                if (h == s.ip)
                    continue;
                alamat++;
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
                    dihantar++;
            }
            tempat += (tempat.empty() ? "" : ", ") + s.nama + " " + ip_teks(s.ip) + "/" + std::to_string(bit_mask(s.mask));
        }
        char st[200];
        snprintf(st, sizeof(st), "%s, %u/%u alamat port %d, cubaan %u", tempat.empty() ? "tiada WiFi" : tempat.c_str(),
                 dihantar, alamat, port, cubaan);
        std::string ringkas = !alamat     ? "tiada WiFi, sambung WiFi yang sama dengan laptop"
                              : !dihantar ? "izinkan Rangkaian Setempat (Tetapan > MalayCity)"
                                          : "cubaan " + std::to_string(cubaan) + ", " + std::to_string(alamat) + " alamat";
        set_status(st, ringkas, !alamat ? mcsamp::KeadaanLan::TiadaWifi
                                : !dihantar ? mcsamp::KeadaanLan::TiadaIzin
                                            : mcsamp::KeadaanLan::Cari);
        if (cubaan <= 3 || cubaan % 20 == 0)
            mc_samp_log("cari server WiFi: %s%s", st,
                        alamat && !dihantar ? " (semua gagal dihantar: izin Rangkaian Setempat belum diberi?)" : "");

        // tunggu jawapan sampai 1.5 s
        while (std::chrono::steady_clock::now() - mula < std::chrono::milliseconds(1500))
        {
            const int baki = (int)std::chrono::duration_cast<std::chrono::milliseconds>(
                                 std::chrono::milliseconds(1500) - (std::chrono::steady_clock::now() - mula))
                                 .count();
            pollfd p;
            p.fd = sock;
            p.events = POLLIN;
            p.revents = 0;
            if (poll(&p, 1, baki > 0 ? baki : 0) <= 0)
                break;
            uint8_t b[2048];
            sockaddr_in dari;
            socklen_t panjang = sizeof(dari);
            const int n = (int)recvfrom(sock, b, sizeof(b), 0, (sockaddr *)&dari, &panjang);
            mcsamp::ServerLan s;
            if (n <= 0 || !baca_info(b, n, s))
                continue;
            inet_ntop(AF_INET, &dari.sin_addr, s.ip, sizeof(s.ip));
            s.port = ntohs(dari.sin_port);
            {
                std::lock_guard<std::mutex> k(Kunci);
                Hasil = s;
                Jumpa = true;
                Status = std::string("jumpa ") + s.ip + ":" + std::to_string(s.port);
            }
            // log terus dari thread: rangkaian_proses (yang log "jumpa server WiFi") cuma jalan bila game dah mula
            mc_samp_log("cari server WiFi: jawapan dari %s:%d (cubaan %u)", s.ip, (int)s.port, cubaan);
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
bool cari_lan_mula(int port)
{
#ifdef _WIN32
    // PC (F6): Winsock + GetAdaptersAddresses belum ditulis
    (void)port;
    set_status("cari WiFi belum ada di platform ni", "cari WiFi belum ada di platform ni", mcsamp::KeadaanLan::Gagal);
    return false;
#else
    {
        std::lock_guard<std::mutex> k(Kunci);
        if (Bermula)
            return true;
        Bermula = true;
    }
    std::thread(imbas, port).detach();
    return true;
#endif
}

bool cari_lan_hasil(ServerLan &hasil)
{
    std::lock_guard<std::mutex> k(Kunci);
    if (!Jumpa || Diambil)
        return false;
    Diambil = true;
    hasil = Hasil;
    return true;
}

KeadaanLan cari_lan_keadaan()
{
    std::lock_guard<std::mutex> k(Kunci);
    return Keadaan;
}

void cari_lan_status(char *keluar, unsigned saiz, bool ringkas)
{
    std::lock_guard<std::mutex> k(Kunci);
    snprintf(keluar, saiz, "%s", ringkas ? Ringkas.c_str() : Status.c_str());
}
}  // namespace mcsamp
