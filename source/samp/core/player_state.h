// C++, source/samp/core/player_state.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S5a keadaan pemain dari server (docs/SAMP_FASA.md S5): wang (RPC 18, 20), bintang wanted (133), mabuk (35), graviti
// (146 + InitGame), laju (90), skil senjata (34 + StreamIn), gaya lawan (89 + StreamIn), animasi (86, 87). Tiada kod
// GTA: kerja dalam game lewat game.h. Thread game sahaja.
#pragma once
#include <cstdint>

class RakClientInterface;
namespace RakNet
{
class BitStream;
}

namespace mcsamp
{
void register_state_rpcs(RakClientInterface *k);  // network.cpp, sekali bila RakClient dicipta

// Setiap frame bila tersambung (local_player_process): mabuk turun 1 setiap frame + kesan, animasi yang menunggu
// pustaka dimuat.
void player_state_process();
void player_state_connected();     // InitGame: graviti server
void player_state_disconnected();  // keluar dari Tersambung: semua kembali asal (graviti 0.008, tiada mabuk/wanted)

// Pintu HUD bintang (WidgetPlayerInfo::DrawWanted): tahap wanted server 0..6 (SA-MP: paparan sahaja, polis GTA tak
// dipanggil).
uint8_t wanted_level();
// Paket 205: tahap mabuk SA-MP 0..50000 (bukan nilai kesan GTA). Server kira FPS dari beza ni.
int32_t drunk_level();
void drunk_reset();  // mati: tahap mabuk 0 (SA-MP PC)

// S3 StreamIn (remote_players.cpp): skil senjata 11 jenis + gaya lawan pemain lain. Skil disimpan untuk aim/senjata
// pemain lain (S5c); gaya terus dipakai pada ped.
void remote_state_stream_in(uint16_t id, const uint16_t skills[11], uint8_t style);
void remote_state_stream_out(uint16_t id);  // animasi yang menunggu untuk ped ni dibatal
uint16_t remote_skill(uint16_t id, int type);

// S5b (special_action.cpp): main animasi dengan laluan sama RPC 86 (pustaka dimuat dulu, had 5 s). who = LocalPed, id
// pemain lain, atau ActorPeds + id aktor (S18a). why = sebab dalam log ("dance", "network sync", ...).
namespace game
{
struct Animation;
}
void play_animation(int32_t who, const game::Animation &a, const char *why);
bool animation_pending(int32_t who);  // animasi untuk who masih menunggu pustaka
void cancel_animation(int32_t who);     // yang masih menunggu pustaka dibatal
// S18a: bahagian yang sama dalam RPC 86 dan 173 (pustaka .. masa) selepas id. false = tak sah / pustaka SEX (sebab dalam
// log, what = nama fungsi server)
bool read_animation(RakNet::BitStream &bs, const char *what, uint16_t id, game::Animation &a);
void add_drunk(int32_t amount);         // minum bir / wain: tahap mabuk SA-MP naik (client lama + 1250)
}  // namespace mcsamp
