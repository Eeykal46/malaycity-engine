// C++, source/samp/core/extension.h, semua platform.
// Tempat sistem di luar SA-MP asal (source/malaycity) menyambung ke client ni. source/samp tak pernah menyebut source/malaycity: sistem
// tu mendaftar sendiri sebelum server ditetapkan, dan tanpanya client ni SA-MP asal sahaja (tiada RPC tambahan didaftar).
#pragma once

#include <cstddef>

class RakClientInterface;

namespace mcsamp
{
// Nombor RPC untuk mesej plugin server <-> sistem kita. SA-MP 0.3.7 berhenti di 177, app Android lama memakai 220 - 249 dan 251 - 254.
const int ExtensionRpc = 250;

// Semuanya dipanggil dalam thread game
struct Extension
{
    void (*message)(const unsigned char *data, size_t size);  // satu RPC ExtensionRpc dari server
    void (*frame)();                                          // setiap frame, selepas semua mesej server dibaca
    void (*server_gone)(bool connected);                      // sambungan tiada lagi; connected = gamemode sahaja yang dimulakan semula (gmx)
    void (*menu)(bool open);                                  // menu GTA (jeda, peta): UI disorok
};
void extension_set(const Extension &extension);

// Ke server, tersusun. false = tiada sambungan
bool extension_send(const unsigned char *data, size_t size);

// Halaman sistem kita sedang memegang semua sentuhan, tetikus dan papan kekunci, macam panel mcui (mc_samp_panel_open)
void extension_holds_input(bool held);

// ---- untuk network.cpp dan samp_core.cpp
void register_extension_rpcs(RakClientInterface *client);
void extension_frame();
void extension_server_gone(bool connected);
void extension_menu(bool open);
bool extension_input_held();
}  // namespace mcsamp
