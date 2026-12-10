// C++, mc/samp/core/game.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Jambatan teras SA-MP -> game untuk pemain sendiri dan kamera (fasa S2). Teras (mc/samp/core, tiada kod GTA) panggil
// fungsi di sini; mc/samp/game_mobile/pemain_gta.cpp tulis untuk GTA mudah alih (panggil GTA ikut nama, tiada hook),
// tools/uji_rangkaian/game_palsu.cpp untuk ujian CI tanpa GTA. Thread game sahaja. Semua fungsi selamat bila ped
// pemain belum wujud (tiada apa-apa / nilai neutral).
#pragma once

#include <cstdint>

namespace mcsamp
{
// PLAYER_SPAWN_INFO 0.3.7 (RPC 128 jawapan, RPC 68): pasukan, skin, kedudukan + sudut (darjah), 3 senjata + peluru.
struct InfoSpawn
{
    uint8_t pasukan = 255;
    int32_t skin = 0;
    uint8_t lain = 0;  // bait tak diketahui dalam protokol (open.mp Unknown1)
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float sudut = 0.0f;
    int32_t senjata[3] = {-1, -1, -1};
    int32_t peluru[3] = {0, 0, 0};
};

namespace game
{
// --- keadaan ---
bool ped_ada();           // ped pemain sudah dicipta (main.scm SA-MP)
bool ped_mati();          // health <= 0 atau sedang mati / dah mati (client lama CPlayerPed::IsDead)
bool ped_sedang_mati();   // GTA masih jalankan aliran mati (animasi mati, "wasted", pudar): belum hidup semula
float ped_health();
uint8_t interior();       // kawasan dalaman sekarang (0 = dunia luar)
uint8_t sebab_mati();     // RPC 53: 53 lemas, 54 jatuh/langgar, 255 lain (pembunuh + senjata pemain lain: S9)

// --- skrin muat (client lama CNetGame::ProcessLoadingScreen, bila tak tersambung) ---
bool skrin_muat_mula();   // sekali: HUD sorok, interior 0, ped disimpan + dibekukan. false = ped belum ada
void skrin_muat();        // setiap frame: kamera tetap atas Los Santos

// --- pemain sendiri ---
void pilih_kelas();       // client lama HandleClassSelection: keadaan awal, health 100, tak boleh kawal, HUD sorok
bool spawn(const InfoSpawn &s, bool pertama);  // client lama CLocalPlayer::Spawn bahagian game
void kedudukan(float x, float y, float z);      // RPC 12
void kedudukan_cari_z(float x, float y, float z);  // RPC 13: tanah di bawah (x, y, z) + 1.5
void sudut(float darjah);                       // RPC 19
void skin(int32_t model);                       // RPC 153 + kelas + spawn (ditangguh bila dalam kenderaan / mati)
void interior(uint8_t id);                      // RPC 156
void kawal(bool boleh);                         // RPC 15
void health(float h);                           // RPC 14
void armour(float a);                           // RPC 66
void kosong_senjata();                          // pilih kelas (client lama HandleClassSelectionOutcome)
void bunuh();                                   // health 0: GTA jalankan aliran mati
void bunyi(int id);                             // bunyi sekali di ped (pilih kelas: 1052 / 1053)

// --- kamera (RPC 157, 158, 162) ---
void kamera_kedudukan(float x, float y, float z);
void kamera_pandang(float x, float y, float z, uint8_t jenis);  // jenis 1 gerak, 2 potong
void kamera_belakang();

// Setiap frame bila tersambung: kerja tertangguh (skin selepas keluar kenderaan / hidup semula).
void proses();
}  // namespace game
}  // namespace mcsamp
