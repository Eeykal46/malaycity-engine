// C++, source/samp/core/network.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Rangkaian SA-MP 0.3.7, fasa S1 (docs/SAMP_FASA.md): sambung, jabat tangan, ClientJoin, InitGame, pemain masuk/
// keluar, gmx, masa dunia, ClientCheck, skor & ping. Ditulis semula dari client Android lama (net/netgame.cpp,
// net/netrpc.cpp: protokol yang sama dengan server MALAYCITY), tanpa kod GTA dan tanpa hook. RakNet edisi RakSAMP
// (source/samp/vendor/raknet) buat jabat tangan + penyulitan SA-MP; di sini paket dan RPC sahaja. Pemain sendiri (S2:
// pilih kelas, spawn, RPC skrip pemain sendiri): local_player.cpp.
#include "crash_trace.h"
#include "network.h"

#include "actors.h"
#include "audio_stream.h"
#include "lan_search.h"
#include "local_player.h"
#include "network_internal.h"
#include "remote_players.h"
#include "chat.h"
#include "chat_log.h"
#include "player_state.h"
#include "passenger_button.h"
#include "vehicle_mods.h"
#include "vehicle_state.h"
#include "vehicle_sync.h"
#include "vehicles.h"
#include "combat.h"
#include "dialogs.h"
#include "extension.h"
#include "kill_feed.h"
#include "weapons.h"
#include "world.h"
#include "textdraws.h"
#include "buildings.h"
#include "camera.h"
#include "camera_target.h"
#include "gang_zones.h"
#include "labels.h"
#include "map_markers.h"
#include "menus.h"
#include "object_edit.h"
#include "objects.h"
#include "pickups.h"
#include "player_objects.h"
#include "keys.h"
#include "sounds.h"
#include "special_action.h"
#include "spectate.h"
#include "samp_core.h"
#include "sync_report.h"
#include "text.h"
#include "voice.h"
#include "world_bounds.h"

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

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

void gen_auth_key(char *buf, char *auth_in);  // source/samp/vendor/raknet/SAMP/samp_auth.cpp

namespace
{
using namespace mcsamp;

constexpr int32_t NetgameVersion = 4057;  // SA-MP 0.3.7
constexpr uint8_t ClientMode = 1;
// gpci (serial client) dalam ClientJoin: sama tepat dengan client Android lama MALAYCITY (net/netgame.cpp AUTH_BS),
// supaya server kenal client mudah alih yang sama.
constexpr const char *AuthBs = "E02262CF28BC542486C558D4BE9EFB716592AFAF8B";
constexpr uint32_t ConnectInterval = 1000;    // ms antara cubaan sambung (client lama)
constexpr uint32_t ScoreRequestInterval = 3000;  // RPC 155 paling kerap (client lama UpdatePlayerScoresAndPings)
constexpr uint32_t ScoreboardInterval = 1000;  // senarai pemain ke mcui bila papan skor terbuka (client lama PushPlayers)
constexpr uint32_t CountInterval = 2000;   // bilangan pemain ke pulau mcui (client lama)

// App ditinggalkan (latar, telefon dikunci): thread ditidurkan sistem, RakNet tak menjawab, server buang kita lepas ~10 s.
// Sambungan yang server dah lupa tak boleh terus dipakai: satu datagram melebihi 512 bait dari alamat yang dia tak kenal =
// alamat kita ditolak 10 s ("You are banned from this server"). Jadi lepas jeda semua yang hendak dihantar ditahan sampai
// server terbukti masih menjawab; kalau tidak, sambung semula terus.
constexpr uint32_t AwayMs = 5000;         // tiada frame selama ni: app mungkin ditidurkan
constexpr uint32_t BacklogMs = 300;       // mesej sebelum ni mungkin baki soket dari sebelum app ditidurkan
constexpr uint32_t ProbePingMs = 400;
constexpr uint32_t ProbeLimitMs = 2500, ProbeLimitShortMs = 5000;  // jeda pendek: server mungkin masih simpan tempat kita
constexpr uint32_t ShortAwayMs = 30000;
constexpr uint32_t OddDataWaitMs = 10000;  // semakan kerana data pelik (paket 38) paling kerap sekali selama ni
constexpr uint32_t BanWaitMs = 11000;     // ban sementara RakNet 10 s
constexpr unsigned BanRetryLimit = 2;     // lepas tu ban sebenar
constexpr size_t HeldLimit = 256;

int RpcClientCheck = 103;  // RPC 103 dua arah (open.mp ClientCheck); SAMPRPC.h tiada nama untuk ID ni

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

struct
{
    std::string host;
    int port = 0;
    std::string password;
    std::string version = "0.3.7";
} Server;

// Alamat IPv4 dari DNS (thread latar, supaya thread game tak tersekat): host boleh nama domain (manifest launcher).
std::mutex IpLock;
std::string IpServer;
bool DnsFailed = false;

RakClientInterface *Client = nullptr;
State Current = State::None;
bool EverConnected = false;
uint32_t ConnectTime, ScoreRequestTime, ScoreboardTime, CountTime, LanStatusTime;
uint32_t ConnectWait = ConnectInterval;  // cubaan seterusnya selepas ni (ban sementara: BanWaitMs)
unsigned AttemptCount;
unsigned BanRetries;  // berturut-turut "banned" tanpa pernah bersambung
uint32_t FrameTime;   // frame terakhir, jam steady dan jam dinding (jam steady Android berhenti masa telefon tidur)
int64_t FrameWall;

struct Held  // RPC / paket RELIABLE yang ditahan semasa semakan
{
    int *rpc;  // null = paket
    RakNet::BitStream data;
    PacketReliability reliability;
    char channel;
};

struct
{
    bool on = false, counted = false;
    uint32_t since = 0, pinged = 0, away = 0, odd_time = 0;
    unsigned messages = 0;  // mesej sah dari server masa kiraan mula
    std::vector<std::unique_ptr<Held>> held;
} Probe;
std::string StatusCard;  // teks status ringkas (English) untuk garis debug atas skrin, bukan notis
std::string LastNotice;  // JSON notis sambungan mcui terakhir ("cst"), dihantar semula bila mcui sedia

ServerSettings Settings;
uint32_t SettingsVersion;

Player Players[MaxPlayers];
char MyName[MaxPlayerName + 1];
bool ScoreboardOpen;
int CountSent = -1;

// RPC 60: jam server (ms) + masa ia sampai
bool HasServerClock;
uint32_t ServerClock, ServerClockAt;

// had log supaya log telefon tak penuh (setiap peristiwa dikira, log N kali pertama)
unsigned JoinCount, QuitCount, TimerCount, ScoreCount, CheckCount, OtherPacketCount;

bool resolved_ip(const std::string &host, std::string &ip)
{
    in_addr a;
    if (inet_pton(AF_INET, host.c_str(), &a) == 1)
    {
        ip = host;
        return true;
    }
    addrinfo hint;
    memset(&hint, 0, sizeof(hint));
    hint.ai_family = AF_INET;
    hint.ai_socktype = SOCK_DGRAM;
    addrinfo *result = nullptr;
    if (getaddrinfo(host.c_str(), nullptr, &hint, &result) != 0 || !result)
        return false;
    char buf[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, &((sockaddr_in *)result->ai_addr)->sin_addr, buf, sizeof(buf));
    freeaddrinfo(result);
    ip = buf;
    return !ip.empty();
}

void start_dns()
{
    std::thread([host = Server.host] {
        for (int attempts = 0; attempts < 200; attempts++)
        {
            std::string ip;
            if (resolved_ip(host, ip))
            {
                std::lock_guard<std::mutex> k(IpLock);
                IpServer = ip;
                DnsFailed = false;
                return;
            }
            {
                std::lock_guard<std::mutex> k(IpLock);
                DnsFailed = true;
            }
            std::this_thread::sleep_for(std::chrono::seconds(3));
        }
    }).detach();
}

// ---------------------------------------------------------------- UI mcui

// Notis sambungan mcui (pulau gaya launcher, semua English; arahan user 10 Dis 2026: notis lain, chat lain).
// jenis: spin (sedang berjalan), ok (berjaya: notis sekejap), warn (user perlu buat sesuatu), err (gagal).
// teks = literal kita sendiri (ASCII/UTF-8, tiada " atau \); tambahan = teks dari server (CP1252, contoh nama server).
void notice(const char *kind, const char *text, const char *extra = nullptr)
{
    std::string j = std::string("{\"k\":\"") + kind + "\",\"t\":\"" + text + "\"";
    if (extra && extra[0])
        j += ",\"s\":" + json_cp1252(extra);
    j += '}';
    if (j == LastNotice)
        return;
    LastNotice = j;
    mc_ui_send("cst", j.c_str());
}

// Status ringkas (English) untuk garis debug atas skrin (status_text). Bukan notis: notis guna notice().
void status_card(const char *text)
{
    StatusCard = text ? text : "";
}

std::string players_json()
{
    std::string j = "{\"srv\":" + json_cp1252(Settings.server_name) + ",\"me\":" + std::to_string(Settings.my_id) +
                    ",\"p\":[";
    bool first = true;
    auto add = [&](int id, const Player &p) {
        char color[8];
        snprintf(color, sizeof(color), "%06X", (unsigned)(player_color(id) >> 8));
        if (!first)
            j += ',';
        first = false;
        j += "[" + std::to_string(id) + "," + json_cp1252(p.name) + ",\"" + color + "\"," + std::to_string(p.score) +
             "," + std::to_string(p.ping) + "," + (p.npc ? "1" : "0") + "]";
    };
    // S10 (R5 saco/scoreboard.cpp): pemain sendiri dulu, pemain lain ikut id, NPC tak dipapar (bot server)
    if (Current == State::Connected || Current == State::Restarting)
        add(Settings.my_id, Players[Settings.my_id]);
    for (int i = 0; i < MaxPlayers; i++)
        if (Players[i].present && !Players[i].npc && i != Settings.my_id)
            add(i, Players[i]);
    return j + "]}";
}

// S10: bilangan pemain dalam senarai pemain + pulau (R5 GetPlayerCount(0) + 1: tanpa NPC, termasuk diri sendiri)
int list_count()
{
    int n = 0;
    for (const Player &p : Players)
        n += p.present && !p.npc ? 1 : 0;
    return n;
}

void ui_count(bool force)
{
    const int n = list_count();
    if (!force && n == CountSent)
        return;
    CountSent = n;
    mc_ui_send("count", std::to_string(n).c_str());
}

bool joined()  // RakNet bersambung
{
    return Current == State::WaitJoin || Current == State::Connected || Current == State::Restarting;
}

void probe_end()
{
    Probe.on = false;
    Probe.held.clear();
}

void set_state(State new_state, const char *reason)
{
    if (new_state == Current)
        return;
    mc_samp_log("network: %s -> %s%s%s", state_name(Current), state_name(new_state), reason ? ": " : "", reason ? reason : "");
    const bool was_connected = Current == State::Connected;
    const bool connected_now = new_state == State::Connected;
    Current = new_state;
    if (connected_now)
        BanRetries = 0;
    if (!joined())
    {
        probe_end();
        voice_disconnected();  // M4: aliran suara dibuang; server hantar semula selepas sambung
        extension_server_gone(false);
    }
    if (was_connected == connected_now)
        return;
    // pulau mcui: putus (0) / server mula semula (2) / disambung semula (1), hanya selepas pernah bersambung
    if (was_connected)
        mc_ui_send("net", new_state == State::Restarting ? "2" : "0");
    else if (EverConnected)
        mc_ui_send("net", "1");
    if (connected_now)
    {
        EverConnected = true;
        LastNotice.clear();  // mcui padam notis sambungan bila bersambung; notis sama nanti mesti dihantar semula
    }
    mc_ui_send("conn", connected_now ? "1" : "0");
    if (connected_now)
    {
        ui_count(true);
        local_player_connected();  // S2: pilih kelas (client lama HandleClassSelection selepas InitGame)
        player_state_connected();  // S5: graviti InitGame
        weapons_reset();           // S5c: aim + senjata dihantar semula penuh
        vehicles_connected();      // S6a: keadaan kenderaan pemain sendiri
        combat_reset();            // S9b: pasukan sendiri NO_TEAM sampai spawn / SetPlayerTeam
        kill_feed_reset();         // S9c: kiraan log RPC 55
    }
    else
    {
        spectate_reset();             // S16b: berhenti menonton sebelum ped + kenderaan dibuang
        camera_reset();               // S16a
        camera_target_reset();        // S16c
        remote_players_reset();       // S3: ped pemain lain dibuang
        vehicles_disconnected();      // S6a: kenderaan dibuang (pemain sendiri dikeluarkan dulu)
        vehicle_state_disconnected();  // S7a: params / kerosakan / mati direset
        vehicle_sync_disconnected();   // S7b: sync 209 / 210, perlanggaran kenderaan semula
        sync_report_reset();
        vehicle_mods_disconnected();   // S8a: warna server, bengkel mod
        chat_reset();                 // S4: gelembung chat dibuang (log chat mcui kekal)
        local_player_disconnected();  // S2: skrin muat semula, keadaan pemain sendiri direset
        player_state_disconnected();  // S5: graviti asal, tiada mabuk / wanted
        weapons_reset();              // S5c
        special_action_disconnected();  // S5b: special action pemain sendiri dihentikan
        keys_reset();                   // S5b: panel kekunci
        passenger_button_disconnected();  // S6c: butang penumpang
        combat_reset();                 // S9b: pasukan + kiraan peluru
        world_reset();                  // S11a: skrin lebar dimatikan, jam HUD GTA semula
        textdraws_reset();              // S11b: semua textdraw dibuang (R5 pool baru bila putus / gmx)
        objects_reset();                // S12a: semua objek dibuang (R5 ResetObjectPool bila putus / gmx)
        player_objects_reset();         // S12c: objek tulang semua pemain dibuang
        object_edit_reset();            // S13: editor + mod pilih objek ditutup
        pickups_reset();                // S14a: semua pickup dibuang (R5 ResetPickupPool)
        map_markers_reset();            // S14b + S14c: checkpoint + ikon peta dibuang
        gang_zones_reset();             // S15a: zon geng radar
        labels_reset();                 // S15b: label 3D
        world_bounds_reset();           // S15c: tiada sempadan
        sounds_reset();                 // S17a: bunyi dari server dihentikan
        audio_stream_reset();           // S17b: lagu / radio server dihentikan
        actors_reset();                 // S18a: aktor (R5 ResetActorPool bila putus / gmx)
        menus_reset();                  // S18b: menu server (R5 ResetMenuPool)
        buildings_disconnected(new_state == State::Restarting);  // S12f: gmx kekal (SA-MP), putus = dipulihkan
        dialogs_reset();                // S10: dialog terbuka dilupakan (mcui tutup sendiri bila "conn" 0)
    }
}

void clear_players()
{
    for (Player &p : Players)
        p = Player();
}

// ---------------------------------------------------------------- paket

uint8_t packet_id(const Packet *p)
{
    if (!p || !p->data || p->length == 0)
        return 255;
    if (p->data[0] == ID_TIMESTAMP)
        return p->length > 1 + sizeof(RakNetTime) ? p->data[1 + sizeof(RakNetTime)] : 255;
    return p->data[0];
}

void auth_key_packet(Packet *p)
{
    if (Current != State::Connecting && Current != State::WaitJoin && Current != State::WaitConnect)
        return;
    RakNet::BitStream bs(p->data, p->length, false);
    uint8_t length = 0;
    char challenge[260] = {0}, key[300] = {0};
    bs.IgnoreBits(8);
    bs.Read(length);
    bs.Read(challenge, length);
    challenge[length] = 0;
    gen_auth_key(key, challenge);
    const uint8_t key_length = (uint8_t)strlen(key);
    RakNet::BitStream answer;
    answer.Write((uint8_t)ID_AUTH_KEY);
    answer.Write(key_length);
    answer.Write(key, key_length);
    Client->Send(&answer, SYSTEM_PRIORITY, RELIABLE, 0);
    mc_samp_log("auth key: challenge %s, answer sent (%u chars)", challenge, key_length);
}

void on_connected_packet(Packet *p)
{
    RakNet::BitStream bs(p->data, p->length, false);
    uint16_t slot = 0;
    uint32_t challenge = 0;
    bs.IgnoreBits(8);   // ID paket
    bs.IgnoreBits(32);  // alamat
    bs.IgnoreBits(16);  // port
    bs.Read(slot);
    bs.Read(challenge);
    challenge ^= (uint32_t)NetgameVersion;
    set_state(State::WaitJoin, nullptr);
    status_card("joining server...");
    notice("spin", "Joining the game\u2026");

    const uint8_t name_length = (uint8_t)strlen(MyName);
    const uint8_t auth_length = (uint8_t)strlen(AuthBs);
    const uint8_t version_length = (uint8_t)Server.version.size();
    RakNet::BitStream bsj;
    bsj.Write(NetgameVersion);
    bsj.Write(ClientMode);
    bsj.Write(name_length);
    bsj.Write(MyName, name_length);
    bsj.Write(challenge);
    bsj.Write(auth_length);
    bsj.Write(AuthBs, auth_length);
    bsj.Write(version_length);
    bsj.Write(Server.version.c_str(), version_length);
    {
        in_addr address;
        std::lock_guard<std::mutex> k(IpLock);
        if (inet_pton(AF_INET, IpServer.c_str(), &address) == 1)
            voice_join(bsj, address.s_addr, (uint16_t)Server.port);  // M4: tanda SampVoice (server tanpa plugin abaikan)
    }
    Client->RPC(&RPC_ClientJoin, &bsj, HIGH_PRIORITY, RELIABLE, 0, false, UNASSIGNED_NETWORK_ID, nullptr);
    mc_samp_log("RakNet connected (slot %u): ClientJoin sent (netgame %d, client \"%s\", name \"%s\")",
                (unsigned)slot, (int)NetgameVersion, Server.version.c_str(), MyName);
}

void disconnect(State new_state, const char *reason, const char *card, unsigned wait_ms)
{
    if (Client)
        Client->Disconnect(wait_ms);
    clear_players();
    chat_reset();
    status_card(card);
    set_state(new_state, reason);
    ConnectTime = now_ms();
}

// Server tak menjawab lagi atau dah lupa kita: sambung semula (refused = alamat kita ditolak sementara)
void server_lost(const char *reason, bool refused)
{
    disconnect(State::WaitConnect, reason, "connection lost, reconnecting...", 100);
    ConnectWait = refused ? BanWaitMs : 0;
    notice("spin", "Reconnecting\u2026");
}

// Mesej sah dari server setakat ni (kaunter thread RakNet; datagram yang bukan mesej tak dikira). false = tiada sambungan
bool messages_received(unsigned &n)
{
    const RakNetStatisticsStruct *s = Client->GetStatistics();
    if (s)
        n = s->messagesReceived;
    return s != nullptr;
}

void probe_start(uint32_t now, uint32_t away)
{
    if (Probe.on)
        return;
    Probe.on = true;
    Probe.counted = false;
    Probe.since = Probe.pinged = now;
    Probe.away = away;
}

void probe_process(uint32_t now)
{
    if (!Probe.on || now - Probe.since < BacklogMs)
        return;
    unsigned n = 0;
    const bool known = messages_received(n);
    if (!Probe.counted)
    {
        Probe.counted = true;
        Probe.messages = n;
        Probe.pinged = now;
        Client->PingServer();
        return;
    }
    if (known && n != Probe.messages)
    {
        std::vector<std::unique_ptr<Held>> held;
        held.swap(Probe.held);
        Probe.on = false;
        if (Probe.away)
            mc_samp_log("network: still connected after %.1f s away (checked in %u ms, %u held messages sent)", Probe.away / 1000.0f,
                        (unsigned)(now - Probe.since), (unsigned)held.size());
        for (const auto &h : held)
        {
            if (h->rpc)
                Client->RPC(h->rpc, &h->data, HIGH_PRIORITY, h->reliability, h->channel, false, UNASSIGNED_NETWORK_ID, nullptr);
            else
                Client->Send(&h->data, HIGH_PRIORITY, h->reliability, h->channel);
        }
        return;
    }
    if (now - Probe.since >= (Probe.away < ShortAwayMs ? ProbeLimitShortMs : ProbeLimitMs))
    {
        char why[120];
        if (Probe.away)
            snprintf(why, sizeof(why), "the server gave up waiting while the app was away (%.0f s), reconnecting", Probe.away / 1000.0f);
        else
            snprintf(why, sizeof(why), "the server does not answer any more, reconnecting");
        server_lost(why, false);
    }
    else if (now - Probe.pinged >= ProbePingMs)
    {
        Probe.pinged = now;
        Client->PingServer();
    }
}

// Paket 38: datagram dari server yang bukan mesej RakNet. Server yang dah lupa kita dan menolak alamat kita 10 s balas
// setiap datagram dengan {ID_CONNECTION_BANNED, 0} sahaja.
void odd_data(uint32_t now)
{
    if (!joined())
        return;
    if (Probe.on)
    {
        if (Probe.counted)
            server_lost("the server forgot us and refuses our address for 10 s, reconnecting after that", true);
        return;
    }
    if (Probe.odd_time && now - Probe.odd_time < OddDataWaitMs)
        return;
    Probe.odd_time = now;
    mc_samp_log("network: data from the server that is not a message, checking that it still knows us");
    probe_start(now, 0);
}

// Masa sejak frame lepas, ms (jam yang lebih panjang)
uint32_t time_away(uint32_t now)
{
    const int64_t wall = std::chrono::duration_cast<std::chrono::milliseconds>(
                             std::chrono::system_clock::now().time_since_epoch()).count();
    const int64_t away = FrameWall ? std::max<int64_t>((uint32_t)(now - FrameTime), wall - FrameWall) : 0;
    FrameTime = now;
    FrameWall = wall;
    return (uint32_t)std::min<int64_t>(away, 0x7FFFFFFF);
}

void receive_packets()
{
    while (Packet *p = Client->Receive())
    {
        const uint8_t id = packet_id(p);
        // pengesan crash: paket sync server -> client = [u8 id][u16 id pemain]... (bukan 205 stats / 208 penanda)
        const bool sync = id >= 200 && id <= 212 && id != 205 && id != 208 && p->length >= 3 && p->data[0] == id;
        trace_packet(id, sync ? (uint16_t)(p->data[1] | (p->data[2] << 8)) : (uint16_t)0xFFFF);
        if (sync)
            sync_report_received(id, now_ms());
        switch (id)
        {
        case ID_AUTH_KEY:
            auth_key_packet(p);
            break;
        case ID_CONNECTION_REQUEST_ACCEPTED:
            on_connected_packet(p);
            break;
        case ID_CONNECTION_ATTEMPT_FAILED:
            status_card("server not responding, retrying...");
            set_state(State::WaitConnect, "server not responding");
            notice("err", "Server offline");  // cubaan sambung diteruskan senyap; notis kekal sampai server jawab
            break;
        case ID_NO_FREE_INCOMING_CONNECTIONS:
            status_card("server full, retrying...");
            set_state(State::WaitConnect, "server full");
            notice("err", "Server full");
            break;
        case ID_DISCONNECTION_NOTIFICATION:
            disconnect(State::Disconnected, "server closed the connection (kick, ban or server shutdown)", "server closed the connection", 0);
            notice("err", "Disconnected by server");
            break;
        case ID_CONNECTION_LOST:
            disconnect(State::WaitConnect, "connection lost, reconnecting", "connection lost, reconnecting...", 0);
            notice("spin", "Reconnecting\u2026");
            break;
        case ID_CONNECTION_BANNED:
            // ban sementara (10 s, lihat AwayMs) dan ban sebenar datang sebagai paket yang sama: cuba lagi dulu
            if (++BanRetries <= BanRetryLimit)
            {
                disconnect(State::WaitConnect, "the server refuses our address (10 s refusal or a ban), trying again in 11 s",
                           "server refuses the connection, retrying...", 0);
                ConnectWait = BanWaitMs;
                notice("spin", EverConnected ? "Reconnecting\u2026" : "Connection refused, retrying\u2026");
                break;
            }
            disconnect(State::Rejected, "banned from the server (ban)", "banned from the server", 0);
            notice("err", "You are banned from this server");
            break;
        case ID_MODIFIED_PACKET:
            odd_data(now_ms());
            break;
        case ID_INVALID_PASSWORD:
            disconnect(State::Rejected, "wrong server password", "wrong server password", 0);
            notice("err", "Wrong server password");
            break;
        case ID_FAILED_INITIALIZE_ENCRIPTION:
            mc_samp_log("RakNet: failed to start encryption");
            break;
        case ID_RECEIVED_STATIC_DATA:  // RakNet sendiri: data statik server (SA-MP tak guna)
            break;
        case VoicePacket:
            voice_packet(p->data, p->length);
            break;
        default:
            if (remote_players_packet(p))  // S3: on-foot 207, blip 208
                break;
            if (weapons_packet(p))  // S5c: aim 203 pemain lain
                break;
            if (vehicles_packet(p))  // S6b: pemandu 200 + penumpang 211 pemain lain
                break;
            if (combat_packet(p))  // S9b: peluru 206 pemain lain
                break;
            // bukan paket SA-MP 0.3.7 yang client perlukan: dikira sahaja
            if (++OtherPacketCount <= 3)
                mc_samp_log("packet %u ignored (nothing in SA-MP 0.3.7 for the client)", (unsigned)id);
            break;
        }
        Client->DeallocatePacket(p);
    }
}

// ---------------------------------------------------------------- RPC server -> client

void rpc_init_game(RPCParameters *r)
{
    READ_RPC(r);
    ServerSettings t;
    bs.ReadCompressed(t.zone_names);
    bs.ReadCompressed(t.cj_walk);
    bs.ReadCompressed(t.interior_weapons);
    bs.ReadCompressed(t.limit_chat_radius);
    bs.Read(t.chat_radius);
    bs.ReadCompressed(t.stunt_bonus);
    bs.Read(t.nametag_distance);
    bs.ReadCompressed(t.disable_interior_enter_exits);
    bs.ReadCompressed(t.nametag_los);
    bs.ReadCompressed(t.manual_engine_lights);
    bs.Read(t.spawns_available);
    bs.Read(t.my_id);
    bs.ReadCompressed(t.show_nametags);
    bs.Read(t.player_markers);
    bs.Read(t.hour);
    bs.Read(t.weather);
    bs.Read(t.gravity);
    bs.ReadCompressed(t.lan_mode);
    bs.Read(t.death_drop_money);
    bs.ReadCompressed(t.instagib);
    bs.Read(t.onfoot_rate);
    bs.Read(t.incar_rate);
    bs.Read(t.weapon_rate);
    bs.Read(t.send_multiplier);
    bs.Read(t.lag_compensation);
    uint8_t length = 0;
    bs.Read(length);
    bs.Read(t.server_name, length);
    t.server_name[length] = 0;
    bs.Read((char *)t.vehicle_models, sizeof(t.vehicle_models));
    const bool enough = bs.Read(t.vehicle_friendly_fire);
    if (t.my_id >= MaxPlayers)
    {
        mc_samp_log("InitGame: invalid player id %u, ignored", (unsigned)t.my_id);
        return;
    }

    Settings = t;
    SettingsVersion++;
    world_init_game(t.hour, t.weather);  // S11a: jam ditahan + cuaca terus (world.cpp)
    world_bounds_reset();                // S15c: InitGame = tiada sempadan
    Player &self = Players[t.my_id];
    self.present = true;
    self.npc = false;
    snprintf(self.name, sizeof(self.name), "%s", MyName);

    char name[160];
    ascii_gta(t.server_name, name, sizeof(name));
    mc_samp_log("InitGame%s: server \"%s\", my id %u, hour %u, weather %u, gravity %.4f, spawn %d, nametag %d (%.0f m, "
                "LOS %d), markers %d, zones %d, CJ walk %d, stunt %d, interior %d, manual engine %d, sync rate %d/%d/%d "
                "x%d, lag %d, LAN %d",
                enough ? "" : " (SHORT)", name, (unsigned)t.my_id, (unsigned)t.hour, (unsigned)t.weather, t.gravity,
                (int)t.spawns_available, t.show_nametags, t.nametag_distance, t.nametag_los, (int)t.player_markers, t.zone_names,
                t.cj_walk, t.stunt_bonus, t.disable_interior_enter_exits, t.manual_engine_lights, (int)t.onfoot_rate,
                (int)t.incar_rate, (int)t.weapon_rate, (int)t.send_multiplier, (int)t.lag_compensation, t.lan_mode);
    game::lag_compensation(t.lag_compensation);  // S9e: 0 = tembakan pemain lain jadi peluru GTA sendiri
    // S9k B4 + B3 (R5 InitGame): bonus stunt skrip SA-MP ikut server; penanda masuk / keluar bangunan GTA dimatikan
    const bool stunt = game::stunt_bonus(t.stunt_bonus);
    mc_samp_log("InitGame stunt bonus %s: %s", t.stunt_bonus ? "on" : "off",
                stunt ? "SA-MP script global $709 set" : "main.scm has no SA-MP stunt global, not changed");
    if (t.disable_interior_enter_exits)
        mc_samp_log("InitGame DisableInteriorEnterExits: %d entry / exit markers disabled (like SA-MP)",
                    game::disable_enter_exits());
    status_card(nullptr);
    chat_log_line(nullptr, (std::string("Connected to {B9C9BF}") + t.server_name).c_str());  // PC: juga baris chat; di sini pulau
    if (!EverConnected)
        notice("ok", "Connected", t.server_name);
    set_state(State::Connected, nullptr);
}

void rpc_connection_rejected(RPCParameters *r)
{
    READ_RPC(r);
    uint8_t reason = 0;
    bs.Read(reason);
    static const char *const Reason[] = {
        "unknown reason",
        "wrong client version",
        "name not accepted (3-20 chars: a-z A-Z 0-9 _ [ ] . $ = @ ( ))",
        "wrong client mod",
        "no free player slot",
    };
    static const char *const RejectNotices[] = {
        "Connection rejected", "Wrong client version", "Name not accepted", "Wrong client mod", "Server full",
    };
    const char *text = Reason[reason < 5 ? reason : 0];
    char log[160];
    snprintf(log, sizeof(log), "ConnectionRejected %u: %s", (unsigned)reason, text);
    disconnect(State::Rejected, log, text, 300);
    notice("err", RejectNotices[reason < 5 ? reason : 0]);
}

void rpc_server_join(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0;
    uint32_t color = 0;
    uint8_t npc = 0, length = 0;
    char name[256] = {0};
    bs.Read(id);
    bs.Read(color);
    bs.Read(npc);
    bs.Read(length);
    bs.Read(name, length);
    name[length] = 0;
    if (id >= MaxPlayers || length > MaxPlayerName)
    {
        mc_samp_log("ServerJoin invalid: id %u, name %u chars", (unsigned)id, (unsigned)length);
        return;
    }
    Player &p = Players[id];
    p = Player();
    p.present = true;
    p.npc = npc != 0;
    p.color = color;
    snprintf(p.name, sizeof(p.name), "%s", name);
    if (++JoinCount <= 50)
    {
        char a[32];
        ascii_gta(name, a, sizeof(a));
        mc_samp_log("ServerJoin: %s (id %u)%s, color %08X", a, (unsigned)id, p.npc ? " NPC" : "", (unsigned)color);
    }
    ui_count(false);
}

void rpc_server_quit(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t reason = 0;
    bs.Read(id);
    bs.Read(reason);
    if (id >= MaxPlayers)
        return;
    if (++QuitCount <= 50)
    {
        static const char *const Reason[] = {"timeout / crash", "quit", "kick / ban"};
        char a[32];
        ascii_gta(Players[id].name, a, sizeof(a));
        mc_samp_log("ServerQuit: %s (id %u), %s", a, (unsigned)id, reason < 3 ? Reason[reason] : "other reason");
    }
    spectate_player_quit(id);  // S16b: sebelum ped dia dibuang
    remote_player_quit(id);  // S3: ped pemain lain dibuang (server tak hantar StreamOut dulu)
    chat_bubble_clear(id);   // S4
    Players[id] = Player();
    ui_count(false);
}

void rpc_game_mode_restart(RPCParameters *r)
{
    (void)r;
    // client lama ShutdownForGameModeRestart: sambungan kekal, server hantar InitGame baru selepas gamemode dimuat
    world_restart();  // S11a: jam 12:00 ditahan, skrin lebar dimatikan
    extension_server_gone(true);
    set_state(State::Restarting, "GameModeRestart (gmx), waiting for new InitGame");
    notice("spin", "Server restarting\u2026");
}

void rpc_timer_update(RPCParameters *r)
{
    READ_RPC(r);
    uint32_t server_time = 0;
    if (!bs.Read(server_time))
        return;
    HasServerClock = true;
    ServerClock = server_time;
    ServerClockAt = now_ms();
    if (++TimerCount <= 3)
        mc_samp_log("TimerUpdate: server time %u ms (traffic lights follow it, same colour for every player)",
                    (unsigned)server_time);
}

void rpc_client_check(RPCParameters *r)
{
    if (r->numberOfBitsOfData < 72)  // 9 bait: u8 jenis, u32 alamat, u16 offset, u16 bilangan
        return;
    READ_RPC(r);
    uint8_t kind = 0;
    uint32_t address = 0;
    uint16_t offset = 0, count = 0;
    bs.Read(kind);
    bs.Read(address);
    bs.Read(offset);
    bs.Read(count);
    // jawapan neutral 0, sama client lama + adapter PC: semakan memori gta_sa.exe tiada makna di GTA mudah alih
    RakNet::BitStream answer;
    answer.Write(kind);
    answer.Write(address);
    answer.Write((uint8_t)0);
    send_rpc(&RpcClientCheck, answer, RELIABLE);
    if (++CheckCount <= 20)
        mc_samp_log("ClientCheck: type 0x%02X address 0x%08X offset %u count %u, answer 0 sent",
                    (unsigned)kind, (unsigned)address, (unsigned)offset, (unsigned)count);
}

void rpc_scores_pings(RPCParameters *r)
{
    READ_RPC(r);
    const unsigned entries = (r->numberOfBitsOfData / 8) / 10;  // u16 id, i32 skor, i32 ping
    unsigned updated = 0;
    for (unsigned i = 0; i < entries; i++)
    {
        uint16_t id = 0;
        int32_t score = 0, ping = 0;
        bs.Read(id);
        bs.Read(score);
        bs.Read(ping);
        if (id >= MaxPlayers)
            continue;
        Players[id].score = score;
        Players[id].ping = ping;
        updated++;
    }
    if (++ScoreCount <= 3 || ScoreCount % 50 == 0)
        mc_samp_log("score & ping: %u players (my id %u: score %d, ping %d)", updated, (unsigned)Settings.my_id,
                    (int)Players[Settings.my_id].score, (int)Players[Settings.my_id].ping);
}

void register_rpcs()
{
    Client->RegisterAsRemoteProcedureCall(&RPC_InitGame, rpc_init_game);
    Client->RegisterAsRemoteProcedureCall(&RPC_ConnectionRejected, rpc_connection_rejected);
    Client->RegisterAsRemoteProcedureCall(&RPC_ServerJoin, rpc_server_join);
    Client->RegisterAsRemoteProcedureCall(&RPC_ServerQuit, rpc_server_quit);
    Client->RegisterAsRemoteProcedureCall(&RPC_GameModeRestart, rpc_game_mode_restart);
    Client->RegisterAsRemoteProcedureCall(&RPC_TimerUpdate, rpc_timer_update);
    register_world_rpcs(Client);  // S11a: masa, jam, cuaca, skrin lebar, GameText (world.cpp; WorldTime 94 sejak S1)
    register_textdraw_rpcs(Client);  // S11b: TextDraw papar / sorok / tukar teks (textdraws.cpp)
    register_object_rpcs(Client);    // S12a: objek cipta / letak / putar / buang / gerak / henti (objects.cpp)
    register_player_object_rpcs(Client);  // S12c: SetPlayerAttachedObject (player_objects.cpp)
    register_building_rpcs(Client);  // S12f: RemoveBuildingForPlayer (buildings.cpp)
    register_object_edit_rpcs(Client);  // S13: pilih + edit objek (object_edit.cpp)
    register_pickup_rpcs(Client);       // S14a: pickup (pickups.cpp)
    register_map_marker_rpcs(Client);   // S14b + S14c: checkpoint, ikon peta (map_markers.cpp)
    register_gang_zone_rpcs(Client);    // S15a: zon geng radar (gang_zones.cpp)
    register_label_rpcs(Client);        // S15b: label 3D (labels.cpp)
    register_world_bounds_rpcs(Client);  // S15c: SetPlayerWorldBounds (world_bounds.cpp)
    register_camera_rpcs(Client);        // S16a: InterpolateCamera, AttachCameraToObject (camera.cpp)
    register_spectate_rpcs(Client);      // S16b: TogglePlayerSpectating, PlayerSpectate* (spectate.cpp)
    register_camera_target_rpcs(Client);  // S16c: EnablePlayerCameraTarget (camera_target.cpp)
    register_sounds_rpcs(Client);         // S17a: PlayerPlaySound, PlayCrimeReport (sounds.cpp)
    register_audio_stream_rpcs(Client);   // S17b: PlayAudioStream, StopAudioStream (audio_stream.cpp)
    register_actor_rpcs(Client);          // S18a: aktor (actors.cpp)
    register_menu_rpcs(Client);           // S18b: menu server (menus.cpp)
    Client->RegisterAsRemoteProcedureCall(&RpcClientCheck, rpc_client_check);
    Client->RegisterAsRemoteProcedureCall(&RPC_UpdateScoresPingsIPs, rpc_scores_pings);
    register_player_rpcs(Client);  // S2 (local_player.cpp)
    register_remote_rpcs(Client);  // S3 (remote_players.cpp)
    register_chat_rpcs(Client);    // S4 (chat.cpp)
    register_state_rpcs(Client);   // S5 (player_state.cpp)
    register_special_rpcs(Client); // S5b (special_action.cpp)
    register_weapon_rpcs(Client);  // S5c (weapons.cpp)
    register_vehicle_rpcs(Client); // S6a (vehicles.cpp)
    register_combat_rpcs(Client);  // S9a (combat.cpp)
    register_kill_feed_rpcs(Client);  // S9c (kill_feed.cpp)
    register_dialog_rpcs(Client);     // S10 (dialogs.cpp)
    register_vehicle_state_rpcs(Client);  // S7a (vehicle_state.cpp)
    register_vehicle_sync_rpcs(Client);   // S7b (vehicle_sync.cpp)
    register_vehicle_mods_rpcs(Client);   // S8a (vehicle_mods.cpp)
    register_extension_rpcs(Client);      // sistem di luar SA-MP asal (extension.cpp)
}

void try_connect(uint32_t now)
{
    if (now - ConnectTime < ConnectWait)
        return;
    ConnectTime = now;
    ConnectWait = ConnectInterval;
    std::string ip;
    bool failed;
    {
        std::lock_guard<std::mutex> k(IpLock);
        ip = IpServer;
        failed = DnsFailed;
    }
    if (ip.empty())
    {
        if (failed)
        {
            status_card("server address not found (check internet)");
            notice("err", "Server address not found: check internet");
        }
        return;
    }
    AttemptCount++;
    if (AttemptCount <= 5 || AttemptCount % 30 == 0)
        mc_samp_log("connecting to %s:%d (%s), attempt %u", Server.host.c_str(), Server.port, ip.c_str(), AttemptCount);
    if (AttemptCount == 1)
        chat_log_line(nullptr, ("Connecting to " + Server.host + ":" + std::to_string(Server.port) + "...").c_str());
    // threadSleepTimer 2 ms: thread rangkaian RakNet, macam client lama
    if (Client->Connect(ip.c_str(), (unsigned short)Server.port, 0, 0, 2))
        set_state(State::Connecting, nullptr);
    else
    {
        status_card("failed to open connection, retrying...");
        notice("err", "Connection failed, retrying\u2026");
    }
}
}  // namespace

namespace mcsamp
{
RakClientInterface *client()
{
    return Client;
}

static bool hold(int *rpc, const RakNet::BitStream &bs, PacketReliability reliability, char channel)
{
    if (Probe.held.size() < HeldLimit)
    {
        std::unique_ptr<Held> h(new Held);
        h->rpc = rpc;
        h->data.WriteBits(bs.GetData(), bs.GetNumberOfBitsUsed(), false);
        h->reliability = reliability;
        h->channel = channel;
        Probe.held.push_back(std::move(h));
    }
    return true;
}

bool send_rpc(int *id, RakNet::BitStream &bs, PacketReliability reliability)
{
    if (!Client)
        return false;
    if (Probe.on)
        return hold(id, bs, reliability, 0);
    return Client->RPC(id, &bs, HIGH_PRIORITY, reliability, 0, false, UNASSIGNED_NETWORK_ID, nullptr);
}

bool send_packet(RakNet::BitStream &bs, PacketReliability reliability, char channel)
{
    if (!Client)
        return false;
    if (Probe.on)  // sync semasa semakan dibuang: yang baru ganti sekejap lagi
        return reliability == RELIABLE && hold(nullptr, bs, reliability, channel);
    sync_report_sent(bs.GetNumberOfBytesUsed() ? bs.GetData()[0] : 0);
    return Client->Send(&bs, HIGH_PRIORITY, reliability, channel);
}

// RakClient + RPC, sekali. false kalau tak boleh.
static bool create_client(int port, const char *password, const char *version)
{
    if (Client || !mc_samp_active())
        return false;
    Server.port = port;
    Server.password = password ? password : "";
    if (version && version[0])
        Server.version = version;
    snprintf(MyName, sizeof(MyName), "%s", player_name());
    if (port <= 0 || port > 65535)
    {
        mc_samp_log("network: invalid port %d, not connecting", port);
        return false;
    }
    Client = RakNetworkFactory::GetRakClientInterface();
    if (!Client)
    {
        mc_samp_log("network: could not create RakClient");
        return false;
    }
    register_rpcs();
    Client->SetPassword(Server.password.c_str());
    return true;
}

void server_setup(const char *host, int port, const char *password, const char *version)
{
    if (!host || !host[0])
    {
        mc_samp_log("network: no server host, not connecting");
        return;
    }
    if (!create_client(port, password, version))
        return;
    Server.host = host;
    mc_samp_log("network: server %s:%d, client %s, name \"%s\"%s", Server.host.c_str(), port, Server.version.c_str(),
                MyName, Server.password.empty() ? "" : ", with password");
    start_dns();
    ConnectTime = now_ms() - ConnectInterval;
    Current = State::WaitConnect;
    notice("spin", "Connecting to server\u2026");
}

void server_lan(int port, const char *version)
{
    if (!create_client(port, "", version))
        return;
    lan_search_start(port);
    mc_samp_log("network: searching for SA-MP server on the same WiFi (port %d), client %s, name \"%s\"", port,
                Server.version.c_str(), MyName);
    Current = State::LanSearch;
    notice("spin", "Searching for server\u2026");
    LanStatusTime = now_ms();
}

void network_process()
{
    if (!Client)
        return;
    const uint32_t now = now_ms();
    const uint32_t away = time_away(now);
    if (away >= AwayMs && joined())
        probe_start(now, away);
    // setiap frame macam SA-MP PC (client Android lama 30 kali sesaat: sync pemain lain lewat sampai 33 ms)
    trace_stage("network: receive (RPC / packet handlers)");
    receive_packets();
    probe_process(now);
    trace_stage("voice chat (M4)");
    voice_process(now);
    trace_stage("extension");
    extension_frame();
    trace_stage("network: after receive");
    if (Current == State::LanSearch)
    {
        LanServer s;
        if (lan_search_result(s))
        {
            char name[128], gamemode[64];
            ascii_gta(s.name, name, sizeof(name));
            ascii_gta(s.gamemode, gamemode, sizeof(gamemode));
            mc_samp_log("found WiFi server: \"%s\" at %s:%d (%d/%d players, gamemode \"%s\"%s)", name, s.ip, s.port,
                        s.players, s.max_players, gamemode, s.password ? ", HAS password" : "");
            Server.host = s.ip;
            Server.port = s.port;
            {
                std::lock_guard<std::mutex> k(IpLock);
                IpServer = s.ip;
                DnsFailed = false;
            }
            ConnectTime = now - ConnectInterval;
            set_state(State::WaitConnect, "WiFi server found");
            status_card(nullptr);
            notice("spin", "Connecting to server\u2026");
        }
        else if (now - LanStatusTime >= 3000)
        {
            LanStatusTime = now;
            char st[200];
            lan_search_status(st, sizeof(st), true);
            status_card(st);
            switch (lan_search_state())
            {
            case LanState::NoWifi:
                notice("err", "No WiFi: join the same WiFi as the laptop");
                break;
            case LanState::NoPermission:
                notice("warn", "Allow Local Network: Settings > MalayCity");
                break;
            case LanState::Failed:
                notice("err", "Server search failed");
                break;
            default:
                notice("spin", "Searching for server\u2026");
                break;
            }
        }
    }
    if (Current == State::WaitConnect)
        try_connect(now);
    if (Current != State::Connected)
        return;
    sync_report_process(now);
    trace_stage("server sounds + audio stream (S17)");
    sounds_process(now);        // S17a: bunyi misi yang sedang dimuat
    audio_stream_process(now);  // S17b: di sini (bukan local_player) supaya jalan juga semasa menu GTA + pilih kelas
    trace_stage("network: player list");
    if (now - CountTime >= CountInterval)
    {
        CountTime = now;
        ui_count(false);
    }
    if (ScoreboardOpen && now - ScoreboardTime >= ScoreboardInterval)
    {
        ScoreboardTime = now;
        if (now - ScoreRequestTime >= ScoreRequestInterval)
        {
            ScoreRequestTime = now;
            RakNet::BitStream empty;
            send_rpc(&RPC_UpdateScoresPingsIPs, empty, RELIABLE);
        }
        mc_ui_send("players", players_json().c_str());
    }
}

void network_close()
{
    if (!Client || Current == State::None)
        return;
    mc_samp_log("network: closing connection");
    disconnect(State::Disconnected, "closed by client", "connection closed", 300);
}

Traffic network_traffic()
{
    Traffic t;
    const RakNetStatisticsStruct *s = joined() ? Client->GetStatistics() : nullptr;
    if (!s)
        return t;
    t.since = (uint32_t)s->connectionStartTime;
    t.received = s->bitsReceived;
    t.sent = s->totalBitsSent;
    t.resent = s->messagesTotalBitsResent;
    const int ping = Client->GetLastPing();
    t.ping = ping >= 0 && ping < 65535 ? ping : -1;  // 65535: RakNet belum mengukur
    return t;
}

void network_ping()
{
    if (joined())
        Client->PingServer();
}

State state()
{
    return Current;
}

const char *state_name(State k)
{
    switch (k)
    {
    case State::None:
        return "no server";
    case State::LanSearch:
        return "searching WiFi";
    case State::WaitConnect:
        return "waiting to connect";
    case State::Connecting:
        return "connecting";
    case State::WaitJoin:
        return "waiting for InitGame";
    case State::Connected:
        return "connected";
    case State::Restarting:
        return "server restarting (gmx)";
    case State::Rejected:
        return "rejected";
    case State::Disconnected:
        return "disconnected by server";
    }
    return "?";
}

uint32_t server_clock()
{
    if (HasServerClock)
        return ServerClock + (now_ms() - ServerClockAt);
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

const ServerSettings &settings()
{
    return Settings;
}

uint32_t settings_version()
{
    return SettingsVersion;
}

const Player &player(int id)
{
    static const Player EmptyPlayer;
    return id >= 0 && id < MaxPlayers ? Players[id] : EmptyPlayer;
}

// Warna lalai pemain SA-MP 0.3.7 (client lama radarcolors.cpp dwHudColors: 100 warna berulang ikut id), dipakai bila
// server tak beri warna (ServerJoin / SetPlayerColor 0)
const uint32_t DefaultColors[100] = {
    0xFF8C13FF, 0xC715FFFF, 0x20B2AAFF, 0xDC143CFF, 0x6495EDFF, 0xF0E68CFF, 0x778899FF, 0xFF1493FF,
    0xF4A460FF, 0xEE82EEFF, 0xFFD720FF, 0x8B4513FF, 0x4949A0FF, 0x148B8BFF, 0x14FF7FFF, 0x556B2FFF,
    0x0FD9FAFF, 0x10DC29FF, 0x534081FF, 0x0495CDFF, 0xEF6CE8FF, 0xBD34DAFF, 0x247C1BFF, 0x0C8E5DFF,
    0x635B03FF, 0xCB7ED3FF, 0x65ADEBFF, 0x5C1ACCFF, 0xF2F853FF, 0x11F891FF, 0x7B39AAFF, 0x53EB10FF,
    0x54137DFF, 0x275222FF, 0xF09F5BFF, 0x3D0A4FFF, 0x22F767FF, 0xD63034FF, 0x9A6980FF, 0xDFB935FF,
    0x3793FAFF, 0x90239DFF, 0xE9AB2FFF, 0xAF2FF3FF, 0x057F94FF, 0xB98519FF, 0x388EEAFF, 0x028151FF,
    0xA55043FF, 0x0DE018FF, 0x93AB1CFF, 0x95BAF0FF, 0x369976FF, 0x18F71FFF, 0x4B8987FF, 0x491B9EFF,
    0x829DC7FF, 0xBCE635FF, 0xCEA6DFFF, 0x20D4ADFF, 0x2D74FDFF, 0x3C1C0DFF, 0x12D6D4FF, 0x48C000FF,
    0x2A51E2FF, 0xE3AC12FF, 0xFC42A8FF, 0x2FC827FF, 0x1A30BFFF, 0xB740C2FF, 0x42ACF5FF, 0x2FD9DEFF,
    0xFAFB71FF, 0x05D1CDFF, 0xC471BDFF, 0x94436EFF, 0xC1F7ECFF, 0xCE79EEFF, 0xBD1EF2FF, 0x93B7E4FF,
    0x3214AAFF, 0x184D3BFF, 0xAE4B99FF, 0x7E49D7FF, 0x4C436EFF, 0xFA24CCFF, 0xCE76BEFF, 0xA04E0AFF,
    0x9F945CFF, 0xDCDE3DFF, 0x10C9C5FF, 0x70524DFF, 0x0BE472FF, 0x8A2CD7FF, 0x6152C2FF, 0xCF72A9FF,
    0xE59338FF, 0xEEDC2DFF, 0xD8C762FF, 0x3FE65CFF,
};

void quit_server()
{
    disconnect(State::Disconnected, "/quit", "you left the server", 300);
}

uint32_t player_color(int id)
{
    const uint32_t c = player(id).color;
    return c ? c : DefaultColors[(id < 0 ? 0 : id) % 100];
}

Player *player_slot(int id)
{
    return id >= 0 && id < MaxPlayers ? &Players[id] : nullptr;
}

int player_count()
{
    int n = 0;
    for (const Player &p : Players)
        n += p.present ? 1 : 0;
    return n;
}

void status_text(char *out, unsigned size)
{
    if (!out || !size)
        return;
    if (Current == State::None)
    {
        snprintf(out, size, "no server");
        return;
    }
    char hos[96], name[96];
    ascii_gta(Server.host.c_str(), hos, sizeof(hos));
    ascii_gta(Settings.server_name, name, sizeof(name));
    if (Current == State::Connected)
    {
        const char *p = local_player_status();
        snprintf(out, size, "connected: %s (id %u, %d players)%s%s", name, (unsigned)Settings.my_id, player_count(),
                 p[0] ? ", " : "", p);
    }
    else if (Current == State::LanSearch)
        snprintf(out, size, "searching server on WiFi, port %d", Server.port);
    else if (StatusCard.empty())
        snprintf(out, size, "%s %s:%d", state_name(Current), hos, Server.port);
    else
    {
        char status[96];
        ascii_gta(StatusCard.c_str(), status, sizeof(status));
        snprintf(out, size, "%s %s:%d - %s", state_name(Current), hos, Server.port, status);
    }
}

void ui_state()
{
    if (!Client)
    {
        // tiada server (S0 / SA-MP tanpa server): notis sahaja
        mc_ui_send("conn", "0");
        notice("warn", "No server set");
        mc_ui_send("cst", LastNotice.c_str());
        return;
    }
    mc_ui_send("conn", Current == State::Connected ? "1" : "0");
    if (Current == State::Connected)
        ui_count(true);
    else if (!LastNotice.empty())
        mc_ui_send("cst", LastNotice.c_str());  // mcui baru sedia: hantar semula notis sambungan semasa
    local_player_resend_ui();  // skrin pilih kelas (S2)
}

bool scoreboard_open()
{
    return ScoreboardOpen;
}

void scoreboard(bool show)
{
    ScoreboardOpen = show;
    if (show)
    {
        ScoreboardTime = now_ms() - ScoreboardInterval;  // hantar terus frame ni
        ScoreRequestTime = ScoreboardTime - ScoreRequestInterval;
    }
}
}  // namespace mcsamp

extern "C" void mc_samp_server(const char *host, int port, const char *password, const char *version)
{
    mcsamp::server_setup(host, port, password, version);
}

extern "C" int mc_samp_server_address(const char *address, const char *version)
{
    std::string text = address ? address : "";
    if (text.compare(0, 7, "samp://") == 0)
        text.erase(0, 7);
    while (!text.empty() && ((unsigned char)text.back() <= ' ' || text.back() == '/'))
        text.pop_back();
    while (!text.empty() && (unsigned char)text.front() <= ' ')
        text.erase(0, 1);
    int port = 7777;
    const size_t colon = text.find(':');
    if (colon != std::string::npos)
    {
        const std::string digits = text.substr(colon + 1);
        port = digits.empty() || digits.size() > 5 || digits.find_first_not_of("0123456789") != std::string::npos ? 0 : atoi(digits.c_str());
        text.erase(colon);
    }
    bool good = !text.empty() && text.size() <= 253 && port >= 1 && port <= 65535;
    for (char c : text)
        good = good && ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == '_');
    if (!good)
    {
        if (address && *address)
            mc_samp_log("network: \"%.80s\" is not a server address (host:port)", address);
        return 0;
    }
    mcsamp::server_setup(text.c_str(), port, "", version);
    return 1;
}

extern "C" void mc_samp_server_lan(int port, const char *version)
{
    mcsamp::server_lan(port, version);
}
