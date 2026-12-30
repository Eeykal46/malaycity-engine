// C++, source/samp/core/remote_players.h, semua platform (tiada kod GTA)
// S3: pemain lain (strim masuk/keluar, nama, warna, pasukan, nametag, sync on-foot 207, blip 208).
// Ped pemain lain dicipta dan digerak oleh jambatan game (game.h remote_*).
#pragma once

#include <cstddef>
#include <cstdint>

struct Packet;
class RakClientInterface;

namespace mcsamp
{
void register_remote_rpcs(RakClientInterface *k);
bool remote_players_packet(Packet *p);  // 207 + 208; true = paket diurus di sini
void remote_players_process();          // setiap frame bila tersambung: gerak ped pemain lain
void remote_players_reset();            // putus / gmx: buang semua ped pemain lain
void remote_player_quit(uint16_t id);   // ServerQuit
int remote_streamed_count();
bool remote_streamed(uint16_t id);
bool remote_dead(uint16_t id);  // S16b: mati (RPC 166) sampai strim semula masa spawn
void remote_skin_rpc(uint16_t id, int32_t skin);  // RPC 153 untuk pemain lain (local_player.cpp)
void remote_health_sync(uint16_t id, uint8_t health, uint8_t armour);  // S6b: nyawa dari sync 200 / 211 (nametag)
// S19a: sync 207 / 200 / 211 sampai; moving = laju dalam sync bukan sifar
void remote_synced(uint16_t id, bool moving);
// Berhenti hantar sync = jeda / AFK (SA-MP PC): lebih 3 saat, atau 1.5 saat kalau tengah bergerak
bool remote_idle(uint16_t id);
void remote_name(uint16_t id, char *out, size_t size);  // S9a: nama ASCII pemain (log pembunuh)
uint8_t remote_team(uint16_t id);  // S9b: pasukan pemain (RPC 32 / 69), 255 = NO_TEAM (friendly fire)

// S3 nametag: data untuk lukisan (gaya dipilih user, kod lukis dalam jambatan game)
struct TagInfo
{
    bool show = false;      // ShowPlayerNameTagForPlayer + tetapan server
    float health = 0.0f;    // 0-100 dari sync
    float armour = 0.0f;
};
TagInfo remote_tag(uint16_t id);
int32_t virtual_world();
}  // namespace mcsamp
