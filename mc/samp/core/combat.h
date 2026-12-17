// mc/samp/core/combat.h - S9 senjata + mati (teras, tiada kod GTA)
#pragma once

#include "game.h"

#include <cstdint>

class RakClientInterface;
struct Packet;

namespace mcsamp
{
void register_combat_rpcs(RakClientInterface *k);  // S9a: RPC 79 CreateExplosion, 104 EnableStuntBonusForPlayer

// ---- S9b peluru + rosak + friendly fire
bool combat_packet(Packet *p);  // 206 peluru pemain lain dari server; true = paket diurus di sini
void combat_reset();            // InitGame / putus: pasukan sendiri NO_TEAM, kiraan log
// Pasukan pemain sendiri dari SetPlayerTeam diri sendiri (RPC 69, macam client lama: open.mp hantar ke pemain tu juga
// setiap kali pasukan berubah, termasuk pasukan kelas masa RequestClass dan SetSpawnInfo). 255 = NO_TEAM.
void combat_local_team(uint8_t team, const char *from);
// Jambatan, pintu #37 / #39: tembakan pemain sendiri kena sesuatu (atau tak kena apa-apa) -> paket 206 ke server
void combat_local_bullet(const Bullet &b);
// Jambatan, pintu #38: rosak dikira GTA. taking = kita mangsa (other = penyerang, 0xFFFF tiada), lain = kita cederakan
// pemain lain other. amount = rosak SA-MP (mentah GTA x 0.33), bodypart = jenis bahagian ped GTA (3..9 sama dengan
// SA-MP). true = disekat (pasukan sama, friendly fire): tiada RPC, GTA tak tolak nyawa.
bool combat_local_damage(bool taking, uint16_t other, float amount, uint32_t weapon, uint32_t bodypart);
// S9e jambatan: true = peluru pemain other tak boleh kena kenderaan yang kita naik (EnableVehicleFriendlyFire +
// pasukan sama)
bool combat_vehicle_blocked(uint16_t other);
}  // namespace mcsamp
