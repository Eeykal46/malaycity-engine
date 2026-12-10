// C++, mc/samp/core/rangkaian.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Rangkaian SA-MP 0.3.7, fasa S1 (docs/SAMP_FASA.md): sambung, jabat tangan, ClientJoin, InitGame, pemain masuk/
// keluar, gmx, masa dunia, ClientCheck, skor & ping. Ditulis semula dari client Android lama (net/netgame.cpp,
// net/netrpc.cpp: protokol yang sama dengan server MALAYCITY), tanpa kod GTA dan tanpa hook. RakNet edisi RakSAMP
// (mc/samp/vendor/raknet) buat jabat tangan + penyulitan SA-MP; di sini paket dan RPC sahaja. Pemain sendiri (S2:
// pilih kelas, spawn, RPC skrip pemain sendiri): pemain_saya.cpp.
#include "rangkaian.h"

#include "cari_lan.h"
#include "pemain_saya.h"
#include "rangkaian_dalam.h"
#include "samp_teras.h"
#include "teks.h"

#include "BitStream.h"
#include "NetworkTypes.h"
#include "PacketEnumerations.h"
#include "RakClientInterface.h"
#include "RakNetworkFactory.h"
#include "SAMP/SAMPRPC.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#endif

#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>

void gen_auth_key(char *buf, char *auth_in);  // mc/samp/vendor/raknet/SAMP/samp_auth.cpp

namespace
{
using namespace mcsamp;

constexpr int32_t VersiNetgame = 4057;  // SA-MP 0.3.7
constexpr uint8_t ModKlien = 1;
// gpci (serial client) dalam ClientJoin: sama tepat dengan client Android lama MALAYCITY (net/netgame.cpp AUTH_BS),
// supaya server kenal client mudah alih yang sama.
constexpr const char *AuthBs = "E02262CF28BC542486C558D4BE9EFB716592AFAF8B";
constexpr uint32_t SelaSambung = 1000;    // ms antara cubaan sambung (client lama)
constexpr uint32_t SelaTerima = 1000 / 30;  // terima paket 30 kali sesaat (client lama UpdateNetwork)
constexpr uint32_t SelaMintaSkor = 3000;  // RPC 155 paling kerap (client lama UpdatePlayerScoresAndPings)
constexpr uint32_t SelaPapanSkor = 1000;  // senarai pemain ke mcui bila papan skor terbuka (client lama PushPlayers)
constexpr uint32_t SelaBilangan = 2000;   // bilangan pemain ke pulau mcui (client lama)

int RpcClientCheck = 103;  // RPC 103 dua arah (open.mp ClientCheck); SAMPRPC.h tiada nama untuk ID ni

uint32_t ms_sekarang()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

struct
{
    std::string host;
    int port = 0;
    std::string kata_laluan;
    std::string versi = "0.3.7";
} Server;

// Alamat IPv4 dari DNS (thread latar, supaya thread game tak tersekat): host boleh nama domain (manifest launcher).
std::mutex KunciIp;
std::string IpServer;
bool DnsGagal = false;

RakClientInterface *Klien = nullptr;
Keadaan Kini = Keadaan::Tiada;
bool PernahSambung = false;
uint32_t MasaSambung, MasaTerima, MasaMintaSkor, MasaPapanSkor, MasaBilangan, MasaStatusLan;
unsigned BilCubaan;
std::string StatusKad;  // teks status ringkas (Melayu) untuk garis debug atas skrin, bukan notis
std::string NotisTerakhir;  // JSON notis sambungan mcui terakhir ("cst"), dihantar semula bila mcui sedia

TetapanServer Tetapan;
uint32_t VersiTetapan;
uint8_t JamDunia = 12, MinitDunia = 0;
bool TahanMasa = true;

Pemain Senarai[MaksPemain];
char NamaSaya[MaksNamaPemain + 1];
bool PapanSkor;
int BilanganDihantar = -1;

// had log supaya log telefon tak penuh (setiap peristiwa dikira, log N kali pertama)
unsigned BilJoin, BilQuit, BilTimer, BilSkor, BilCek, BilMasa, BilPaketLain;

bool selesai_ip(const std::string &host, std::string &ip)
{
    in_addr a;
    if (inet_pton(AF_INET, host.c_str(), &a) == 1)
    {
        ip = host;
        return true;
    }
    addrinfo petunjuk;
    memset(&petunjuk, 0, sizeof(petunjuk));
    petunjuk.ai_family = AF_INET;
    petunjuk.ai_socktype = SOCK_DGRAM;
    addrinfo *hasil = nullptr;
    if (getaddrinfo(host.c_str(), nullptr, &petunjuk, &hasil) != 0 || !hasil)
        return false;
    char buf[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, &((sockaddr_in *)hasil->ai_addr)->sin_addr, buf, sizeof(buf));
    freeaddrinfo(hasil);
    ip = buf;
    return !ip.empty();
}

void mula_dns()
{
    // PC (F6): WSAStartup mesti dipanggil dulu (RakNet buat masa Connect); di sini getaddrinfo boleh jalan dulu.
    std::thread([host = Server.host] {
        for (int cubaan = 0; cubaan < 200; cubaan++)
        {
            std::string ip;
            if (selesai_ip(host, ip))
            {
                std::lock_guard<std::mutex> k(KunciIp);
                IpServer = ip;
                DnsGagal = false;
                return;
            }
            {
                std::lock_guard<std::mutex> k(KunciIp);
                DnsGagal = true;
            }
            std::this_thread::sleep_for(std::chrono::seconds(3));
        }
    }).detach();
}

// ---------------------------------------------------------------- UI mcui

// Notis sambungan mcui (pulau gaya launcher, semua English; arahan user 10 Dis 2026: notis lain, chat lain).
// jenis: spin (sedang berjalan), ok (berjaya: notis sekejap), warn (user perlu buat sesuatu), err (gagal).
// teks = literal kita sendiri (ASCII/UTF-8, tiada " atau \); tambahan = teks dari server (CP1252, contoh nama server).
void notis(const char *jenis, const char *teks, const char *tambahan = nullptr)
{
    std::string j = std::string("{\"k\":\"") + jenis + "\",\"t\":\"" + teks + "\"";
    if (tambahan && tambahan[0])
        j += ",\"s\":" + json_cp1252(tambahan);
    j += '}';
    if (j == NotisTerakhir)
        return;
    NotisTerakhir = j;
    mc_ui_hantar("cst", j.c_str());
}

// Status ringkas (Melayu) untuk garis debug atas skrin (teks_status). Bukan notis: notis guna notis().
void status_kad(const char *teks)
{
    StatusKad = teks ? teks : "";
}

std::string json_pemain()
{
    std::string j = "{\"srv\":" + json_cp1252(Tetapan.nama_server) + ",\"me\":" + std::to_string(Tetapan.id_saya) +
                    ",\"p\":[";
    bool pertama = true;
    auto tambah = [&](int id, const Pemain &p) {
        char warna[8];
        snprintf(warna, sizeof(warna), "%06X", p.warna ? (unsigned)(p.warna >> 8) : 0xFFFFFFu);
        if (!pertama)
            j += ',';
        pertama = false;
        j += "[" + std::to_string(id) + "," + json_cp1252(p.nama) + ",\"" + warna + "\"," + std::to_string(p.skor) +
             "," + std::to_string(p.ping) + "," + (p.npc ? "1" : "0") + "]";
    };
    if (Kini == Keadaan::Tersambung || Kini == Keadaan::MulaSemula)
        tambah(Tetapan.id_saya, Senarai[Tetapan.id_saya]);
    for (int i = 0; i < MaksPemain; i++)
        if (Senarai[i].ada && i != Tetapan.id_saya)
            tambah(i, Senarai[i]);
    return j + "]}";
}

void ui_bilangan(bool paksa)
{
    const int n = bilangan_pemain();
    if (!paksa && n == BilanganDihantar)
        return;
    BilanganDihantar = n;
    mc_ui_hantar("count", std::to_string(n).c_str());
}

void tukar(Keadaan baru, const char *sebab)
{
    if (baru == Kini)
        return;
    mc_samp_log("rangkaian: %s -> %s%s%s", nama_keadaan(Kini), nama_keadaan(baru), sebab ? ": " : "", sebab ? sebab : "");
    const bool tadi = Kini == Keadaan::Tersambung;
    const bool sekarang = baru == Keadaan::Tersambung;
    Kini = baru;
    if (tadi == sekarang)
        return;
    // pulau mcui: putus (0) / server mula semula (2) / disambung semula (1), hanya selepas pernah bersambung
    if (tadi)
        mc_ui_hantar("net", baru == Keadaan::MulaSemula ? "2" : "0");
    else if (PernahSambung)
        mc_ui_hantar("net", "1");
    if (sekarang)
    {
        PernahSambung = true;
        NotisTerakhir.clear();  // mcui padam notis sambungan bila bersambung; notis sama nanti mesti dihantar semula
    }
    mc_ui_hantar("conn", sekarang ? "1" : "0");
    if (sekarang)
    {
        ui_bilangan(true);
        pemain_saya_tersambung();  // S2: pilih kelas (client lama HandleClassSelection selepas InitGame)
    }
    else
        pemain_saya_putus();  // S2: skrin muat semula, keadaan pemain sendiri direset
}

void kosongkan_pemain()
{
    for (Pemain &p : Senarai)
        p = Pemain();
}

// ---------------------------------------------------------------- paket

uint8_t id_paket(const Packet *p)
{
    if (!p || !p->data || p->length == 0)
        return 255;
    if (p->data[0] == ID_TIMESTAMP)
        return p->length > 1 + sizeof(RakNetTime) ? p->data[1 + sizeof(RakNetTime)] : 255;
    return p->data[0];
}

void paket_auth_key(Packet *p)
{
    if (Kini != Keadaan::Menyambung && Kini != Keadaan::TungguJoin && Kini != Keadaan::TungguSambung)
        return;
    RakNet::BitStream bs(p->data, p->length, false);
    uint8_t panjang = 0;
    char cabaran[260] = {0}, kunci[300] = {0};
    bs.IgnoreBits(8);
    bs.Read(panjang);
    bs.Read(cabaran, panjang);
    cabaran[panjang] = 0;
    gen_auth_key(kunci, cabaran);
    const uint8_t panjang_kunci = (uint8_t)strlen(kunci);
    RakNet::BitStream jawab;
    jawab.Write((uint8_t)ID_AUTH_KEY);
    jawab.Write(panjang_kunci);
    jawab.Write(kunci, panjang_kunci);
    Klien->Send(&jawab, SYSTEM_PRIORITY, RELIABLE, 0);
    mc_samp_log("kunci auth: cabaran %s, jawapan dihantar (%u aksara)", cabaran, panjang_kunci);
}

void paket_bersambung(Packet *p)
{
    RakNet::BitStream bs(p->data, p->length, false);
    uint16_t slot = 0;
    uint32_t cabaran = 0;
    bs.IgnoreBits(8);   // ID paket
    bs.IgnoreBits(32);  // alamat
    bs.IgnoreBits(16);  // port
    bs.Read(slot);
    bs.Read(cabaran);
    cabaran ^= (uint32_t)VersiNetgame;
    tukar(Keadaan::TungguJoin, nullptr);
    status_kad("masuk ke server...");
    notis("spin", "Joining the game\u2026");

    const uint8_t panjang_nama = (uint8_t)strlen(NamaSaya);
    const uint8_t panjang_auth = (uint8_t)strlen(AuthBs);
    const uint8_t panjang_versi = (uint8_t)Server.versi.size();
    RakNet::BitStream bsj;
    bsj.Write(VersiNetgame);
    bsj.Write(ModKlien);
    bsj.Write(panjang_nama);
    bsj.Write(NamaSaya, panjang_nama);
    bsj.Write(cabaran);
    bsj.Write(panjang_auth);
    bsj.Write(AuthBs, panjang_auth);
    bsj.Write(panjang_versi);
    bsj.Write(Server.versi.c_str(), panjang_versi);
    Klien->RPC(&RPC_ClientJoin, &bsj, HIGH_PRIORITY, RELIABLE, 0, false, UNASSIGNED_NETWORK_ID, nullptr);
    mc_samp_log("RakNet bersambung (slot %u): ClientJoin dihantar (netgame %d, client \"%s\", nama \"%s\")",
                (unsigned)slot, (int)VersiNetgame, Server.versi.c_str(), NamaSaya);
}

void putus(Keadaan baru, const char *sebab, const char *kad, unsigned tunggu_ms)
{
    if (Klien)
        Klien->Disconnect(tunggu_ms);
    kosongkan_pemain();
    status_kad(kad);
    tukar(baru, sebab);
    MasaSambung = ms_sekarang();
}

void terima_paket()
{
    while (Packet *p = Klien->Receive())
    {
        const uint8_t id = id_paket(p);
        switch (id)
        {
        case ID_AUTH_KEY:
            paket_auth_key(p);
            break;
        case ID_CONNECTION_REQUEST_ACCEPTED:
            paket_bersambung(p);
            break;
        case ID_CONNECTION_ATTEMPT_FAILED:
            status_kad("server tak jawab, cuba lagi...");
            tukar(Keadaan::TungguSambung, "server tak jawab");
            notis("err", "Server offline");  // cubaan sambung diteruskan senyap; notis kekal sampai server jawab
            break;
        case ID_NO_FREE_INCOMING_CONNECTIONS:
            status_kad("server penuh, cuba lagi...");
            tukar(Keadaan::TungguSambung, "server penuh");
            notis("err", "Server full");
            break;
        case ID_DISCONNECTION_NOTIFICATION:
            putus(Keadaan::Diputus, "server tutup sambungan (kick, ban atau server tutup)", "server tutup sambungan", 0);
            notis("err", "Disconnected by server");
            break;
        case ID_CONNECTION_LOST:
            putus(Keadaan::TungguSambung, "sambungan terputus, sambung semula", "sambungan terputus, sambung semula...", 0);
            notis("spin", "Reconnecting\u2026");
            break;
        case ID_CONNECTION_BANNED:
            putus(Keadaan::Ditolak, "diharamkan dari server (ban)", "diharamkan dari server", 0);
            notis("err", "You are banned from this server");
            break;
        case ID_INVALID_PASSWORD:
            putus(Keadaan::Ditolak, "kata laluan server salah", "kata laluan server salah", 0);
            notis("err", "Wrong server password");
            break;
        case ID_FAILED_INITIALIZE_ENCRIPTION:
            mc_samp_log("RakNet: gagal mula penyulitan");
            break;
        default:
            // paket sync (pemain, kenderaan, ...) untuk fasa S3+; dikira sahaja
            if (++BilPaketLain <= 3)
                mc_samp_log("paket %u belum diurus (fasa seterusnya)", (unsigned)id);
            break;
        }
        Klien->DeallocatePacket(p);
    }
}

// ---------------------------------------------------------------- RPC server -> client

void rpc_init_game(RPCParameters *r)
{
    BACA_RPC(r);
    TetapanServer t;
    bs.ReadCompressed(t.zon_nama);
    bs.ReadCompressed(t.jalan_cj);
    bs.ReadCompressed(t.senjata_dalam_interior);
    bs.ReadCompressed(t.had_radius_chat);
    bs.Read(t.radius_chat);
    bs.ReadCompressed(t.bonus_stunt);
    bs.Read(t.jarak_nametag);
    bs.ReadCompressed(t.matikan_pintu_interior);
    bs.ReadCompressed(t.nametag_los);
    bs.ReadCompressed(t.enjin_lampu_manual);
    bs.Read(t.spawn_ada);
    bs.Read(t.id_saya);
    bs.ReadCompressed(t.tunjuk_nametag);
    bs.Read(t.penanda_pemain);
    bs.Read(t.jam);
    bs.Read(t.cuaca);
    bs.Read(t.graviti);
    bs.ReadCompressed(t.mod_lan);
    bs.Read(t.duit_mati);
    bs.ReadCompressed(t.instagib);
    bs.Read(t.kadar_kaki);
    bs.Read(t.kadar_kenderaan);
    bs.Read(t.kadar_tembak);
    bs.Read(t.gandaan_hantar);
    bs.Read(t.pampasan_lag);
    uint8_t panjang = 0;
    bs.Read(panjang);
    bs.Read(t.nama_server, panjang);
    t.nama_server[panjang] = 0;
    bs.Read((char *)t.model_kenderaan, sizeof(t.model_kenderaan));
    const bool cukup = bs.Read(t.tembak_kenderaan_kawan);
    if (t.id_saya >= MaksPemain)
    {
        mc_samp_log("InitGame: id pemain %u tak sah, diabaikan", (unsigned)t.id_saya);
        return;
    }

    Tetapan = t;
    VersiTetapan++;
    JamDunia = t.jam;
    MinitDunia = 0;
    TahanMasa = true;
    Pemain &saya = Senarai[t.id_saya];
    saya.ada = true;
    saya.npc = false;
    snprintf(saya.nama, sizeof(saya.nama), "%s", NamaSaya);

    char nama[160];
    ascii_gta(t.nama_server, nama, sizeof(nama));
    mc_samp_log("InitGame%s: server \"%s\", id saya %u, jam %u, cuaca %u, graviti %.4f, spawn %d, nametag %d (%.0f m, "
                "LOS %d), penanda %d, zon %d, jalan CJ %d, stunt %d, interior %d, enjin manual %d, kadar sync %d/%d/%d "
                "x%d, lag %d, LAN %d",
                cukup ? "" : " (PENDEK)", nama, (unsigned)t.id_saya, (unsigned)t.jam, (unsigned)t.cuaca, t.graviti,
                (int)t.spawn_ada, t.tunjuk_nametag, t.jarak_nametag, t.nametag_los, (int)t.penanda_pemain, t.zon_nama,
                t.jalan_cj, t.bonus_stunt, t.matikan_pintu_interior, t.enjin_lampu_manual, (int)t.kadar_kaki,
                (int)t.kadar_kenderaan, (int)t.kadar_tembak, (int)t.gandaan_hantar, (int)t.pampasan_lag, t.mod_lan);
    status_kad(nullptr);
    if (!PernahSambung)
        notis("ok", "Connected", t.nama_server);
    tukar(Keadaan::Tersambung, nullptr);
}

void rpc_connection_rejected(RPCParameters *r)
{
    BACA_RPC(r);
    uint8_t sebab = 0;
    bs.Read(sebab);
    static const char *const Sebab[] = {
        "sebab tak diketahui",
        "versi client salah",
        "nama tak diterima (3-20 aksara: a-z A-Z 0-9 _ [ ] . $ = @ ( ))",
        "mod client salah",
        "tiada slot pemain kosong",
    };
    static const char *const SebabNotis[] = {
        "Connection rejected", "Wrong client version", "Name not accepted", "Wrong client mod", "Server full",
    };
    const char *teks = Sebab[sebab < 5 ? sebab : 0];
    char log[160];
    snprintf(log, sizeof(log), "ConnectionRejected %u: %s", (unsigned)sebab, teks);
    putus(Keadaan::Ditolak, log, teks, 300);
    notis("err", SebabNotis[sebab < 5 ? sebab : 0]);
}

void rpc_server_join(RPCParameters *r)
{
    BACA_RPC(r);
    uint16_t id = 0;
    uint32_t warna = 0;
    uint8_t npc = 0, panjang = 0;
    char nama[256] = {0};
    bs.Read(id);
    bs.Read(warna);
    bs.Read(npc);
    bs.Read(panjang);
    bs.Read(nama, panjang);
    nama[panjang] = 0;
    if (id >= MaksPemain || panjang > MaksNamaPemain)
    {
        mc_samp_log("ServerJoin tak sah: id %u, nama %u aksara", (unsigned)id, (unsigned)panjang);
        return;
    }
    Pemain &p = Senarai[id];
    p = Pemain();
    p.ada = true;
    p.npc = npc != 0;
    p.warna = warna;
    snprintf(p.nama, sizeof(p.nama), "%s", nama);
    if (++BilJoin <= 50)
    {
        char a[32];
        ascii_gta(nama, a, sizeof(a));
        mc_samp_log("ServerJoin: %s (id %u)%s, warna %08X", a, (unsigned)id, p.npc ? " NPC" : "", (unsigned)warna);
    }
    ui_bilangan(false);
}

void rpc_server_quit(RPCParameters *r)
{
    BACA_RPC(r);
    uint16_t id = 0;
    uint8_t sebab = 0;
    bs.Read(id);
    bs.Read(sebab);
    if (id >= MaksPemain)
        return;
    if (++BilQuit <= 50)
    {
        static const char *const Sebab[] = {"masa tamat / crash", "keluar", "kick / ban"};
        char a[32];
        ascii_gta(Senarai[id].nama, a, sizeof(a));
        mc_samp_log("ServerQuit: %s (id %u), %s", a, (unsigned)id, sebab < 3 ? Sebab[sebab] : "sebab lain");
    }
    Senarai[id] = Pemain();
    ui_bilangan(false);
}

void rpc_game_mode_restart(RPCParameters *r)
{
    (void)r;
    // client lama ShutdownForGameModeRestart: sambungan kekal, server hantar InitGame baru selepas gamemode dimuat
    JamDunia = 12;
    MinitDunia = 0;
    TahanMasa = true;
    tukar(Keadaan::MulaSemula, "GameModeRestart (gmx), tunggu InitGame baru");
    notis("spin", "Server restarting\u2026");
}

void rpc_timer_update(RPCParameters *r)
{
    BACA_RPC(r);
    uint32_t masa = 0;
    bs.Read(masa);
    if (++BilTimer <= 3)
        mc_samp_log("TimerUpdate: masa server %u ms (client lama abaikan juga)", (unsigned)masa);
}

void rpc_world_time(RPCParameters *r)
{
    BACA_RPC(r);
    uint8_t jam = 0;
    bs.Read(jam);
    JamDunia = (uint8_t)(jam % 24);
    MinitDunia = 0;
    if (++BilMasa <= 20)
        mc_samp_log("WorldTime: jam dunia %u", (unsigned)jam);
}

void rpc_client_check(RPCParameters *r)
{
    if (r->numberOfBitsOfData < 72)  // 9 bait: u8 jenis, u32 alamat, u16 offset, u16 bilangan
        return;
    BACA_RPC(r);
    uint8_t jenis = 0;
    uint32_t alamat = 0;
    uint16_t offset = 0, bilangan = 0;
    bs.Read(jenis);
    bs.Read(alamat);
    bs.Read(offset);
    bs.Read(bilangan);
    // jawapan neutral 0, sama client lama + adapter PC: semakan memori gta_sa.exe tiada makna di GTA mudah alih
    RakNet::BitStream jawab;
    jawab.Write(jenis);
    jawab.Write(alamat);
    jawab.Write((uint8_t)0);
    Klien->RPC(&RpcClientCheck, &jawab, HIGH_PRIORITY, RELIABLE, 0, false, UNASSIGNED_NETWORK_ID, nullptr);
    if (++BilCek <= 20)
        mc_samp_log("ClientCheck: jenis 0x%02X alamat 0x%08X offset %u bilangan %u, jawapan 0 dihantar",
                    (unsigned)jenis, (unsigned)alamat, (unsigned)offset, (unsigned)bilangan);
}

void rpc_scores_pings(RPCParameters *r)
{
    BACA_RPC(r);
    const unsigned entri = (r->numberOfBitsOfData / 8) / 10;  // u16 id, i32 skor, i32 ping
    unsigned dikemas = 0;
    for (unsigned i = 0; i < entri; i++)
    {
        uint16_t id = 0;
        int32_t skor = 0, ping = 0;
        bs.Read(id);
        bs.Read(skor);
        bs.Read(ping);
        if (id >= MaksPemain)
            continue;
        Senarai[id].skor = skor;
        Senarai[id].ping = ping;
        dikemas++;
    }
    if (++BilSkor <= 3 || BilSkor % 50 == 0)
        mc_samp_log("skor & ping: %u pemain (id saya %u: skor %d, ping %d)", dikemas, (unsigned)Tetapan.id_saya,
                    (int)Senarai[Tetapan.id_saya].skor, (int)Senarai[Tetapan.id_saya].ping);
}

void daftar_rpc()
{
    Klien->RegisterAsRemoteProcedureCall(&RPC_InitGame, rpc_init_game);
    Klien->RegisterAsRemoteProcedureCall(&RPC_ConnectionRejected, rpc_connection_rejected);
    Klien->RegisterAsRemoteProcedureCall(&RPC_ServerJoin, rpc_server_join);
    Klien->RegisterAsRemoteProcedureCall(&RPC_ServerQuit, rpc_server_quit);
    Klien->RegisterAsRemoteProcedureCall(&RPC_GameModeRestart, rpc_game_mode_restart);
    Klien->RegisterAsRemoteProcedureCall(&RPC_TimerUpdate, rpc_timer_update);
    Klien->RegisterAsRemoteProcedureCall(&RPC_WorldTime, rpc_world_time);
    Klien->RegisterAsRemoteProcedureCall(&RpcClientCheck, rpc_client_check);
    Klien->RegisterAsRemoteProcedureCall(&RPC_UpdateScoresPingsIPs, rpc_scores_pings);
    daftar_rpc_pemain(Klien);  // S2 (pemain_saya.cpp)
}

void cuba_sambung(uint32_t sekarang)
{
    if (sekarang - MasaSambung < SelaSambung)
        return;
    MasaSambung = sekarang;
    std::string ip;
    bool gagal;
    {
        std::lock_guard<std::mutex> k(KunciIp);
        ip = IpServer;
        gagal = DnsGagal;
    }
    if (ip.empty())
    {
        if (gagal)
        {
            status_kad("tak jumpa alamat server (semak internet)");
            notis("err", "Server address not found: check internet");
        }
        return;
    }
    BilCubaan++;
    if (BilCubaan <= 5 || BilCubaan % 30 == 0)
        mc_samp_log("sambung ke %s:%d (%s), cubaan %u", Server.host.c_str(), Server.port, ip.c_str(), BilCubaan);
    // threadSleepTimer 2 ms: thread rangkaian RakNet, macam client lama
    if (Klien->Connect(ip.c_str(), (unsigned short)Server.port, 0, 0, 2))
        tukar(Keadaan::Menyambung, nullptr);
    else
    {
        status_kad("gagal buka sambungan, cuba lagi...");
        notis("err", "Connection failed, retrying\u2026");
    }
}
}  // namespace

namespace mcsamp
{
RakClientInterface *klien()
{
    return Klien;
}

bool hantar_rpc(int *id, RakNet::BitStream &bs, PacketReliability kebolehpercayaan)
{
    if (!Klien)
        return false;
    return Klien->RPC(id, &bs, HIGH_PRIORITY, kebolehpercayaan, 0, false, UNASSIGNED_NETWORK_ID, nullptr);
}

// RakClient + RPC, sekali. false kalau tak boleh.
static bool cipta_klien(int port, const char *kata_laluan, const char *versi)
{
    if (Klien || !mc_samp_aktif())
        return false;
    Server.port = port;
    Server.kata_laluan = kata_laluan ? kata_laluan : "";
    if (versi && versi[0])
        Server.versi = versi;
    snprintf(NamaSaya, sizeof(NamaSaya), "%s", nama_pemain());
    if (port <= 0 || port > 65535)
    {
        mc_samp_log("rangkaian: port %d tak sah, tak sambung", port);
        return false;
    }
    Klien = RakNetworkFactory::GetRakClientInterface();
    if (!Klien)
    {
        mc_samp_log("rangkaian: RakClient tak dapat dicipta");
        return false;
    }
    daftar_rpc();
    Klien->SetPassword(Server.kata_laluan.c_str());
    return true;
}

void server_sedia(const char *host, int port, const char *kata_laluan, const char *versi)
{
    if (!host || !host[0])
    {
        mc_samp_log("rangkaian: tiada host server, tak sambung");
        return;
    }
    if (!cipta_klien(port, kata_laluan, versi))
        return;
    Server.host = host;
    mc_samp_log("rangkaian: server %s:%d, client %s, nama \"%s\"%s", Server.host.c_str(), port, Server.versi.c_str(),
                NamaSaya, Server.kata_laluan.empty() ? "" : ", ada kata laluan");
    mula_dns();
    MasaSambung = ms_sekarang() - SelaSambung;
    Kini = Keadaan::TungguSambung;
    notis("spin", "Connecting to server\u2026");
}

void server_lan(int port, const char *versi)
{
    if (!cipta_klien(port, "", versi))
        return;
    if (!cari_lan_mula(port))
    {
        char st[200];
        cari_lan_status(st, sizeof(st));
        mc_samp_log("rangkaian: cari server WiFi tak boleh: %s", st);
        notis("err", "Server search failed");
        return;
    }
    mc_samp_log("rangkaian: cari server SA-MP dalam WiFi yang sama (port %d), client %s, nama \"%s\"", port,
                Server.versi.c_str(), NamaSaya);
    Kini = Keadaan::CariLan;
    notis("spin", "Searching for server\u2026");
    MasaStatusLan = ms_sekarang();
}

void rangkaian_proses()
{
    if (!Klien)
        return;
    const uint32_t sekarang = ms_sekarang();
    if (sekarang - MasaTerima >= SelaTerima)
    {
        MasaTerima = sekarang;
        terima_paket();
    }
    if (Kini == Keadaan::CariLan)
    {
        ServerLan s;
        if (cari_lan_hasil(s))
        {
            char nama[128], mod[64];
            ascii_gta(s.nama, nama, sizeof(nama));
            ascii_gta(s.mod, mod, sizeof(mod));
            mc_samp_log("jumpa server WiFi: \"%s\" di %s:%d (%d/%d pemain, gamemode \"%s\"%s)", nama, s.ip, s.port,
                        s.pemain, s.maks, mod, s.kata_laluan ? ", ADA kata laluan" : "");
            Server.host = s.ip;
            Server.port = s.port;
            {
                std::lock_guard<std::mutex> k(KunciIp);
                IpServer = s.ip;
                DnsGagal = false;
            }
            MasaSambung = sekarang - SelaSambung;
            tukar(Keadaan::TungguSambung, "server WiFi dijumpai");
            status_kad(nullptr);
            notis("spin", "Connecting to server\u2026");
        }
        else if (sekarang - MasaStatusLan >= 3000)
        {
            MasaStatusLan = sekarang;
            char st[200];
            cari_lan_status(st, sizeof(st), true);
            status_kad(st);
            switch (cari_lan_keadaan())
            {
            case KeadaanLan::TiadaWifi:
                notis("err", "No WiFi: join the same WiFi as the laptop");
                break;
            case KeadaanLan::TiadaIzin:
                notis("warn", "Allow Local Network: Settings > MalayCity");
                break;
            case KeadaanLan::Gagal:
                notis("err", "Server search failed");
                break;
            default:
                notis("spin", "Searching for server\u2026");
                break;
            }
        }
    }
    if (Kini == Keadaan::TungguSambung)
        cuba_sambung(sekarang);
    if (Kini != Keadaan::Tersambung)
        return;
    if (sekarang - MasaBilangan >= SelaBilangan)
    {
        MasaBilangan = sekarang;
        ui_bilangan(false);
    }
    if (PapanSkor && sekarang - MasaPapanSkor >= SelaPapanSkor)
    {
        MasaPapanSkor = sekarang;
        if (sekarang - MasaMintaSkor >= SelaMintaSkor)
        {
            MasaMintaSkor = sekarang;
            RakNet::BitStream kosong;
            Klien->RPC(&RPC_UpdateScoresPingsIPs, &kosong, HIGH_PRIORITY, RELIABLE, 0, false, UNASSIGNED_NETWORK_ID,
                       nullptr);
        }
        mc_ui_hantar("players", json_pemain().c_str());
    }
}

void rangkaian_tutup()
{
    if (!Klien || Kini == Keadaan::Tiada)
        return;
    mc_samp_log("rangkaian: tutup sambungan");
    putus(Keadaan::Diputus, "ditutup client", "sambungan ditutup", 300);
}

Keadaan keadaan()
{
    return Kini;
}

const char *nama_keadaan(Keadaan k)
{
    switch (k)
    {
    case Keadaan::Tiada:
        return "tiada server";
    case Keadaan::CariLan:
        return "cari server WiFi";
    case Keadaan::TungguSambung:
        return "tunggu sambung";
    case Keadaan::Menyambung:
        return "menyambung";
    case Keadaan::TungguJoin:
        return "tunggu InitGame";
    case Keadaan::Tersambung:
        return "tersambung";
    case Keadaan::MulaSemula:
        return "server mula semula (gmx)";
    case Keadaan::Ditolak:
        return "ditolak";
    case Keadaan::Diputus:
        return "diputus server";
    }
    return "?";
}

const TetapanServer &tetapan()
{
    return Tetapan;
}

uint32_t versi_tetapan()
{
    return VersiTetapan;
}

uint8_t jam_dunia()
{
    return JamDunia;
}

uint8_t minit_dunia()
{
    return MinitDunia;
}

bool tahan_masa()
{
    return TahanMasa;
}

const Pemain &pemain(int id)
{
    static const Pemain Kosong;
    return id >= 0 && id < MaksPemain ? Senarai[id] : Kosong;
}

int bilangan_pemain()
{
    int n = 0;
    for (const Pemain &p : Senarai)
        n += p.ada ? 1 : 0;
    return n;
}

void teks_status(char *keluar, unsigned saiz)
{
    if (!keluar || !saiz)
        return;
    if (Kini == Keadaan::Tiada)
    {
        snprintf(keluar, saiz, "tiada server");
        return;
    }
    char hos[96], nama[96];
    ascii_gta(Server.host.c_str(), hos, sizeof(hos));
    ascii_gta(Tetapan.nama_server, nama, sizeof(nama));
    if (Kini == Keadaan::Tersambung)
    {
        const char *p = pemain_saya_status();
        snprintf(keluar, saiz, "tersambung: %s (id %u, %d pemain)%s%s", nama, (unsigned)Tetapan.id_saya, bilangan_pemain(),
                 p[0] ? ", " : "", p);
    }
    else if (Kini == Keadaan::CariLan)
        snprintf(keluar, saiz, "cari server dalam WiFi, port %d", Server.port);
    else if (StatusKad.empty())
        snprintf(keluar, saiz, "%s %s:%d", nama_keadaan(Kini), hos, Server.port);
    else
    {
        char status[96];
        ascii_gta(StatusKad.c_str(), status, sizeof(status));
        snprintf(keluar, saiz, "%s %s:%d - %s", nama_keadaan(Kini), hos, Server.port, status);
    }
}

void ui_keadaan()
{
    if (!Klien)
    {
        // tiada server (S0 / SA-MP tanpa server): notis sahaja
        mc_ui_hantar("conn", "0");
        notis("warn", "No server set");
        mc_ui_hantar("cst", NotisTerakhir.c_str());
        return;
    }
    mc_ui_hantar("conn", Kini == Keadaan::Tersambung ? "1" : "0");
    if (Kini == Keadaan::Tersambung)
        ui_bilangan(true);
    else if (!NotisTerakhir.empty())
        mc_ui_hantar("cst", NotisTerakhir.c_str());  // mcui baru sedia: hantar semula notis sambungan semasa
    pemain_saya_ui_semula();  // skrin pilih kelas (S2)
}

void papan_skor(bool buka)
{
    PapanSkor = buka;
    if (buka)
    {
        MasaPapanSkor = ms_sekarang() - SelaPapanSkor;  // hantar terus frame ni
        MasaMintaSkor = MasaPapanSkor - SelaMintaSkor;
    }
}
}  // namespace mcsamp

extern "C" void mc_samp_server(const char *host, int port, const char *kata_laluan, const char *versi)
{
    mcsamp::server_sedia(host, port, kata_laluan, versi);
}

extern "C" void mc_samp_server_lan(int port, const char *versi)
{
    mcsamp::server_lan(port, versi);
}
