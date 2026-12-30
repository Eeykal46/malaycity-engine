// C++, source/samp/core/network_internal.h, semua platform.
// Dalaman teras SA-MP: RakClient untuk fail teras lain yang urus RPC sendiri (local_player.cpp). Bukan untuk
// game_mobile atau platform (header ni bawa RakNet).
#pragma once

#include "BitStream.h"
#include "NetworkTypes.h"
#include "PacketPriority.h"
#include "RakClientInterface.h"
#include "SAMP/SAMPRPC.h"

// Bitstream baca untuk satu RPC server -> client (data RPC, tanpa salin).
#define READ_RPC(r) RakNet::BitStream bs((r)->input, ((r)->numberOfBitsOfData + 7) / 8, false)

namespace mcsamp
{
// RakClient bila server ditetapkan (S1), atau nullptr.
RakClientInterface *client();

// Hantar RPC client -> server (HIGH_PRIORITY, saluran 0, macam client lama). false kalau tiada RakClient.
bool send_rpc(int *id, RakNet::BitStream &bs, PacketReliability reliability);

// Hantar paket client -> server (HIGH_PRIORITY). Semua paket lalu sini, bukan client()->Send: lepas app ditinggalkan, sync
// dibuang dan yang RELIABLE ditahan sampai server terbukti masih kenal kita (network.cpp AwayMs).
bool send_packet(RakNet::BitStream &bs, PacketReliability reliability, char channel);

// Daftar RPC pemain sendiri (local_player.cpp). Dipanggil sekali bila RakClient dicipta.
void register_player_rpcs(RakClientInterface *k);
struct Player;
Player *player_slot(int id);  // S3: nama + warna pemain diubah oleh RPC 11 / 72 (null = id luar julat)
}  // namespace mcsamp
