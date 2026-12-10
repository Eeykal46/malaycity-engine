// C++, mc/samp/core/rangkaian_dalam.h, semua platform.
// Dalaman teras SA-MP: RakClient untuk fail teras lain yang urus RPC sendiri (pemain_saya.cpp). Bukan untuk
// game_mobile atau platform (header ni bawa RakNet).
#pragma once

#include "BitStream.h"
#include "NetworkTypes.h"
#include "PacketPriority.h"
#include "RakClientInterface.h"
#include "SAMP/SAMPRPC.h"

// Bitstream baca untuk satu RPC server -> client (data RPC, tanpa salin).
#define BACA_RPC(r) RakNet::BitStream bs((r)->input, ((r)->numberOfBitsOfData + 7) / 8, false)

namespace mcsamp
{
// RakClient bila server ditetapkan (S1), atau nullptr.
RakClientInterface *klien();

// Hantar RPC client -> server (HIGH_PRIORITY, saluran 0, macam client lama). false kalau tiada RakClient.
bool hantar_rpc(int *id, RakNet::BitStream &bs, PacketReliability kebolehpercayaan);

// Daftar RPC pemain sendiri (pemain_saya.cpp). Dipanggil sekali bila RakClient dicipta.
void daftar_rpc_pemain(RakClientInterface *k);
}  // namespace mcsamp
