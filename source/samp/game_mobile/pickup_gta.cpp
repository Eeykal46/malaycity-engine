// C++, source/samp/game_mobile/pickup_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S14a jambatan pickup (game.h pickup_*): CPickups GTA dipanggil ikut nama, macam arahan skrip 0213 CREATE_PICKUP /
// 0214 HAS_PICKUP_BEEN_COLLECTED / 0215 REMOVE_PICKUP yang SA-MP PC guna. Pickup GTA cuma ada objek bila kamera
// < 100 m, dan GTA semak sentuhan pemain setiap 6 frame. Pickup yang GTA buat sendiri dimatikan bila SA-MP ON: IPL
// (pintu #15), rumah berperabot (#52, #53: juga buang pickup server 50 m di situ), senjata pemain lain yang mati
// (remote_create bDoesntDropWeaponsWhenDead).
#include "../core/game.h"
#include "../core/pickups.h"

#include "mc_samp.h"

#include "Code/Control/pickups.h"
#include "Code/Core/World.h"

namespace mcsamp
{
namespace game
{
int pickup_create(int32_t model, int32_t type, const float pos[3])
{
    // GenerateNewOne ambil slot pickup jenis 4 / 5 / 8 yang lain bila penuh: pickup server tak boleh saling ganti
    int slot = 0;
    while (slot < NUMPICKUPS && CPickups::aPickUps[slot].Type != CPickup::PICKUP_NONE)
        slot++;
    if (slot == NUMPICKUPS)
        return -1;
    CVector at(pos[0], pos[1], pos[2]);
    if (at.z <= -100.0f)
        at.z = CWorld::FindGroundZForCoord(at.x, at.y) + 0.5f;  // 0213
    return CPickups::GenerateNewOne(at, model, (UInt8)type, 0, 0, false, NULL);
}

void pickup_destroy(int handle)
{
    CPickups::RemovePickUp(handle);  // GTA dah buang sendiri (jenis sekali) = slot itu nombor lain, tiada apa jadi
}

bool pickup_collected(int handle)
{
    return CPickups::IsPickUpPickedUp(handle);
}
}  // namespace game
}  // namespace mcsamp

// Pintu #50 (CPickup::Update): index = slot CPickups::aPickUps
extern "C" void mc_samp_pickup_touched(int index)
{
    if (mc_samp_active())
        mcsamp::pickup_touched(CPickups::GetUniquePickupIndex(index));
}
