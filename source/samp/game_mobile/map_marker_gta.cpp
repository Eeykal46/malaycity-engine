// C++, source/samp/game_mobile/map_marker_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S14b + S14c jambatan checkpoint, penanda radar dan peta (game.h checkpoint_draw .. ground_height). Sama arahan skrip
// macam SA-MP PC, dipanggil terus: silinder LOCATE_CHAR_ANY_MEANS_3D (CTheScripts::HighlightImportantArea), checkpoint
// lumba 06D5 / 06D6, blip 04CE / 02A8 / 0570 / 02A7 + 0165 warna + 0168 saiz. Radar GTA mobile ada 250 slot (statik):
// bila penuh, blip pemain di luar strim dikorbankan untuk penanda server (remote_give_up_marker).
#include "../core/game.h"
#include "../core/map_markers.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Control/script.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/FrontEnd/Radar.h"

namespace
{
const char CheckpointArea = 0;  // alamatnya = id silinder (GTA guna alamat skrip)
Char BlipOwner[] = "SAMP";

CVector vec(const float v[3])
{
    return CVector(v[0], v[1], v[2]);
}

int32 add_blip(const CVector &at, bool short_range, bool contact)
{
    const eBlipType type = contact ? BLIPTYPE_CONTACT : BLIPTYPE_COORDS;
    return short_range ? CRadar::SetShortRangeCoordBlip(type, at, BLIP_COLOUR_DESTINATION, BLIPDISPLAY_BOTH, BlipOwner)
                       : CRadar::SetCoordBlip(type, at, BLIP_COLOUR_DESTINATION, BLIPDISPLAY_BOTH, BlipOwner);
}
}  // namespace

namespace mcsamp
{
namespace game
{
void checkpoint_draw(const float pos[3], float size)
{
    // sama masa skrip GTA jalan: semasa jeda penanda 3D tak dikemas kini, panggilan setiap frame habiskan 32 slotnya
    if (!FindPlayerPed(-1) || CTimer::m_UserPause || CTimer::m_CodePause)
        return;
    CTheScripts::HighlightImportantArea((u_native)&CheckpointArea, pos[0] - size, pos[1] - size, pos[0] + size,
                                        pos[1] + size, pos[2]);
}

int race_checkpoint_create(int type, const float pos[3], const float next[3], float size)
{
    return CTheScripts::AddScriptCheckpoint(pos[0], pos[1], pos[2], next[0], next[1], next[2], size, type);
}

void race_checkpoint_destroy(int handle)
{
    CTheScripts::RemoveScriptCheckpoint(handle);
}

int radar_icon_create(const float pos[3], int sprite, uint32_t rgba, int scale, bool short_range, bool contact)
{
    CVector at = vec(pos);
    if (at.z <= -100.0f)
        at.z = CWorld::FindGroundZForCoord(at.x, at.y);  // 04CE / 02A7
    int32 blip = add_blip(at, short_range, contact);
    if (blip == -1 && remote_give_up_marker())
        blip = add_blip(at, short_range, contact);
    if (blip == -1)
        return -1;
    CRadar::SetBlipSprite(blip, sprite);
    if (sprite == RADAR_SPRITE_NONE)
    {
        // nilai 0-8 = nombor warna HUD GTA, bukan RGBA
        CRadar::ChangeBlipColour(blip, rgba > BLIP_COLOUR_DESTINATION ? rgba : BLIP_COLOUR_DESTINATION + 1);
        CRadar::ChangeBlipScale(blip, scale);
    }
    return blip;
}

void radar_icon_destroy(int icon)
{
    CRadar::ClearBlip(icon);
}

float ground_height(float x, float y)
{
    return CWorld::FindGroundZForCoord(x, y);
}
}  // namespace game
}  // namespace mcsamp

// Pintu #51 (PlaceRedMarker peta jeda GTA)
extern "C" void mc_samp_map_click(float x, float y)
{
    if (mc_samp_active())
        mcsamp::map_clicked(x, y);
}
