// C++, source/samp/core/network.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Rangkaian SA-MP 0.3.7 lewat RakNet vendor (source/samp/vendor/raknet): sambung ke server, jabat tangan, RPC fasa S1
// (docs/SENARAI_SAMP.md: 25, 139, 130, 137, 138, 40, 60, 94, 103, 155). Tiada kod GTA: game_mobile baca keadaan dunia
// di sini (masa, cuaca) dan pakai pada GTA. Thread game sahaja, kecuali server_setup (thread utama, sebelum game).
#pragma once

#include <cstdint>

namespace mcsamp
{
constexpr int MaxPlayers = 1004;    // MAX_PLAYERS 0.3.7
constexpr int MaxPlayerName = 24;  // MAX_PLAYER_NAME

enum class State
{
    None,          // tiada server (SA-MP OFF, atau platform belum beri server)
    LanSearch,        // cari server SA-MP dalam WiFi yang sama (server ujian di laptop, lan_search.cpp)
    WaitConnect,  // akan cuba sambung (setiap 1 s, macam client lama)
    Connecting,     // Connect dihantar, tunggu RakNet
    WaitJoin,     // RakNet bersambung, ClientJoin dihantar, tunggu InitGame
    Connected,     // InitGame diterima
    Restarting,     // GameModeRestart (gmx): tunggu InitGame baru, sambungan kekal
    Rejected,        // ditolak server (versi/nama/ban/kata laluan): tak cuba lagi
    Disconnected,        // server tutup sambungan (kick, server tutup): tak cuba lagi
};

// RPC 139 InitGame, ikut urutan bitstream 0.3.7 (sama client lama dan open.mp NetCode::RPC::PlayerInit).
struct ServerSettings
{
    bool zone_names = false;
    bool cj_walk = false;
    bool interior_weapons = false;
    bool limit_chat_radius = false;
    float chat_radius = 0.0f;
    bool stunt_bonus = false;
    float nametag_distance = 70.0f;
    bool disable_interior_enter_exits = false;
    bool nametag_los = true;
    bool manual_engine_lights = false;
    int32_t spawns_available = 0;
    uint16_t my_id = 0;
    bool show_nametags = true;
    int32_t player_markers = 0;
    uint8_t hour = 12;
    uint8_t weather = 1;
    float gravity = 0.008f;
    bool lan_mode = false;
    int32_t death_drop_money = 0;
    bool instagib = false;
    int32_t onfoot_rate = 30;
    int32_t incar_rate = 30;
    int32_t weapon_rate = 30;
    int32_t send_multiplier = 2;
    int32_t lag_compensation = 0;
    char server_name[256] = "SA-MP";
    uint8_t vehicle_models[212] = {};
    int32_t vehicle_friendly_fire = 0;
};

struct Player
{
    bool present = false;
    bool npc = false;
    char name[MaxPlayerName + 1] = {};
    uint32_t color = 0;  // RGBA dari ServerJoin (0 = belum ada warna)
    int32_t score = 0;
    int32_t ping = 0;
};

// Platform, sekali, selepas mc_samp_setup (nama pemain) dan sebelum game mula. host kosong / port 0: tiada sambungan.
void server_setup(const char *host, int port, const char *password, const char *version);

// Macam server_setup, tapi server dicari dalam WiFi yang sama pada port (server ujian di laptop, fasa S1). Sambung ke
// server pertama yang jawab query SA-MP.
void server_lan(int port, const char *version);

// Thread game setiap frame (pintu CGame::Process): terima paket + RPC, cuba sambung semula, data UI.
void network_process();

// Putus dengan baik (server dapat "keluar", bukan masa tamat), contoh app ditutup. Tak sambung lagi selepas ni.
void network_close();

// Jam server (ms, RPC 60 + masa sejak sampai). Belum ada: jam telefon (epoch). Untuk benda yang patut sama bagi semua
// pemain, contoh lampu isyarat.
uint32_t server_clock();

// Statistik F5 (net_stats.h): bit sejak bersambung. Kaunter 32-bit boleh pusing balik; since berubah bila sambungan baru
struct Traffic
{
    uint32_t since = 0, received = 0, sent = 0, resent = 0;
    int32_t ping = -1;  // ms, -1 = belum tahu
};
Traffic network_traffic();
void network_ping();  // tanya server sekali: jawapannya nampak dalam network_traffic

State state();
const char *state_name(State k);
const ServerSettings &settings();
uint32_t settings_version();  // naik setiap InitGame: game_mobile pakai tetapan sekali setiap versi
const Player &player(int id);
// S4: warna pemain RGBA (SetPlayerColor / ServerJoin; 0 = warna lalai SA-MP ikut id, macam client lama)
uint32_t player_color(int id);

// S4 /q /quit: putus dari server (tunggu 300 ms supaya server terima), tak cuba sambung lagi.
void quit_server();
int player_count();  // termasuk diri sendiri bila tersambung

// Teks satu baris untuk status 2D ("tersambung: <server> (id 3, 2 pemain)"), ASCII.
void status_text(char *out, unsigned size);

// UI mcui: hantar semula keadaan penuh (mcui "ready"), papan skor dibuka/ditutup (sb_open / sb_close).
void ui_state();
void scoreboard(bool show);
bool scoreboard_open();  // S11b: R5 tak lukis textdraw bila papan skor dibuka
}  // namespace mcsamp
