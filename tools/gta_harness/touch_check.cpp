// C++, tools/gta_harness/touch_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Layout ikut skrin masing-masing (arahan user 23 Dis 2026), atas kod GTA SEBENAR: CTouchInterface::LoadFromFile membaca susun atur
// butang, pintu #150 (mc_samp_fit_button) mengeluarkan butang tepi dari takuk / pulau dinamik / kamera lubang. Petak butang dikira
// macam CWidget::Update. Fail GTA diganti baris yang ditulis di sini (nama dan format sama dengan data/TouchDefault*.cfg).
#define protected public
#define private public
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/Core/FileLoader.h"
#include "Code/Core/fileMgr.h"
#include "Code/skeleton/skeleton.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

typedef CTouchInterface T;

static int Failed, Active = 1, Lines;
static float Inset;  // bahagian lebar skrin yang tertutup di satu sisi
static int Width, Height;
static const char *const *Script;
static char Line[256];

extern "C" int mc_samp_active(void)
{
    return Active;
}
extern "C" float mc_samp_platform_side_inset(void)
{
    return Inset;
}
extern "C" void mc_samp_log(const char *format, ...)
{
    va_list a;
    va_start(a, format);
    printf("  log: ");
    vprintf(format, a);
    printf("\n");
    va_end(a);
}
unsigned int OS_ScreenGetWidth()
{
    return Width;
}
unsigned int OS_ScreenGetHeight()
{
    return Height;
}
u_native CFileMgr::OpenFile(const char *, const char *)
{
    return 1;
}
int32 CFileMgr::CloseFile(u_native)
{
    return 0;
}
char *CFileLoader::LoadLine(u_native)
{
    if (!Script[Lines])
        return NULL;
    snprintf(Line, sizeof(Line), "%s", Script[Lines++]);
    for (char *c = Line; *c; ++c)  // macam LoadLine GTA: koma jadi ruang
        if (*c == ',')
            *c = ' ';
    return Line;
}

static void check(bool ok, const char *format, ...)
{
    va_list a;
    va_start(a, format);
    printf(ok ? "PASS " : "FAIL ");
    vprintf(format, a);
    printf("\n");
    va_end(a);
    Failed += !ok;
}

static const char *const Phone[] = {
    "; Default touch controls",
    "PositionAndScale 606, 182, SCALE_MEDIUM ; WIDGET_POSITION_PHONE",
    "PositionAndScale 607, 246, SCALE_MEDIUM ; WIDGET_POSITION_ENTER_CAR",
    "PositionAndScale 607, 310, SCALE_MEDIUM ; WIDGET_POSITION_TARGETING_AND_ATTACK",
    "PositionAndScale 553, 310, SCALE_MEDIUM ; WIDGET_POSITION_VC_SHOOT",
    "PositionAndScale 31, 247, SCALE_MEDIUM ; WIDGET_POSITION_VC_SHOOT_ALT",
    "PositionAndScale 554, 246, SCALE_MEDIUM ; WIDGET_POSITION_SWAP_WEAPONS",
    "PositionAndScale 31, 170, SCALE_MEDIUM ; WIDGET_POSITION_MISSION_START_AND_MISSION_CANCEL",
    "PositionAndScale 603, 381, SCALE_LARGE ; WIDGET_POSITION_BUTTON_SPRINT_AND_SWIM",
    "PositionAndScale 614, 191, SCALE_SMALL ; WIDGET_POSITION_HORN",
    "PositionAndScale 613, 143, SCALE_SMALL ; WIDGET_POSITION_CAM_TOGGLE",
    "PositionAndScale 554, 310, SCALE_MEDIUM ; WIDGET_POSITION_CAR_SHOOT",
    "PositionAndScale 42, 310, SCALE_MEDIUM ; WIDGET_POSITION_VEHICLE_SHOOT_LEFT",
    "PositionAndScale 97, 310, SCALE_MEDIUM ; WIDGET_POSITION_VEHICLE_SHOOT_RIGHT",
    "PositionAndScale 607, 310, SCALE_MEDIUM ; WIDGET_POSITION_HANDBRAKE_AND_AIR_SHOOT",
    "PositionAndScale 554, 245, SCALE_MEDIUM ; WIDGET_POSITION_HYDRAULICS",
    "PositionAndScale 602, 380, SCALE_LARGE ; WIDGET_POSITION_ACCELERATE",
    "PositionAndScale 541, 381, SCALE_LARGE ; WIDGET_POSITION_BRAKE",
    "PositionAndScale 36, 380, SCALE_LARGE ; WIDGET_POSITION_VEHICLE_STEER_LEFT",
    "PositionAndScale 99, 381, SCALE_LARGE ; WIDGET_POSITION_VEHICLE_STEER_RIGHT",
    "PositionAndScale 535, 405, SCALE_LARGE ; WIDGET_POSITION_STORE_ACCEPT",
    "PositionAndScale 600, 405, SCALE_LARGE ; WIDGET_POSITION_STORE_CANCEL",
    "PositionAndScale 535, 405, SCALE_LARGE ; WIDGET_POSITION_STORE_BUY",
    "PositionAndScale 605, 335, SCALE_MEDIUM ; WIDGET_POSITION_PLACE_BET",
    "PositionAndScale 550, 335, SCALE_MEDIUM ; WIDGET_POSITION_REMOVE_BET",
    "PositionAndScale 30, 175, SCALE_SMALL ; WIDGET_POSITION_GAMBLING_QUIT",
    "PositionAndScale 605, 405, SCALE_MEDIUM ; WIDGET_POSITION_GAMBLING_CONTINUE",
    "PositionAndScale 610, 273, SCALE_SMALL ; WIDGET_POSITION_MINIGAME_CANCEL",
    "PositionAndScale 550, 335, SCALE_MEDIUM ; WIDGET_POSITION_BLACK_JACK_SPLIT",
    "PositionAndScale 550, 405, SCALE_MEDIUM ; WIDGET_POSITION_BLACK_JACK_DOUBLE",
    "PositionAndScale 605, 405, SCALE_MEDIUM ; WIDGET_POSITION_BLACK_JACK_HIT",
    "PositionAndScale 605, 335, SCALE_MEDIUM ; WIDGET_POSITION_BLACK_JACK_STAND",
    "PositionAndScale 555, 70, 75, 45 ; WIDGET_POSITION_PLAYER_INFO",
    "PositionAndScale 50, 70, 45, 45 ; WIDGET_POSITION_RADAR",
    "PositionAndScale 120, 348, 120, 100 ; WIDGET_POSITION_PED_MOVE",
    "PositionAndScale 550, 358, 90, 90 ; WIDGET_POSITION_SHOOT_LOOK",
    "PositionAndScale 320, 224, 320, 224 ; WIDGET_POSITION_LOOK",
    "PositionAndScale 100, 353, 47, 24 ; WIDGET_POSITION_VIDEO_POKER_HOLD_FIRST_CARD",
    NULL,
};
static const char *const Saved[] = {"PositionAndScale 20, 300, 24, 24 ; WIDGET_POSITION_TARGETING_AND_ATTACK", NULL};
static const T::WidgetPositionIDs Buttons[] = {
    T::WIDGET_POSITION_PHONE,
    T::WIDGET_POSITION_ENTER_CAR,
    T::WIDGET_POSITION_TARGETING_AND_ATTACK,
    T::WIDGET_POSITION_VC_SHOOT,
    T::WIDGET_POSITION_VC_SHOOT_ALT,
    T::WIDGET_POSITION_SWAP_WEAPONS,
    T::WIDGET_POSITION_MISSION_START_AND_MISSION_CANCEL,
    T::WIDGET_POSITION_BUTTON_SPRINT_AND_SWIM,
    T::WIDGET_POSITION_HORN,
    T::WIDGET_POSITION_CAM_TOGGLE,
    T::WIDGET_POSITION_CAR_SHOOT,
    T::WIDGET_POSITION_VEHICLE_SHOOT_LEFT,
    T::WIDGET_POSITION_VEHICLE_SHOOT_RIGHT,
    T::WIDGET_POSITION_HANDBRAKE_AND_AIR_SHOOT,
    T::WIDGET_POSITION_HYDRAULICS,
    T::WIDGET_POSITION_ACCELERATE,
    T::WIDGET_POSITION_BRAKE,
    T::WIDGET_POSITION_VEHICLE_STEER_LEFT,
    T::WIDGET_POSITION_VEHICLE_STEER_RIGHT,
    T::WIDGET_POSITION_STORE_ACCEPT,
    T::WIDGET_POSITION_STORE_CANCEL,
    T::WIDGET_POSITION_STORE_BUY,
    T::WIDGET_POSITION_PLACE_BET,
    T::WIDGET_POSITION_REMOVE_BET,
    T::WIDGET_POSITION_GAMBLING_QUIT,
    T::WIDGET_POSITION_GAMBLING_CONTINUE,
    T::WIDGET_POSITION_MINIGAME_CANCEL,
    T::WIDGET_POSITION_BLACK_JACK_SPLIT,
    T::WIDGET_POSITION_BLACK_JACK_DOUBLE,
    T::WIDGET_POSITION_BLACK_JACK_HIT,
    T::WIDGET_POSITION_BLACK_JACK_STAND,
};
static const T::WidgetPositionIDs Fixed[] = {
    T::WIDGET_POSITION_PLAYER_INFO, T::WIDGET_POSITION_RADAR, T::WIDGET_POSITION_PED_MOVE,
    T::WIDGET_POSITION_SHOOT_LOOK,  T::WIDGET_POSITION_LOOK,  T::WIDGET_POSITION_VIDEO_POKER_HOLD_FIRST_CARD,
};
static WidgetPosition Plain[138];

static void load(int width, int height, float inset, const char *const *script, bool full)
{
    Width = width, Height = height, Inset = inset, Script = script, Lines = 0;
    RsGlobal.screenWidth = width, RsGlobal.screenHeight = height;
    T::LoadFromFile(full ? "TouchDefaultPhoneWidescreen.cfg" : "Adjustable.cfg", full);
}

static bool same(const T::WidgetPositionIDs *ids, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        if (memcmp(&T::m_WidgetPosition[ids[i]], &Plain[ids[i]], sizeof(WidgetPosition)) != 0)
            return false;
    return true;
}
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

// mesin air + keluar kasino: di bawah pembuka panel kekunci kita, yang lain ketinggian GTA
static float height_of(T::WidgetPositionIDs id)
{
    return id == T::WIDGET_POSITION_MISSION_START_AND_MISSION_CANCEL || id == T::WIDGET_POSITION_GAMBLING_QUIT ? 247.0f
                                                                                                             : Plain[id].m_fOriginY;
}
static bool only_two_lower()
{
    for (T::WidgetPositionIDs id : Buttons)
    {
        const WidgetPosition &a = Plain[id], &b = T::m_WidgetPosition[id];
        if (a.m_fOriginX != b.m_fOriginX || b.m_fOriginY != height_of(id) || a.m_fScaleX != b.m_fScaleX || a.m_fScaleY != b.m_fScaleY)
            return false;
    }
    return same(Fixed, COUNT(Fixed));
}

int main()
{
    Active = 0;
    load(2532, 1170, 47.0f / 844.0f, Phone, true);
    memcpy((void *)Plain, (const void *)T::m_WidgetPosition, sizeof(Plain));
    check(Plain[T::WIDGET_POSITION_ENTER_CAR].m_fOriginX == 607.0f && fabsf(Plain[T::WIDGET_POSITION_ENTER_CAR].m_fScaleX - 20.4f) < 0.01f &&
              Plain[T::WIDGET_POSITION_GAMBLING_QUIT].m_fOriginY == 175.0f,
          "SA-MP off: GTA's own layout (enter car %.0f, half width %.1f)", Plain[T::WIDGET_POSITION_ENTER_CAR].m_fOriginX,
          Plain[T::WIDGET_POSITION_ENTER_CAR].m_fScaleX);
    Active = 1;
    load(2532, 1170, 0.0f, Phone, true);
    check(only_two_lower(), "a phone without a notch: only the vending machine and casino exit buttons move, below our key button");

    // lebar dan tepi selamat landskap Apple (titik); Android: kamera lubang 36 / 48 dp
    static const struct
    {
        const char *name;
        int w, h, side;
    } Phones[] = {{"iPhone 13 mini", 812, 375, 50},   {"iPhone X / 11 Pro", 812, 375, 44}, {"iPhone 13 / 14", 844, 390, 47},
                  {"iPhone 15 / 16", 852, 393, 59},   {"iPhone 17 Pro", 874, 402, 62},     {"iPhone XR / 11", 896, 414, 48},
                  {"iPhone Air", 912, 420, 68},       {"iPhone 14 Plus", 926, 428, 47},    {"iPhone 17 Pro Max", 956, 440, 62},
                  {"Android camera hole", 873, 393, 36}, {"Android Pixel", 915, 412, 48}};
    for (const auto &p : Phones)
    {
        load(p.w * 3, p.h * 3, (float)p.side / p.w, Phone, true);
        float room = 1e9f, moved = -1.0f;
        bool together = true;
        for (T::WidgetPositionIDs id : Buttons)
        {
            const WidgetPosition &a = Plain[id], &b = T::m_WidgetPosition[id];
            const float half = b.m_fScaleX * p.w / 640.0f, x = b.m_fOriginX * p.w / 640.0f;  // CWidget::Update
            room = fminf(room, fminf(x - half, p.w - x - half) - p.side);
            const float d = a.m_fOriginX < 320.0f ? b.m_fOriginX - a.m_fOriginX : a.m_fOriginX - b.m_fOriginX;
            if (moved < 0.0f)
                moved = d;
            together = together && fabsf(d - moved) < 0.01f && b.m_fOriginY == height_of(id) && a.m_fScaleX == b.m_fScaleX;
        }
        check(room >= 0.0f && moved > 0.0f, "%s: every button is clear of the notch (nearest %.1f points away, moved %.1f of 640)", p.name,
              (double)room, (double)moved);
        check(together, "%s: all buttons moved by the same distance, height and size as GTA", p.name);
        check(same(Fixed, COUNT(Fixed)), "%s: radar, clock, move stick, camera area and minigames untouched", p.name);
    }

    load(2532, 1170, 0.9f, Phone, true);
    check(T::m_WidgetPosition[T::WIDGET_POSITION_VC_SHOOT_ALT].m_fOriginX == 91.0f, "a nonsense edge is limited to 60 of 640");
    load(2532, 1170, NAN, Phone, true);
    check(only_two_lower(), "an unknown edge moves nothing");

    load(2532, 1170, 47.0f / 844.0f, Phone, true);
    load(2532, 1170, 47.0f / 844.0f, Saved, false);
    check(T::m_WidgetPosition[T::WIDGET_POSITION_TARGETING_AND_ATTACK].m_fOriginX == 20.0f,
          "a button the player placed himself (Adjustable.cfg) stays where he put it");
    printf("%d failed\n", Failed);
    return Failed != 0;
}
