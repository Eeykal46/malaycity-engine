// C++, source/samp/core/touch_layout.h, semua platform. Header sahaja, kiraan tulen (ujian: tools/gta_harness/touch_check.cpp).
// Layout ikut skrin masing-masing (arahan user 23 Dis 2026). GTA letak butang sentuh sampai ~10 unit dari tepi skrin maya 640 x 448
// dia. Di telefon bertakuk, pulau dinamik atau kamera lubang, sebahagian butang tu duduk di belakang benda tu: jari tak sampai.
// Butang di tepi kiri dan kanan masuk ke dalam sejauh bahagian yang tertutup, semuanya sama jauh (jarak antara butang kekal).
// Radar dan jam / duit kekal: takuk di tengah tepi skrin, benda tu di atasnya. Kawasan sentuh besar (kayu bedik, kamera) kekal
// sampai ke tepi skrin. mcui (kill feed, panel kerusi) guna kiraan yang sama: --gx dalam source/ui/mcui/index.html.
#pragma once

#include <cstring>

namespace mcsamp
{
constexpr float GtaScreenWidth = 640.0f;
constexpr float ButtonEdgeRoom = 10.0f;    // jarak GTA sendiri dari tepi skrin (butang paling tepi: 31 - 24 x 0.85)
constexpr float ButtonShiftLimit = 60.0f;  // tepi selamat paling lebar setakat ni: 62 titik dari 874 = 45 unit
constexpr float BelowKeysOpener = 247.0f;  // ketinggian butang tembak kiri GTA, yang nampak masa membidik sahaja

// inset: bahagian lebar skrin yang tertutup di satu sisi (0 = tiada takuk). Pulang unit GTA.
inline float button_shift(float inset)
{
    const float shift = inset * GtaScreenWidth - ButtonEdgeRoom;
    if (!(shift > 0.0f))
        return 0.0f;
    return shift < ButtonShiftLimit ? shift : ButtonShiftLimit;
}

// Butang tindakan (senarai yang sama dengan "Adjust touch controls" GTA) dan butang kedai + kasino yang skrip SA-MP guna (keluar
// dari meja kasino duduk betul-betul di belakang takuk), nama ikut fail TouchDefault*.cfg
inline bool is_touch_button(const char *position)
{
    static const char *const Names[] = {
        "ENTER_CAR",  "TARGETING_AND_ATTACK", "VC_SHOOT",           "VC_SHOOT_ALT",
        "PHONE",      "SWAP_WEAPONS",         "ACCELERATE",         "MISSION_START_AND_MISSION_CANCEL",
        "BRAKE",      "VEHICLE_STEER_LEFT",   "VEHICLE_SHOOT_LEFT", "HANDBRAKE_AND_AIR_SHOOT",
        "HORN",       "VEHICLE_STEER_RIGHT",  "CAM_TOGGLE",         "VEHICLE_SHOOT_RIGHT",
        "CAR_SHOOT",  "HYDRAULICS",           "BUTTON_SPRINT_AND_SWIM",
        "STORE_ACCEPT",      "STORE_CANCEL",     "STORE_BUY",         "PLACE_BET",
        "REMOVE_BET",        "GAMBLING_QUIT",    "GAMBLING_CONTINUE", "MINIGAME_CANCEL",
        "BLACK_JACK_SPLIT",  "BLACK_JACK_DOUBLE", "BLACK_JACK_HIT",   "BLACK_JACK_STAND",
    };
    static const char Prefix[] = "WIDGET_POSITION_";
    if (strncmp(position, Prefix, sizeof(Prefix) - 1) != 0)
        return false;
    for (const char *name : Names)
        if (strcmp(position + sizeof(Prefix) - 1, name) == 0)
            return true;
    return false;
}

// Butang "mula" (mesin air) dan "keluar" kasino duduk tepat di tempat pembuka panel kekunci kita (#kpOpen): turun ke bawahnya
inline bool behind_keys_opener(const char *position)
{
    return strcmp(position, "WIDGET_POSITION_MISSION_START_AND_MISSION_CANCEL") == 0 ||
           strcmp(position, "WIDGET_POSITION_GAMBLING_QUIT") == 0;
}

// x = pusat butang (unit GTA)
inline float moved_button(float x, float shift)
{
    return x < GtaScreenWidth * 0.25f ? x + shift : x > GtaScreenWidth * 0.75f ? x - shift : x;
}
}  // namespace mcsamp
