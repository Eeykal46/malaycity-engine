// C++, source/samp/core/passenger_button.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S6c naik sebagai penumpang (passenger_button.h). SA-MP PC dan client Android lama (GbuttonEnterVehicleAsPassenger): kenderaan
// terdekat FindNearestToLocalPlayerPed, bawah 8 m, payung terjun dilepas, EnterVehicle penumpang.
#include "passenger_button.h"

#include "game.h"
#include "local_player.h"
#include "mc_samp.h"
#include "vehicles.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace mcsamp
{
namespace
{
constexpr float KeyRange = 8.0f;      // SA-MP: < 8 m
constexpr float KeepRange = 8.5f;     // butang yang dah nampak kekal sampai sini (tak berkelip di sempadan)
constexpr float PressRange = 9.0f;    // tekanan diterima sampai sini (pemain bergerak sikit sejak butang nampak)
constexpr int BrownStreakCarriage = 570;

std::string Sent = "null";  // "pb" terakhir
bool Shown;
uint16_t Logged = NoVehicle;
unsigned Logs;

uint16_t nearest_vehicle(float range, float &distance)
{
    uint16_t best = NoVehicle;
    for (int i = 1; i < MaxVehicles; ++i)
    {
        const float d = vehicle_streamed((uint16_t)i) ? game::vehicle_enter_distance((uint16_t)i) : -1.0f;
        if (d >= 0.0f && d < range)
        {
            best = (uint16_t)i;
            distance = range = d;
        }
    }
    return best;
}

void show(const char *json)
{
    Shown = json[0] == '[';
    if (Sent == json)
        return;
    Sent = json;
    mc_ui_send("pb", json);
}

void enter_nearest(float range, const char *how)
{
    game::LocalVehicle lv;
    if (!local_player_spawned() || !game::local_vehicle(lv) || lv.in_vehicle || lv.entering || lv.exiting)
        return;
    float distance = 0.0f;
    const uint16_t id = nearest_vehicle(range, distance);
    if (id == NoVehicle)
        return;
    uint8_t seats = 0, free_seats = 0;
    const char *result = "enter task given (run to the door, sit after 3 s at most)";
    if (!game::vehicle_passenger_seats(id, seats, free_seats) || free_seats == 0)
        result = seats ? "ignored, every passenger seat is taken" : "ignored, it has no passenger seat";
    else if (vehicle_model(id) == BrownStreakCarriage)
    {
        // S8e client R5 CPed::EnterVehicle: gerabak Brown Streak sebagai penumpang (pemain sendiri) = duduk terus di kerusi
        // kosong pertama (WARP_CHAR_INTO_CAR_AS_PASSENGER -1, tiada animasi), lepas tu RPC 26 + kamera keretapi
        bool seated = false;
        for (uint8_t s = 1; s <= seats && !seated; ++s)
            seated = game::put_in_vehicle(id, s);
        if (seated)
            vehicles_local_enter_notify(id, true);
        result = seated ? "train carriage, seated directly like SA-MP" : "GTA refused every seat of the carriage";
    }
    else if (!game::local_enter_as_passenger(id))
        result = "GTA refused the enter task";
    mc_samp_log("passenger seat (%s): vehicle %u (model %d) %.1f m away, %u of %u seats free: %s", how, (unsigned)id, (int)vehicle_model(id),
                (double)distance, (unsigned)free_seats, (unsigned)seats, result);
}
}  // namespace

void passenger_button_hide()
{
    Logged = NoVehicle;
    show("null");
}

void passenger_button_process()
{
    game::LocalVehicle lv;
    float place[3], distance = 0.0f;
    uint8_t seats = 0, free_seats = 0;
    if (!game::local_vehicle(lv) || lv.in_vehicle || lv.entering || lv.exiting || game::special_has(game::LocalPed, game::special::Jetpack) ||
        !game::passenger_button_place(place))
    {
        passenger_button_hide();
        return;
    }
    const uint16_t id = nearest_vehicle(Shown ? KeepRange : KeyRange, distance);
    if (id == NoVehicle || !game::vehicle_passenger_seats(id, seats, free_seats) || free_seats == 0)
    {
        passenger_button_hide();
        return;
    }
    char json[48];
    snprintf(json, sizeof(json), "[%.4f,%.4f,%.4f]", (double)place[0], (double)place[1], (double)place[2]);
    show(json);
    if (id != Logged && (++Logs <= 40 || Logs % 50 == 0))
        mc_samp_log("passenger seat button: vehicle %u (model %d) %.1f m away, %u of %u seats free", (unsigned)id, (int)vehicle_model(id),
                    (double)distance, (unsigned)free_seats, (unsigned)seats);
    Logged = id;
}

void passenger_button_pressed()
{
    if (Shown)
        enter_nearest(PressRange, "button");
}

void passenger_key_pressed()
{
    enter_nearest(KeyRange, "G");
}

void passenger_button_resend_ui()
{
    Sent.clear();
}

void passenger_button_disconnected()
{
    passenger_button_hide();
    Logs = 0;
}
}  // namespace mcsamp
