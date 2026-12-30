// C++, source/samp/core/actors.h, semua platform (tiada kod GTA)
// S18a aktor (CreateActor): orang yang server letak dalam dunia (penjaga kedai, orang duduk). RPC 171 tunjuk, 172 sorok,
// 173 / 174 animasi, 175 arah, 176 kedudukan, 178 nyawa; tembakan / tumbukan kita pada dia = RPC 177
// (OnPlayerGiveDamageActor), nyawa dia hanya server yang tukar.
#pragma once

#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
constexpr int ActorIds = 1000;  // MAX_ACTORS 0.3.7
void register_actor_rpcs(RakClientInterface *k);
void actors_process();  // setiap frame selagi tersambung: aktor yang menunggu tempat dalam GTA, tanah di bawah dia
void actors_reset();    // putus / gmx: semua aktor dibuang
bool actor_created(uint16_t id);  // ped dia wujud dalam GTA
// Jambatan, pintu #38: kita cederakan aktor id. amount = rosak mentah GTA (bukan x 0.33 macam pemain: SA-MP PC sama),
// bodypart = jenis bahagian ped GTA
void actor_local_damage(uint16_t id, float amount, uint32_t weapon, uint32_t bodypart);
}  // namespace mcsamp
