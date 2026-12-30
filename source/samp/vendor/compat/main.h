// C++, source/samp/vendor/compat/main.h, semua platform.
// Pengganti main.h client Android lama, untuk RakNet vendor SAHAJA (source/samp/vendor/raknet: RakPeer.cpp, RakClient.cpp,
// ReliabilityLayer.cpp, SocketLayer.cpp, SAMP/*.cpp). main.h lama tarik JNI, BASS dan kod game; RakNet cuma perlukan
// dua takrif SA-MP di bawah dan header standard.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>  // std::size (SAMP/samp_auth.cpp findKey)

#define RAKSAMP_CLIENT                 // RakNet edisi RakSAMP sebagai client SA-MP 0.3.7 (bukan server)
#define NETCODE_CONNCOOKIELULZ 0x6969  // kuki sambungan 0.3.7 (RakPeer.cpp, ID_OPEN_CONNECTION_COOKIE)
