// C++, tools/spectate_check/spectate_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// S16 kamera + spectate: setiap turutan RPC yang server boleh hantar, frame demi frame dengan jam palsu, dan apa yang
// client balas (paket 212 / 203 / 207 / 200, RPC 52 / 53 / 128 / 154 / 168). Game + sambungan palsu dari ujian fuzz.
//
//   g++ -std=gnu++17 -w -Imc/samp/include -Imc/samp/core -Imc/samp/vendor/raknet -Imc/samp/vendor/compat
//       -o spectate_check tools/spectate_check/spectate_check.cpp
//       <semua .o samp_test kecuali samp_test.o dan RakNetworkFactory.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#define MC_SCENARIO
#include "../fuzz_check/fuzz_check.cpp"

#include "../../mc/samp/core/camera_target.h"
#include "../../mc/samp/core/spectate.h"

namespace
{
std::vector<std::string> Lines;
std::vector<SentData> Sent;
int Failed;

void check(const char *what, bool ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += !ok;
}

void clear()
{
    Lines.clear();
    Sent.clear();
}

size_t logged(const char *part)
{
    size_t n = 0;
    for (const std::string &l : Lines)
        n += l.find(part) != std::string::npos;
    return n;
}

size_t sent(int number)
{
    size_t n = 0;
    for (const SentData &d : Sent)
        n += d.number == number;
    return n;
}

const std::string *last(int number)
{
    for (size_t i = Sent.size(); i-- > 0;)
        if (Sent[i].number == number)
            return &Sent[i].data;
    return nullptr;
}

template <typename T> T value(const std::string &d, size_t at)
{
    T v = T();
    if (at + sizeof(T) <= d.size())
        memcpy(&v, d.data() + at, sizeof(T));
    return v;
}

// paket 212 terakhir: kamera di (x, y, z)
bool camera_at(float x, float y, float z, float within = 0.2f)
{
    const std::string *d = last(212);
    if (!d)
        return false;
    const float dx = value<float>(*d, 7) - x, dy = value<float>(*d, 11) - y, dz = value<float>(*d, 15) - z;
    return std::fabs(dx) < within && std::fabs(dy) < within && std::fabs(dz) < within;
}

void frames(int n, unsigned ms = 16)
{
    for (int i = 0; i < n; i++)
        frame(ms);
}

template <typename... T> void call(int number, T... values)
{
    RakNet::BitStream bs;
    const int unused[] = {0, (bs.Write(values), 0)...};
    (void)unused;
    rpc(number, bs);
}

void toggle(uint32_t on)
{
    call(124, on);
}
void watch_player(uint16_t id, uint8_t mode)
{
    call(126, id, mode);
}
void watch_vehicle(uint16_t id, uint8_t mode)
{
    call(127, id, mode);
}

void remote_in(uint16_t id, float x, float y, float z)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint8_t)255);
    bs.Write((int32_t)7);
    for (float v : {x, y, z, 0.0f})
        bs.Write(v);
    bs.Write((uint32_t)0xFF8800FF);
    bs.Write((uint8_t)4);
    for (int i = 0; i < 11; i++)
        bs.Write((uint16_t)999);
    rpc(32, bs);
}

void vehicle_in(uint16_t id, float x, float y, float z)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((int32_t)411);
    for (float v : {x, y, z, 0.0f})
        bs.Write(v);
    bs.Write((uint8_t)1);
    bs.Write((uint8_t)1);
    bs.Write(1000.0f);
    bs.Write((uint8_t)0);
    for (int i = 0; i < 40; i++)
        bs.Write((uint8_t)0);
    rpc(164, bs);
}

void object_in(uint16_t id, int32_t model, float x, float y, float z)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write(model);
    for (float v : {x, y, z, 0.0f, 0.0f, 0.0f, 0.0f})
        bs.Write(v);
    bs.Write((uint8_t)0);
    bs.Write((uint16_t)0xFFFF);
    bs.Write((uint16_t)0xFFFF);
    bs.Write((uint8_t)0);
    rpc(44, bs);
}

void interpolate(bool position, float x0, float y0, float z0, float x1, float y1, float z1, int32_t ms, uint8_t cut = 2)
{
    RakNet::BitStream bs;
    bs.Write(position);
    for (float v : {x0, y0, z0, x1, y1, z1})
        bs.Write(v);
    bs.Write(ms);
    bs.Write(cut);
    rpc(82, bs);
}

// Mula semula: sudah spawn di (1958, 1343, 15.8), Remote_A (1) dalam strim, kenderaan 3 dekat
void spawned()
{
    start();
    vehicle_in(3, 1970.0f, 1343.0f, 15.0f);
    frames(5);
    clear();
}

// Tersambung sahaja, belum pilih kelas (server RP: kamera log masuk)
void connected_only()
{
    packet(33 /* ID_CONNECTION_LOST */, nullptr, 0);
    frame(16);
    clear();
    init_game();
    server_join(1, "Remote_A");
}

void toggles()
{
    printf("---- on, off, sync\n");
    spawned();
    frames(40);
    check("on foot: 207, no 212", sent(207) >= 1 && sent(212) == 0 && !mcsamp::spectating() && mcsamp::local_player_spawned());
    clear();
    toggle(1);
    frames(63);  // 1.008 s
    check("spectating: no on-foot sync, no vehicle sync", sent(207) == 0 && sent(200) == 0 && sent(211) == 0 && sent(209) == 0);
    check("212 at the on-foot rate (31 ms: every second 16 ms frame)", sent(212) >= 30 && sent(212) <= 33);
    check("203 only after a 212, every third one at most", sent(203) >= 1 && sent(203) * 2 <= sent(212));
    check("no target: camera at (50, 50, 50)", logged("FAKE camera_position 50.0 50.0 50.0") == 1 &&
          logged("FAKE camera_look_at 60.0 60.0 50.0 type 2") == 1 && camera_at(50, 50, 50));
    check("own ped parked, not counted as spawned", logged("own ped parked") == 1 && mcsamp::spectating() &&
          !mcsamp::local_player_spawned());
    check("key panel stays", logged("UI kp 0") == 0);
    frames(330);  // 205 setiap 5 s bila tak berubah
    check("stats (205) go on", sent(205) >= 1 && sent(207) == 0);
    clear();
    toggle(0);
    check("off: spawns at once (RPC 52)", sent(1052) == 1 && !mcsamp::spectating() && logged("FAKE spectate off") == 1 &&
          logged("FAKE spawn skin 7") == 1);
    toggle(0);
    frames(40);
    check("off again: nothing", sent(1052) == 1 && logged("not spectating") == 1);
    check("on-foot sync is back, no 212", sent(207) >= 1 && sent(212) == 0 && mcsamp::local_player_spawned());
    clear();
    toggle(1);
    toggle(0);
    frames(5);
    check("on and off in one frame: spawned again", sent(1052) == 1 && !mcsamp::spectating() && sent(212) == 0);
    rpc(124, nullptr, 0);
    rpc(124, (const uint8_t *)"\1", 1);
    rpc(126, nullptr, 0);
    rpc(127, nullptr, 0);
    frames(2);
    check("short packets do nothing", !mcsamp::spectating());
}

void players()
{
    printf("---- players\n");
    spawned();
    toggle(1);
    watch_player(2, 1);
    watch_player(900, 1);
    watch_player(2000, 1);
    watch_player(0xFFFF, 1);
    check("a player who is not streamed in is ignored", logged("ignored: player is not streamed in") == 4);
    watch_player(1, 1);
    frames(5);
    check("camera on the player, the empty view is never shown", logged("FAKE camera_on_player 1 mode 1") == 1 &&
          logged("FAKE camera_position") == 0 && camera_at(1960, 1339, 16.9f));
    clear();
    watch_player(1, 2);
    frames(3);
    watch_player(1, 3);
    frames(3);
    check("fixed and side views", logged("FAKE camera_on_player 1 mode 2") == 1 && logged("FAKE camera_on_player 1 mode 3") == 1);
    clear();
    call(163, (uint16_t)1);
    frames(5);
    check("streamed out: no target, empty view", logged("spectated player 1 streamed out") == 1 && camera_at(50, 50, 50));
    remote_in(1, 2000.0f, 1400.0f, 20.0f);
    frames(3);
    check("streamed in again: the script must ask again", camera_at(50, 50, 50));
    watch_player(1, 1);
    frames(3);
    check("asked again", camera_at(2000, 1396, 21.6f));
    clear();
    call(166, (uint16_t)1);
    frames(3);
    check("he died: no target", logged("spectated player 1 died") == 1 && camera_at(50, 50, 50));
    watch_player(1, 1);
    frames(3);
    check("a dead player is ignored", logged("ignored: player is dead") == 1 && camera_at(50, 50, 50));
    remote_in(1, 2000.0f, 1400.0f, 20.0f);
    watch_player(1, 1);
    frames(3);
    check("respawned (streamed in again): accepted in the same frame", camera_at(2000, 1396, 21.6f));
    clear();
    call(163, (uint16_t)1);  // open.mp / SA-MP: spawn semula = StreamOut + StreamIn
    remote_in(1, 2100.0f, 1500.0f, 30.0f);
    frames(2);
    check("he respawns (out + in in one frame): the camera goes to the new ped", mcsamp::spectating() && logged("no target") == 0 &&
          camera_at(2100, 1496, 31.6f));
    remote_in(1, 2110.0f, 1500.0f, 30.0f);  // StreamIn tanpa StreamOut
    frames(2);
    check("streamed in again without StreamOut: same", camera_at(2110, 1496, 31.6f));
    call(157, 10.0f, 20.0f, 30.0f);
    call(158, 40.0f, 20.0f, 30.0f, (uint8_t)2);
    remote_in(1, 2120.0f, 1500.0f, 30.0f);
    frames(2);
    check("but a script camera that took over is not touched", camera_at(10, 20, 30));
    clear();
    call(138, (uint16_t)1, (uint8_t)1);
    check("he left the server: spectating ends, spawn", !mcsamp::spectating() && sent(1052) == 1);
    toggle(0);  // open.mp hantar ni juga
    frames(5);
    check("the server's own toggle afterwards does not spawn twice", sent(1052) == 1);
    toggle(1);
    call(138, (uint16_t)2, (uint8_t)1);
    frames(3);
    check("somebody else leaves: still spectating", mcsamp::spectating());
}

void vehicles()
{
    printf("---- vehicles\n");
    spawned();
    call(70, (uint16_t)3, (uint8_t)0);
    frames(40);
    check("driving: 200", sent(200) >= 1);
    clear();
    toggle(1);
    frames(20);
    check("out of the vehicle without RPC 154, no 200", logged("taken out of vehicle 3") == 1 && sent(1154) == 0 &&
          sent(200) == 0 && sent(212) > 5);
    watch_vehicle(9, 1);
    check("a vehicle that is not streamed in is ignored", logged("ignored: vehicle is not streamed in") == 1);
    watch_vehicle(3, 1);
    frames(5);
    check("camera on the vehicle", logged("FAKE camera_on_vehicle 3 mode 1") == 1 && camera_at(1970, 1339, 16.6f));
    clear();
    call(165, (uint16_t)3);  // SetVehicleToRespawn
    vehicle_in(3, 1900.0f, 1400.0f, 15.0f);
    frames(2);
    check("vehicle respawned in one frame: the camera goes to it", logged("no target") == 0 && camera_at(1900, 1396, 16.6f));
    call(165, (uint16_t)3);
    frames(5);
    check("vehicle streamed out: no target", logged("spectated vehicle 3 streamed out") == 1 && camera_at(50, 50, 50));
    toggle(0);
    frames(30);
    check("back on foot after the vehicle", sent(1052) == 1 && sent(207) >= 1 && sent(200) == 0 && sent(1154) == 0);
}

void keys()
{
    printf("---- keys\n");
    spawned();
    toggle(1);
    frames(10);
    clear();
    fake_footkeys("132:0.2");
    frame(5);
    check("shoot + aim: sent in the same frame", sent(212) == 1 && value<uint16_t>(*last(212), 5) == 132);
    frames(20);
    check("released", value<uint16_t>(*last(212), 5) == 0);
    fake_stick_up(0.2);
    frame(5);
    check("stick up = KEY_UP -128", value<int16_t>(*last(212), 3) == -128 && value<int16_t>(*last(212), 1) == 0);
    frames(20);
    for (const auto &k : {std::pair<const char *, int>("[\"f\"]", 16), {"[\"alt\"]", 1024}, {"[\"2\"]", 512}, {"[\"y\"]", 0}})
    {
        mc_ui_receive("key", k.first);
        frame(5);
        const int down = value<uint16_t>(*last(212), 5);
        frames(20);
        check((std::string("key panel ") + k.first).c_str(), down == k.second && value<uint16_t>(*last(212), 5) == 0);
    }
}

void before_spawn()
{
    printf("---- before the first spawn (login camera)\n");
    connected_only();
    toggle(1);
    call(157, 1500.0f, -1700.0f, 60.0f);
    call(158, 1480.0f, -1770.0f, 20.0f, (uint8_t)2);
    frames(40);
    check("the script's camera in the same frame is kept", logged("FAKE camera_position 50.0") == 0 && camera_at(1500, -1700, 60));
    check("no class selection, no RequestClass", sent(1128) == 0 && logged("class selection screen opened") == 0);
    check("key panel shown", logged("UI kp 1") == 1);
    check("stats are not sent before the spawn", sent(205) == 0);
    clear();
    toggle(0);
    frames(5);
    check("off without spawn info: class selection", sent(1052) == 0 && sent(1128) == 1 &&
          logged("class selection screen opened") == 1);
    clear();
    toggle(1);
    frames(3);
    check("on again: class screen closed", logged("UI spawn {\"v\":0}") == 1 && camera_at(50, 50, 50));
    RakNet::BitStream bs;
    spawn_info(bs);
    rpc(68, bs);
    toggle(0);
    frames(3);
    check("SetSpawnInfo + off: spawns, no class selection", sent(1052) == 1 && sent(1128) == 0);

    connected_only();
    frames(3);
    check("class screen open first", logged("class selection screen opened") == 1);
    clear();
    toggle(1);
    interpolate(true, 0, 0, 100, 200, 0, 100, 1000);
    interpolate(false, 0, 50, 80, 200, 50, 80, 1000);
    frames(20, 25);  // 0.5 s
    check("moving login camera: half way after 0.5 s", logged("FAKE camera_position 50.0") == 0 && camera_at(100, 0, 100, 12.0f) &&
          logged("UI spawn {\"v\":0}") == 1);
    frames(40, 25);
    check("... stays at the end", camera_at(200, 0, 100));
}

void deaths()
{
    printf("---- death\n");
    spawned();
    toggle(1);
    frames(5);
    clear();
    call(14, 0.0f);
    frame(16);
    int spawn_at = -1, death_at = -1;
    for (size_t i = 0; i < Sent.size(); i++)
    {
        if (Sent[i].number == 1052)
            spawn_at = (int)i;
        if (Sent[i].number == 1053)
            death_at = (int)i;
    }
    check("health 0 while spectating: RPC 52, then 53", spawn_at >= 0 && death_at > spawn_at && !mcsamp::spectating());
    clear();
    frames(300);
    check("then a normal respawn", sent(1052) == 1 && mcsamp::local_player_spawned());

    spawned();
    call(14, 0.0f);
    frame(16);
    check("died", sent(1053) == 1);
    toggle(1);  // skrip: TogglePlayerSpectating dalam OnPlayerDeath
    clear();
    frames(20);
    check("spectating while dying: 212, own ped left alone", sent(212) > 5 && logged("own ped parked") == 0 && camera_at(50, 50, 50));
    frames(300);
    check("respawned while spectating: RPC 52, still spectating", sent(1052) == 1 && mcsamp::spectating() && sent(207) == 0);
    check("the view is put back", logged("FAKE camera_position 50.0 50.0 50.0") == 2 && camera_at(50, 50, 50));

    spawned();
    call(14, 0.0f);
    frame(16);
    toggle(1);
    frames(10);
    clear();
    toggle(0);
    frames(400);
    check("off again while still dying: exactly one spawn", sent(1052) == 1 && sent(1053) == 0 && mcsamp::local_player_spawned());

    spawned();
    call(74);
    toggle(1);
    frames(3);
    clear();
    toggle(0);
    frames(3);
    check("ForceClassSelection: off = class selection, no spawn", sent(1052) == 0 && sent(1128) == 1);
}

void other_camera_calls()
{
    printf("---- camera functions while spectating\n");
    spawned();
    toggle(1);
    watch_player(1, 1);
    frames(3);
    clear();
    call(162);
    frames(3);
    check("SetCameraBehindPlayer: the spectator view stays", logged("FAKE camera_behind") == 0 &&
          logged("FAKE camera_on_player 1 mode 1") == 1 && camera_at(1960, 1339, 16.9f));
    call(157, 10.0f, 20.0f, 30.0f);
    call(158, 40.0f, 20.0f, 30.0f, (uint8_t)2);
    frames(3);
    check("SetPlayerCameraPos later takes the camera", camera_at(10, 20, 30));
    watch_player(1, 1);
    call(157, 10.0f, 20.0f, 30.0f);
    call(158, 40.0f, 20.0f, 30.0f, (uint8_t)2);
    frames(3);
    check("in the same frame the target wins (like PC)", camera_at(1960, 1339, 16.9f));
    call(129, (uint8_t)2);
    frames(3);
    check("SpawnPlayer while spectating: RPC 52, view put back", sent(1052) == 1 && mcsamp::spectating() &&
          camera_at(1960, 1339, 16.9f));
}

void objects()
{
    printf("---- camera moves and attached camera\n");
    spawned();
    object_in(7, 1223, 1900.0f, 1300.0f, 40.0f);
    object_in(8, 1223, 1905.0f, 1300.0f, 40.0f);
    call(81, (uint16_t)9);
    call(81, (uint16_t)0xFFFF);
    frames(2);
    check("attach to an object that does not exist is ignored", logged("no such object") == 2 && logged("FAKE camera at") == 0);
    toggle(1);
    call(81, (uint16_t)7);
    frames(5);
    check("flying camera (124 + 81 in one frame): at the object, no empty view", camera_at(1900, 1300, 40) &&
          logged("FAKE camera_position 50.0") == 0 && logged("FAKE camera_behind") == 0);
    RakNet::BitStream bs;
    bs.Write((uint16_t)7);
    for (float v : {1900.0f, 1300.0f, 40.0f, 1920.0f, 1300.0f, 40.0f, 10.0f, -1000.0f, -1000.0f, -1000.0f})
        bs.Write(v);
    rpc(99, bs);
    frames(60);  // 0.96 s x 10 m/s
    check("it follows MoveObject", camera_at(1909.6f, 1300, 40, 0.6f));
    frames(100);
    call(47, (uint16_t)7);
    frames(5);
    check("object destroyed: the camera stays there", camera_at(1920, 1300, 40));
    call(81, (uint16_t)8);
    frames(3);
    check("another object", camera_at(1905, 1300, 40));
    watch_player(1, 1);
    frames(3);
    check("a spectate target ends it", logged("no longer follows object 8: spectating") == 1 && camera_at(1960, 1339, 16.9f));
    toggle(0);
    toggle(1);
    frames(3);
    check("empty view first", camera_at(50, 50, 50));
    clear();
    call(81, (uint16_t)8);
    frames(3);
    check("81 one frame later: free camera at the object", logged("FAKE camera_behind") == 1 && camera_at(1905, 1300, 40));
    call(162);
    frames(3);
    check("SetCameraBehindPlayer ends it", logged("no longer follows object 8: SetCameraBehindPlayer") == 1 && camera_at(50, 50, 50));
    call(81, (uint16_t)8);
    call(157, 1.0f, 2.0f, 3.0f);
    check("SetPlayerCameraPos ends it", logged("no longer follows object 8: SetPlayerCameraPos") == 1);
    call(81, (uint16_t)8);
    toggle(0);
    check("spawn ends it", logged("no longer follows object 8: spawn") == 1);
    clear();
    interpolate(true, 0, 0, 0, 1, 1, 1, 0);
    interpolate(true, 0, 0, 0, 1, 1, 1, -5);
    interpolate(true, NAN, 0, 0, 1, 1, 1, 100);
    interpolate(false, 0, 0, 0, 1, INFINITY, 1, 100);
    rpc(82, (const uint8_t *)"\xFF\1\2\3", 4);
    check("InterpolateCamera with time 0 or bad numbers is ignored", logged("FAKE camera_move") == 0 &&
          logged("FAKE camera_track") == 0 && logged("ignored: time 0") == 2 && logged("position is not a number") == 2);
    interpolate(true, 0, 0, 10, 100, 0, 10, 2000, 1);
    interpolate(false, 5, 5, 5, 6, 6, 6, 3000);
    check("position and look-at", logged("FAKE camera_move 0.0 0.0 10.0 -> 100.0 0.0 10.0 in 2000 ms") == 1 &&
          logged("FAKE camera_track 5.0 5.0 5.0 -> 6.0 6.0 6.0 in 3000 ms") == 1);
}

// RPC 168 terakhir: objek, kenderaan, pemain, aktor
bool target_is(int object, int vehicle, int player)
{
    const std::string *d = last(1168);
    auto id = [&](int at) { return value<uint16_t>(*d, (size_t)at * 2) == 0xFFFF ? -1 : (int)value<uint16_t>(*d, (size_t)at * 2); };
    return d && d->size() == 8 && id(0) == object && id(1) == vehicle && id(2) == player && id(3) == -1;
}

void targets()
{
    printf("---- camera target\n");
    // kamera (1958, 1339, 17.4), pandang utara menunduk 0.2 rad: aras tanah ~8 m di hadapan
    spawned();
    call(163, (uint16_t)1);
    frames(20);
    check("off until the server asks", sent(1168) == 0);
    RakNet::BitStream on;
    on.Write(true);
    rpc(170, on);
    frames(20);
    check("nothing in view: nothing sent", sent(1168) == 0);
    vehicle_in(4, 1958.0f, 1349.0f, 15.0f);
    frames(10);
    check("vehicle", sent(1168) == 1 && target_is(-1, 4, -1));
    remote_in(1, 1958.0f, 1346.0f, 15.8f);
    frames(10);
    check("player in front of it", sent(1168) == 2 && target_is(-1, 4, 1));
    object_in(7, 1223, 1958.0f, 1351.0f, 15.0f);
    frames(10);
    check("object behind both", sent(1168) == 3 && target_is(7, 4, 1));
    frames(60);
    check("only sent when something changes", sent(1168) == 3);
    object_in(9, 19353, 1958.0f, 1344.5f, 16.3f);
    frames(10);
    check("a wall hides player and vehicle, the object ray is only stopped by buildings", target_is(9, -1, -1) || target_is(7, -1, -1));
    call(47, (uint16_t)9);
    frames(10);
    check("wall gone", target_is(7, 4, 1));
    clear();
    rpc(170, (const uint8_t *)"\0", 1);
    call(47, (uint16_t)7);
    frames(10);
    check("off: no reports", sent(1168) == 0);
    rpc(170, on);
    frames(10);
    check("on again: everything is reported again", sent(1168) == 1 && target_is(-1, 4, 1));
    call(70, (uint16_t)4, (uint8_t)0);
    frames(20);
    check("my own vehicle is not a target", value<uint16_t>(*last(1168), 2) == 0xFFFF);
    toggle(1);
    watch_player(1, 1);
    frames(20);
    check("also while spectating", target_is(-1, 4, 1));
    using namespace mcsamp;
    check("test radius: small bodies are made easier to hit", camera_target_radius(0.1f) == 0.75f &&
          camera_target_radius(0.6f) == 0.6f * 1.5f && camera_target_radius(1.0f) == 1.0f && camera_target_radius(9.0f) == 9.0f);
    const float a[3] = {0, 0, 0}, b[3] = {10, 0, 0}, near_line[3] = {5, 1, 0}, behind[3] = {-2, 0, 0}, beyond[3] = {12, 0, 0};
    check("line against sphere", camera_target_hit(a, b, near_line, 1.0f) && !camera_target_hit(a, b, near_line, 0.9f) &&
          !camera_target_hit(a, b, behind, 1.9f) && camera_target_hit(a, b, behind, 2.0f) &&
          !camera_target_hit(a, b, beyond, 1.9f) && camera_target_hit(a, a, behind, 2.0f) && !camera_target_hit(a, a, behind, 1.9f));
}

void disconnect()
{
    printf("---- disconnect\n");
    spawned();
    object_in(7, 1223, 1900.0f, 1300.0f, 40.0f);
    RakNet::BitStream on;
    on.Write(true);
    rpc(170, on);
    toggle(1);
    call(81, (uint16_t)7);
    frames(5);
    clear();
    packet(33, nullptr, 0);
    frames(5);
    check("connection lost: spectating ends, own ped back, no spawn", !mcsamp::spectating() && logged("FAKE spectate off") == 1 &&
          sent(1052) == 0 && sent(212) <= 1 && logged("FAKE camera at") == 0);
    init_game();
    frames(5);
    check("the next connection starts clean", sent(1168) == 0 && sent(1128) == 1 && !mcsamp::spectating());
}
}  // namespace

int main()
{
    LLVMFuzzerInitialize(nullptr, nullptr);
    LogSink = &Lines;
    SentSink = &Sent;
    toggles();
    players();
    vehicles();
    keys();
    before_spawn();
    deaths();
    other_camera_calls();
    objects();
    targets();
    disconnect();
    printf("spectate_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
