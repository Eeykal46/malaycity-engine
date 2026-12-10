// C++, mc/samp/core/game.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Jambatan teras SA-MP -> game untuk pemain sendiri dan kamera (fasa S2). Teras (mc/samp/core, tiada kod GTA) panggil
// fungsi di sini; mc/samp/game_mobile/player_gta.cpp tulis untuk GTA mudah alih (panggil GTA ikut nama, tiada hook),
// tools/net_test/fake_game.cpp untuk ujian CI tanpa GTA. Thread game sahaja. Semua fungsi selamat bila ped
// pemain belum wujud (tiada apa-apa / nilai neutral).
#pragma once

#include <cstdint>

namespace mcsamp
{
// PLAYER_SPAWN_INFO 0.3.7 (RPC 128 jawapan, RPC 68): pasukan, skin, kedudukan + sudut (darjah), 3 senjata + peluru.
struct SpawnInfo
{
    uint8_t team = 255;
    int32_t skin = 0;
    uint8_t unknown = 0;  // bait tak diketahui dalam protokol (open.mp Unknown1)
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float angle = 0.0f;
    int32_t weapons[3] = {-1, -1, -1};
    int32_t ammo[3] = {0, 0, 0};
};

namespace game
{
// --- keadaan ---
bool ped_exists();           // ped pemain sudah dicipta (main.scm SA-MP)
bool ped_dead();          // health <= 0 atau sedang mati / dah mati (client lama CPlayerPed::IsDead)
bool ped_dying();   // GTA masih jalankan aliran mati (animasi mati, "wasted", pudar): belum hidup semula
float ped_health();
uint8_t interior();       // kawasan dalaman sekarang (0 = dunia luar)
uint8_t death_reason();     // RPC 53: 53 lemas, 54 jatuh/langgar, 255 lain (pembunuh + senjata pemain lain: S9)

// --- skrin muat (client lama CNetGame::ProcessLoadingScreen, bila tak tersambung) ---
bool loading_screen_begin();   // sekali: HUD sorok, interior 0, ped disimpan + dibekukan. false = ped belum ada
void loading_screen();        // setiap frame: kamera tetap atas Los Santos

// --- pemain sendiri ---
void class_selection();       // client lama HandleClassSelection: keadaan awal, health 100, tak boleh kawal, HUD sorok
bool spawn(const SpawnInfo &s, bool first);  // client lama CLocalPlayer::Spawn bahagian game
void set_position(float x, float y, float z);      // RPC 12
void set_position_find_z(float x, float y, float z);  // RPC 13: tanah di bawah (x, y, z) + 1.5
void angle(float degrees);                       // RPC 19
void skin(int32_t model);                       // RPC 153 + kelas + spawn (ditangguh bila dalam kenderaan / mati)
void interior(uint8_t id);                      // RPC 156
void set_controllable(bool enabled);                         // RPC 15
void health(float h);                           // RPC 14
void armour(float a);                           // RPC 66
void clear_weapons();                          // pilih kelas (client lama HandleClassSelectionOutcome)
void kill();                                   // health 0: GTA jalankan aliran mati
void play_sound(int id);                             // bunyi sekali di ped (pilih kelas: 1052 / 1053)

// --- kamera (RPC 157, 158, 162) ---
void camera_position(float x, float y, float z);
void camera_look_at(float x, float y, float z, uint8_t type);  // jenis 1 gerak, 2 potong
void camera_behind();

// Setiap frame bila tersambung: kerja tertangguh (skin selepas keluar kenderaan / hidup semula).
void process();
}  // namespace game
}  // namespace mcsamp
