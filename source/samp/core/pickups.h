// C++, source/samp/core/pickups.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC; tiada kod GTA)
// S14a pickup: PlayerCreatePickup (RPC 95: i32 id 0-4095, i32 model, i32 jenis, vec3), PlayerDestroyPickup (63: i32 id),
// OnPlayerPickUpPickup (131 ke server: i32 id). Macam SA-MP PC: pickup = pickup GTA sebenar (jenis SA-MP = jenis GTA:
// 1 kekal, 2 hilang 30 s, 3 / 4 / 5 / 8 / 19 / 22 sekali, 14 dengan kenderaan, ...), GTA yang urus putaran, cahaya, bila
// muncul semula dan beri senjata / nyawa / armor; server cuma diberitahu bila pemain menyentuhnya.
#pragma once

#include <cstddef>
#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
constexpr int PickupIds = 4096;  // MAX_PICKUPS SA-MP 0.3.7

void register_pickup_rpcs(RakClientInterface *k);
void pickups_process();  // setiap frame (pintu #1): jenis 14 (kenderaan), yang belum dapat slot GTA dicuba lagi
void pickups_reset();    // putus / gmx: semua dibuang (R5 ResetPickupPool)
size_t pickups_count();

// Jambatan (pintu #50 dalam CPickup::Update): pemain sedang menyentuh pickup GTA ni. Dipanggil berulang selagi dia
// berdiri di atasnya; server diberitahu terus, kemudian sekali setiap 2.1 s macam SA-MP PC.
void pickup_touched(int handle);
}  // namespace mcsamp
