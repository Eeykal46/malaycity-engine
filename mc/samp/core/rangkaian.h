// C++, mc/samp/core/rangkaian.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Rangkaian SA-MP 0.3.7 lewat RakNet vendor (mc/samp/vendor/raknet): sambung ke server, jabat tangan, RPC fasa S1
// (docs/SENARAI_SAMP.md: 25, 139, 130, 137, 138, 40, 60, 94, 103, 155). Tiada kod GTA: game_mobile baca keadaan dunia
// di sini (masa, cuaca) dan pakai pada GTA. Thread game sahaja, kecuali server_sedia (thread utama, sebelum game).
#pragma once

#include <cstdint>

namespace mcsamp
{
constexpr int MaksPemain = 1004;    // MAX_PLAYERS 0.3.7
constexpr int MaksNamaPemain = 24;  // MAX_PLAYER_NAME

enum class Keadaan
{
    Tiada,          // tiada server (SA-MP OFF, atau platform belum beri server)
    CariLan,        // cari server SA-MP dalam WiFi yang sama (server ujian di laptop, cari_lan.cpp)
    TungguSambung,  // akan cuba sambung (setiap 1 s, macam client lama)
    Menyambung,     // Connect dihantar, tunggu RakNet
    TungguJoin,     // RakNet bersambung, ClientJoin dihantar, tunggu InitGame
    Tersambung,     // InitGame diterima
    MulaSemula,     // GameModeRestart (gmx): tunggu InitGame baru, sambungan kekal
    Ditolak,        // ditolak server (versi/nama/ban/kata laluan): tak cuba lagi
    Diputus,        // server tutup sambungan (kick, server tutup): tak cuba lagi
};

// RPC 139 InitGame, ikut urutan bitstream 0.3.7 (sama client lama dan open.mp NetCode::RPC::PlayerInit).
struct TetapanServer
{
    bool zon_nama = false;
    bool jalan_cj = false;
    bool senjata_dalam_interior = false;
    bool had_radius_chat = false;
    float radius_chat = 0.0f;
    bool bonus_stunt = false;
    float jarak_nametag = 70.0f;
    bool matikan_pintu_interior = false;
    bool nametag_los = true;
    bool enjin_lampu_manual = false;
    int32_t spawn_ada = 0;
    uint16_t id_saya = 0;
    bool tunjuk_nametag = true;
    int32_t penanda_pemain = 0;
    uint8_t jam = 12;
    uint8_t cuaca = 1;
    float graviti = 0.008f;
    bool mod_lan = false;
    int32_t duit_mati = 0;
    bool instagib = false;
    int32_t kadar_kaki = 30;
    int32_t kadar_kenderaan = 30;
    int32_t kadar_tembak = 30;
    int32_t gandaan_hantar = 2;
    int32_t pampasan_lag = 0;
    char nama_server[256] = "SA-MP";
    uint8_t model_kenderaan[212] = {};
    int32_t tembak_kenderaan_kawan = 0;
};

struct Pemain
{
    bool ada = false;
    bool npc = false;
    char nama[MaksNamaPemain + 1] = {};
    uint32_t warna = 0;  // RGBA dari ServerJoin (0 = belum ada warna)
    int32_t skor = 0;
    int32_t ping = 0;
};

// Platform, sekali, selepas mc_samp_sedia (nama pemain) dan sebelum game mula. host kosong / port 0: tiada sambungan.
void server_sedia(const char *host, int port, const char *kata_laluan, const char *versi);

// Macam server_sedia, tapi server dicari dalam WiFi yang sama pada port (server ujian di laptop, fasa S1). Sambung ke
// server pertama yang jawab query SA-MP.
void server_lan(int port, const char *versi);

// Thread game setiap frame (pintu CGame::Process): terima paket + RPC, cuba sambung semula, data UI.
void rangkaian_proses();

// Putus dengan baik (server dapat "keluar", bukan masa tamat), contoh app ditutup. Tak sambung lagi selepas ni.
void rangkaian_tutup();

Keadaan keadaan();
const char *nama_keadaan(Keadaan k);
const TetapanServer &tetapan();
uint32_t versi_tetapan();  // naik setiap InitGame: game_mobile pakai tetapan sekali setiap versi
uint8_t jam_dunia();
uint8_t minit_dunia();
bool tahan_masa();  // SA-MP: jam dunia tak bergerak (ditetapkan server)
const Pemain &pemain(int id);
int bilangan_pemain();  // termasuk diri sendiri bila tersambung

// Teks satu baris untuk status 2D ("tersambung: <server> (id 3, 2 pemain)"), ASCII.
void teks_status(char *keluar, unsigned saiz);

// UI mcui: hantar semula keadaan penuh (mcui "ready"), papan skor dibuka/ditutup (sb_open / sb_close).
void ui_keadaan();
void papan_skor(bool buka);
}  // namespace mcsamp
