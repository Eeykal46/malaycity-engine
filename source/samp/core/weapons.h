// C++, source/samp/core/weapons.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S5c aim + senjata (docs/SAMP_FASA.md S5): senjata pemain sendiri dari server (RPC 22 GivePlayerWeapon, 21
// ResetPlayerWeapons, 67 SetPlayerArmedWeapon, 145 SetPlayerAmmo; asalnya S9, dipindah supaya aim boleh diuji), aim
// pemain sendiri ke server (paket 203) + senarai senjata (paket 204), aim pemain lain (203 dari server) jadi senjata di
// tangan, bidik ke arah aim dan kilat + bunyi tembakan. Peluru + damage pemain lain = S9 (bullet sync 206). Tiada kod
// GTA: kerja dalam game lewat game.h. Thread game sahaja.
#pragma once
#include <cstdint>

class RakClientInterface;
struct Packet;

namespace mcsamp
{
struct OnFoot;

void register_weapon_rpcs(RakClientInterface *k);  // network.cpp, sekali bila RakClient dicipta
// Pemain sendiri hidup atas kaki, setiap frame: aim 203 (client R5: 100 ms bila bidik / tembak, 1000 ms lain) dan
// senarai senjata 204 (client R5: semak setiap 100 ms atau bila sasaran berubah, slot yang berubah sahaja).
void weapons_send(uint32_t now);
// S9h: pemandu kenderaan turret (R5 SendInCarFullSyncData: HasTurret = aim setiap kitaran sync 200): aim 203 sekarang
void weapons_send_aim_now(uint32_t now);
bool weapons_packet(Packet *p);  // 203 dari server (aim pemain lain); true = diurus di sini
bool remote_aim_front(uint16_t id, float front[3], uint32_t fresh_ms = 0);  // arah kamera pemain lain dari 203 terakhir (unit); false = belum ada; fresh_ms: 203 mesti sebaru ni (0 = umur tak kira)
// Setiap frame untuk pemain lain dalam strim yang ada sync: senjata di tangan ikut bait senjata 207, bidik bila
// kekunci AIM / mod kamera bidik dalam aim 203, tembak (visual) bila kekunci FIRE.
void remote_weapon_process(uint16_t id, const OnFoot &d);
// S8d: penumpang sync 211: senjata + drive-by (bit 6) + FIRE
void remote_weapon_passenger(uint16_t id, uint8_t weapon, bool driveby, bool firing);
// S9d: pemandu sync 200: senjata di tangan + drive-by pemandu (SMG + KEY_LOOK_LEFT / KEY_LOOK_RIGHT, KEY_FIRE tembak)
void remote_weapon_driver(uint16_t id, uint8_t weapon, uint16_t keys);
void remote_weapon_reset(uint16_t id);  // stream out / keluar server
void weapons_reset();                   // putus / gmx: aim + senjata yang dihantar dilupakan

// Jadual senjata SA-MP (0..46, open.mp WeaponInfo): senjata api boleh bidik + kilat (22..38), skil (WEAPONSKILL_*)
bool weapon_is_firearm(uint8_t weapon);
bool weapon_is_melee(uint8_t weapon);    // S9d: 0..15 (tangan, buku lima, kayu, pisau, katana, gergaji, hadiah)
bool weapon_is_driveby(uint8_t weapon);  // S9d: SMG drive-by pemandu (slot SMG GTA: Uzi 28, MP5 29, Tec-9 32)
bool weapon_is_throwable(uint8_t weapon);  // S9f: baling (bom tangan 16, gas 17, molotov 18, satchel 39)
bool weapon_is_area(uint8_t weapon);       // S9f: senjata kawasan (flamethrower 37, spray 41, pemadam api 42)
int weapon_skill_type(uint8_t weapon);  // -1 = tiada skil
}  // namespace mcsamp
