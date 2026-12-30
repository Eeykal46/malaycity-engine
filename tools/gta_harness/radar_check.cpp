// C++, tools/gta_harness/radar_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Laporan user 24 Dis 2026 "radar player tak ikut color": titik pemain lain pada radar + peta atas kod GTA SEBENAR
// (remote_gta.cpp, map_marker_gta.cpp, Radar.cpp). GTA abaikan warna yang diberi masa titik dicipta: semua pemain kuning /
// merah. Diuji apa yang betul-betul dilukis (warna, saiz, segi tiga atas / bawah). Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/people.h"

#include "source/samp/core/game.h"
#include "source/samp/core/network.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/FrontEnd/MobileMenu.h"
#include "Code/FrontEnd/Radar.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/Renderer/sprite2d.h"

#include <vector>

namespace game = mcsamp::game;

static mcsamp::ServerSettings Server;

namespace mcsamp
{
const ServerSettings &settings()
{
    return Server;
}
const Player &player(int)
{
    static Player p;
    return p;
}
namespace game
{
void head_look_local(uint32)  // ped ujian tiada rangka
{
}
}  // namespace game
}  // namespace mcsamp
static bool SampOn = true;
extern "C" int mc_samp_active(void)
{
    return SampOn;
}

// ---- apa yang GTA lukis
struct Shape
{
    uint32 rgba;
    int corners;
    float width;
};
static std::vector<Shape> Drawn;

static uint32 rgba_of(const CRGBA &c)
{
    return (uint32)c.red << 24 | (uint32)c.green << 16 | (uint32)c.blue << 8 | c.alpha;
}

void CSprite2d::DrawRect(const CRect &r, const CRGBA &c)
{
    Drawn.push_back({rgba_of(c), 4, std::fabs(r.right - r.left)});
}

void CSprite2d::Draw2DPolygon(float x1, float, float x2, float, float x3, float, float, float, const CRGBA &c)
{
    Drawn.push_back({rgba_of(c), 3, std::max(std::max(x1, x2), x3) - std::min(std::min(x1, x2), x3)});
}

static int Rings;  // bulatan merah yang mengembang keliling titik, peta menu jeda GTA mobile sahaja
void CSprite2d::Draw(const CRect &, const CRGBA &c)
{
    Rings += rgba_of(c) == 0xFF000064;
}

void CSprite2d::Draw(float, float, float, float, float, float, float, float, const CRGBA &)  // anak panah "anda di sini"
{
}

void CSprite2d::SetTexture(char *)  // tiada tekstur + enjin lukisan di sini
{
}

RwBool RwRenderStateSet(RwRenderState, void *)
{
    return TRUE;
}

static std::vector<int> traces()
{
    std::vector<int> all;
    for (int i = 0; i < 250; ++i)
        if (CRadar::ms_RadarTrace[i].bTrackingBlip)
            all.push_back(i);
    return all;
}

// titik di dalam (bingkai hitam dilukis dulu)
static Shape draw(int trace)
{
    Drawn.clear();
    if (CRadar::ms_RadarTrace[trace].BlipType == BLIPTYPE_CHAR)
        CRadar::DrawEntityBlip(trace, false, 255, -1.0f);
    else
        CRadar::DrawCoordBlip(trace, false, 255, -1.0f);
    return Drawn.size() == 2 && Drawn[0].rgba >> 8 == 0 ? Drawn[1] : Shape{0, 0, 0.0f};
}

static Shape only()
{
    const std::vector<int> all = traces();
    return all.size() == 1 ? draw(all[0]) : Shape{0, 0, 0.0f};
}

static mcsamp::RemoteInfo person(uint16_t id, uint32_t color, float x, float z = 21.0f)
{
    mcsamp::RemoteInfo r;
    r.id = id;
    r.skin = 7;
    r.x = x;
    r.y = 100.0f;
    r.z = z;
    r.color = color;
    return r;
}

static void frame()
{
    CTimer::m_snTimeInMilliseconds += 16;
    CTimer::m_FrameCounter++;
    game::remote_process();
}

static void near_players()
{
    printf("---- players in the stream zone\n");
    check(game::remote_create(person(1, 0xFF8800FF, 105.0f)), "player created");
    Shape s = only();
    check(s.rgba == 0xFF8800FF && s.corners == 4, "his SA-MP colour is drawn (%08X)", s.rgba);
    const float near_size = s.width;
    game::remote_color(1, 0x33AA33FF);
    check(only().rgba == 0x33AA33FF, "SetPlayerColor: new colour");
    game::remote_color(1, 0xFFFFFF20);
    check(only().rgba == 0xFFFFFF20, "almost transparent colour (hidden from the other team): drawn like that");
    game::remote_color(1, 0xFF0000FF & 0xFFFFFF00);
    check(traces().empty(), "alpha 0: no marker");
    game::remote_color(1, 0xFF0000FF);
    check(only().rgba == 0xFF0000FF, "back again");
    game::remote_create(person(1, 0x0000FFFF, 105.0f, 40.0f));
    s = only();
    check(s.rgba == 0x0000FFFF && s.corners == 3, "19 m above me: a triangle in his colour");
    game::remote_destroy(1);
    check(traces().empty(), "he leaves: marker gone");

    printf("---- players outside the stream zone (packet 208)\n");
    game::remote_marker(5, true, 900.0f, 100.0f, 21.0f, 0x3366FFFF);
    s = only();
    check(s.rgba == 0x3366FFFF && s.corners == 4, "his colour (%08X)", s.rgba);
    check(s.width > 0.0f && s.width < near_size, "smaller than a near player (%.1f, near %.1f)", s.width, near_size);
    game::remote_marker(5, true, 910.0f, 100.0f, 21.0f, 0x3366FFFF);
    check(only().rgba == 0x3366FFFF, "next packet: still one marker in his colour");
    game::remote_color(5, 0xFFFF00FF);
    check(only().rgba == 0xFFFF00FF, "SetPlayerColor changes it before the next packet");
    game::remote_marker(5, false, 0, 0, 0, 0);
    check(traces().empty(), "gone");
    Server.player_markers = 0;
    game::remote_marker(5, true, 900.0f, 100.0f, 21.0f, 0x3366FFFF);
    game::remote_create(person(1, 0xFF8800FF, 105.0f));
    check(traces().empty(), "ShowPlayerMarkers(0): nobody");
    Server.player_markers = 1;
    game::remote_destroy(1);
}

static void full_radar()
{
    printf("---- 250 markers used\n");
    std::vector<int> icons;
    for (int i = 0; i < 250; ++i)
        icons.push_back(CRadar::SetCoordBlip(BLIPTYPE_COORDS, CVector(0.0f, 0.0f, 0.0f), 0, BLIPDISPLAY_BLIPONLY, NULL));
    game::remote_marker(6, true, 900.0f, 100.0f, 21.0f, 0x3366FFFF);
    check(game::remote_create(person(2, 0xFF8800FF, 105.0f)) && traces().size() == 250, "no room: player without a marker, no crash");
    for (int i = 1; i < 250; ++i)
        CRadar::ClearBlip(icons[i]);
    game::remote_color(2, 0xFF8800FF);
    CRadar::ClearBlip(icons[0]);
    check(only().rgba == 0xFF8800FF, "room again: his marker comes with the next colour");
    game::remote_destroy(2);
    check(traces().empty(), "all gone");
}

static void map_open()
{
    printf("---- markers made while the pause map is open\n");
    game::remote_create(person(3, 0xFF8800FF, 105.0f));
    const float size = only().width;
    game::remote_destroy(3);
    frame();
    gMobileMenu.DisplayingMap = true;
    frame();
    game::remote_create(person(3, 0xFF8800FF, 105.0f));
    game::remote_marker(4, true, 900.0f, 100.0f, 21.0f, 0x3366FFFF);
    frame();
    check(CRadar::ms_RadarTrace[traces()[0]].nBlipScale == 1, "GTA draws them small on the map");
    // MobileMenuMap.cpp: DrawBlips(0..1), saiz bulatan. SA-MP PC tiada bulatan (laporan user 25 Dis 2026)
    Rings = 0;
    Drawn.clear();
    CRadar::DrawBlips(0.5f);
    check(Rings == 0 && Drawn.size() >= 4, "the map draws the players (%d shapes) without pulsing rings", (int)Drawn.size());
    SampOn = false;
    CRadar::DrawBlips(0.5f);
    SampOn = true;
    check(Rings > 0, "SA-MP off: GTA's own rings stay (%d)", Rings);
    gMobileMenu.DisplayingMap = false;
    frame();
    const std::vector<int> all = traces();
    check(all.size() == 2 && draw(all[0]).width == size && draw(all[1]).width < size, "map closed: normal size again");
    game::remote_destroy(3);
    game::remote_marker(4, false, 0, 0, 0, 0);
}

static void server_icons()
{
    printf("---- checkpoints and map icons\n");
    const float at[3] = {120.0f, 100.0f, 21.0f};
    int icon = game::radar_icon_create(at, 0, 0xAA0000FF, 3, true, false);
    check(only().rgba == 0xAA0000FF, "checkpoint: SA-MP dark red");
    game::radar_icon_destroy(icon);
    icon = game::radar_icon_create(at, 0, 0x00FFFFFF, 3, false, false);
    check(only().rgba == 0x00FFFFFF, "SetPlayerMapIcon type 0: the colour of the script");
    game::radar_icon_destroy(icon);
}

struct RadarWidget : CWidget
{
    RadarWidget() : CWidget("", WidgetPosition(50.0f, 50.0f, 40.0f, 40.0f), 0, HID_MAPPING_UNKNOWN)
    {
        m_RectScreen = CRect(10.0f, 210.0f, 210.0f, 10.0f);
        m_Color.alpha = 255;
    }
    const char *GetName() override
    {
        return "radar";
    }
};

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    Server.player_markers = 1;
    start_game();
    CRadar::Initialise();
    for (sRadarTrace &t : CRadar::ms_RadarTrace)
        t.bTrackingBlip = false;
    CTouchInterface::m_pWidgets[CTouchInterface::WIDGET_RADAR] = new RadarWidget();
    near_players();
    full_radar();
    map_open();
    server_icons();
    printf("radar_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
