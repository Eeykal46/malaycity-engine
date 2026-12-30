// C++, source/samp/core/seat_panel.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S6c butang G (seat_panel.h). Client Android lama: butang G = GbuttonEnterVehicleAsPassenger (kenderaan terdekat
// FindNearestToLocalPlayerPed, < 8 m, payung terjun dilepas, EnterVehicle penumpang). Di sini panel mcui 3b1 tunjuk
// kenderaan tu dulu dan pemain pilih pemandu / penumpang; jambatan game buat task GTA (seat_gta.cpp).
#include "seat_panel.h"

#include "game.h"
#include "local_player.h"
#include "mc_samp.h"
#include "vehicles.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace mcsamp
{
namespace
{
constexpr float PanelRange = 8.0f;  // client lama GbuttonEnterVehicleAsPassenger: < 8 m
constexpr float PanelKeep = 8.5f;   // histeresis: panel kekal sampai 8.5 m (tak berkelip di sempadan)
constexpr float DotRange = 15.0f;   // titik pintu sahaja (kenderaan boleh dinaiki di depan)
constexpr float DotKeep = 16.0f;
constexpr float SwitchGap = 0.75f;  // kenderaan lain mesti lebih dekat 0.75 m baru panel bertukar
constexpr float TapRange = 9.0f;    // ketik diterima sampai 9 m (pemain bergerak sikit lepas panel muncul)
constexpr uint32_t PosEvery = 50;   // ms: titik pintu ke mcui paling kerap 20 kali sesaat (mcui licinkan gerak)
constexpr float PosStep = 0.003f;   // pecahan skrin (~2.5 px telefon): kurang dari ni tak dihantar

uint16_t Current = NoVehicle;  // kenderaan panel sekarang
bool Near;                     // panel penuh (< 8 m), bukan titik pintu sahaja
std::string LastState = "null";
bool PosShown;
float PosX, PosY;
uint32_t PosTime;
uint16_t LoggedId = NoVehicle;
bool LoggedNear, LoggedEntering;
unsigned ShowLogs;

void send_state(const std::string &json)
{
    if (json == LastState)
        return;
    LastState = json;
    mc_ui_send("gp", json.c_str());
}

void send_pos(uint32_t now, bool shown, float x, float y)
{
    if (!shown)
    {
        if (PosShown)
        {
            PosShown = false;
            mc_ui_send("gq", "null");
        }
        return;
    }
    if (PosShown && (std::fabs(x - PosX) < PosStep && std::fabs(y - PosY) < PosStep))
        return;
    if (PosShown && now - PosTime < PosEvery)
        return;  // frame seterusnya hantar kedudukan terkini (masih berbeza)
    char json[48];
    snprintf(json, sizeof(json), "[%.4f,%.4f]", x, y);
    mc_ui_send("gq", json);
    PosShown = true;
    PosX = x;
    PosY = y;
    PosTime = now;
}

// {"id":2,"n":"Sultan","s":3,"f":3,"d":1,"t":0,"near":1,"e":0,"ep":0}: s kerusi penumpang, f kosong, d ada tempat
// pemandu, t pemandu ada, near panel penuh, e sedang naik, ep naik sebagai penumpang
std::string state_json(uint16_t id, const game::SeatPanel &p, bool near, bool entering, bool passenger)
{
    std::string name;
    for (const char *c = p.name; *c; ++c)
    {
        if (*c == '"' || *c == '\\')
            name += '\\';
        name += *c;
    }
    char json[160];
    snprintf(json, sizeof(json), "{\"id\":%u,\"n\":\"%s\",\"s\":%u,\"f\":%u,\"d\":%d,\"t\":%d,\"near\":%d,\"e\":%d,\"ep\":%d}",
             (unsigned)id, name.c_str(), (unsigned)p.seats, (unsigned)p.free_seats, p.driver_seat ? 1 : 0,
             p.driver_taken ? 1 : 0, near ? 1 : 0, entering ? 1 : 0, entering && passenger ? 1 : 0);
    return json;
}

// log bila kenderaan / jenis paparan bertukar (40 pertama, lepas tu setiap 50)
void log_show(uint16_t id, const game::SeatPanel &p, float distance, bool near, bool entering, bool passenger)
{
    if (id == LoggedId && near == LoggedNear && entering == LoggedEntering)
        return;
    LoggedId = id;
    LoggedNear = near;
    LoggedEntering = entering;
    if (++ShowLogs > 40 && ShowLogs % 50)
        return;
    if (entering)
        mc_samp_log("G seat panel: entering vehicle %u (%s) as %s", (unsigned)id, p.name,
                    passenger ? "passenger" : "driver");
    else if (near)
        mc_samp_log("G seat panel: vehicle %u (%s) %.1f m away, %u of %u passenger seats free, driver seat %s",
                    (unsigned)id, p.name, distance, (unsigned)p.free_seats, (unsigned)p.seats,
                    !p.driver_seat ? "none" : p.driver_taken ? "taken" : "free");
    else
        mc_samp_log("G seat panel: door marker on vehicle %u (%s) %.1f m away", (unsigned)id, p.name, distance);
}
}  // namespace

void seat_panel_hide()
{
    Current = NoVehicle;
    Near = false;
    LoggedId = NoVehicle;
    send_state("null");
    send_pos(0, false, 0.0f, 0.0f);
}

void seat_panel_process(uint32_t now)
{
    game::LocalVehicle lv;
    if (!game::local_vehicle(lv) || lv.in_vehicle || lv.exiting ||
        game::special_has(game::LocalPed, game::special::Jetpack))
    {
        seat_panel_hide();
        return;
    }
    game::SeatPanel p;
    if (lv.entering)
    {
        // sedang naik (panel ni atau butang kereta GTA): "Entering..." pada kenderaan sasaran sampai duduk
        if (!vehicle_streamed(lv.enter_id) || !game::vehicle_seat_panel(lv.enter_id, p))
        {
            seat_panel_hide();
            return;
        }
        Current = lv.enter_id;
        Near = true;
        log_show(lv.enter_id, p, 0.0f, true, true, lv.enter_passenger);
        send_pos(now, p.on_screen, p.sx, p.sy);  // titik dulu: mcui letak panel ikut titik bila keadaan sampai
        send_state(state_json(lv.enter_id, p, true, true, lv.enter_passenger));
        return;
    }
    // kenderaan server boleh dinaiki paling dekat (client lama FindNearestToLocalPlayerPed); kekal pada yang sekarang
    // kecuali lain lebih dekat 0.75 m
    uint16_t best = NoVehicle;
    float best_d = 0.0f, current_d = -1.0f;
    for (int i = 1; i < MaxVehicles; ++i)
    {
        if (!vehicle_streamed((uint16_t)i))
            continue;
        const float d = game::vehicle_enter_distance((uint16_t)i);
        if (d < 0.0f || d > DotKeep)
            continue;
        if (i == Current)
            current_d = d;
        if (best == NoVehicle || d < best_d)
        {
            best = (uint16_t)i;
            best_d = d;
        }
    }
    if (current_d >= 0.0f && best != Current && best_d > current_d - SwitchGap)
    {
        best = Current;
        best_d = current_d;
    }
    const bool same = best != NoVehicle && best == Current;
    if (best == NoVehicle || best_d > (same ? DotKeep : DotRange) || !game::vehicle_seat_panel(best, p))
    {
        seat_panel_hide();
        return;
    }
    const bool near = best_d <= (same && Near ? PanelKeep : PanelRange);
    Current = best;
    Near = near;
    log_show(best, p, best_d, near, false, false);
    send_pos(now, p.on_screen, p.sx, p.sy);  // titik dulu: mcui letak panel ikut titik bila keadaan sampai
    send_state(state_json(best, p, near, false, false));
}

void seat_panel_tap(const char *args)
{
    // [id, 1 penumpang / 0 pemandu]
    const char *s = args ? args : "";
    while (*s && *s != '[')
        ++s;
    char *end = nullptr;
    const long id = *s ? strtol(s + 1, &end, 10) : -1;
    long kind = -1;
    if (end && *end == ',')
        kind = strtol(end + 1, nullptr, 10);
    const bool passenger = kind == 1;
    const char *seat = passenger ? "Passenger" : "Driver";
    const char *why = nullptr;
    char reason[64];
    game::LocalVehicle lv;
    game::SeatPanel p;
    if (kind != 0 && kind != 1)
        why = "bad arguments";
    else if (!local_player_spawned())
        why = "not spawned";
    else if (id <= 0 || id >= MaxVehicles || !vehicle_streamed((uint16_t)id))
        why = "vehicle not streamed in";
    else if (!game::local_vehicle(lv) || lv.in_vehicle)
        why = "already in a vehicle";
    else if (lv.entering || lv.exiting)
        why = "already entering or exiting a vehicle";
    else
    {
        const float d = game::vehicle_enter_distance((uint16_t)id);
        if (d < 0.0f || !game::vehicle_seat_panel((uint16_t)id, p))
            why = "vehicle cannot be entered now";
        else if (d > TapRange)
        {
            snprintf(reason, sizeof(reason), "too far (%.1f m)", d);
            why = reason;
        }
        else if (passenger && p.free_seats == 0)
            why = "no free passenger seat";
        else if (!passenger && !p.driver_seat)
            why = "no driver seat";
        else if (passenger && vehicle_model((uint16_t)id) == 570)
        {
            // S8e client R5 CPed::EnterVehicle: gerabak Brown Streak sebagai penumpang (pemain sendiri) = duduk terus di
            // kerusi kosong pertama (WARP_CHAR_INTO_CAR_AS_PASSENGER -1, tiada animasi), lepas tu RPC 26 + kamera keretapi
            uint8_t seated = 0;
            for (uint8_t s = 1; s <= p.seats && !seated; ++s)
                if (game::put_in_vehicle((uint16_t)id, s))
                    seated = s;
            if (seated)
            {
                vehicles_local_enter_notify((uint16_t)id, true);
                mc_samp_log("G seat panel: Passenger seat tapped for train carriage %ld %.1f m away: seated directly in "
                            "seat %u like SA-MP",
                            id, d, (unsigned)seated);
                return;
            }
            why = "GTA refused every passenger seat of the carriage";
        }
        else if (!game::local_enter_vehicle((uint16_t)id, passenger))
            why = "GTA refused the enter task";
        else
        {
            mc_samp_log("G seat panel: %s seat tapped for vehicle %ld (%s) %.1f m away: enter task given (run to the "
                        "door, sit after 3 s at most)%s",
                        seat, id, p.name, d, !passenger && p.driver_taken ? ", driver pulled out like SA-MP F" : "");
            return;
        }
    }
    mc_samp_log("G seat panel: %s seat tap for vehicle %ld ignored: %s", seat, id, why);
    LastState.clear();  // mcui batalkan "Entering..." awal: keadaan sebenar dihantar semula frame seterusnya
}

void seat_panel_nearest_passenger()
{
    uint16_t best = NoVehicle;
    float best_d = PanelRange;
    for (int i = 1; i < MaxVehicles; ++i)
    {
        const float d = vehicle_streamed((uint16_t)i) ? game::vehicle_enter_distance((uint16_t)i) : -1.0f;
        if (d >= 0.0f && d < best_d)
        {
            best = (uint16_t)i;
            best_d = d;
        }
    }
    if (best == NoVehicle)
        return;
    char args[16];
    snprintf(args, sizeof(args), "[%u,1]", (unsigned)best);
    seat_panel_tap(args);
}

void seat_panel_resend_ui()
{
    LastState.clear();
    PosShown = true;  // titik dihantar semula (atau null) frame seterusnya
    PosX = PosY = -1.0f;
    PosTime = 0;
}

void seat_panel_disconnected()
{
    seat_panel_hide();
    ShowLogs = 0;
}
}  // namespace mcsamp
