// C++, tools/sync_rate_check/sync_rate_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// Bila dan apa yang dihantar tentang pemain sendiri (207, 200), dan bagaimana paket pemain lain (207, 200, 203) ditafsir, di 30,
// 60 dan 120 FPS. Satu peraturan setiap ujian; hasilnya dalam game sebenar diukur oleh tools/gta_harness/two_phones.
//
//   g++ -std=gnu++17 -w -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat
//       -o sync_rate_check tools/sync_rate_check/sync_rate_check.cpp
//       <semua .o samp_test kecuali samp_test.o dan RakNetworkFactory.o> -lpthread -Wl,--allow-multiple-definition
//
// Keluar 1 kalau ada yang gagal.
#include "../fuzz_check/scenario.h"

#include "game.h"

#include "PacketEnumerations.h"

#include <cmath>

namespace
{
constexpr uint16_t Other = 1, Fire = 4, Aim = 128, Gas = 8;
constexpr uint8_t Grenade = 16, Smg = 29, Sniper = 34, Colt = 22;

mcsamp::OnFoot Walker;  // apa yang GTA kata tentang pemain sendiri
mcsamp::game::InCar Driver;
struct Shown  // apa yang jambatan GTA disuruh tunjuk untuk pemain lain
{
    bool aiming, pointed, firing;
    float x, y, z;
} Gun;
std::vector<int64_t> Throws;  // masa bom tangan diangkat, dilepas, ...
int JumpedOut;
unsigned CarPackets;
mcsamp::game::InCar Car;
}  // namespace

// pengganti fungsi game palsu (tools/net_test/fake_game.cpp): takrif pertama menang masa dipaut
namespace mcsamp
{
namespace game
{
bool local_onfoot(OnFoot &d, bool)
{
    LocalVehicle v;
    if (ped_dead() || (local_vehicle(v) && v.in_vehicle))
        return false;
    d = Walker;
    return true;
}
bool local_incar(InCar &d)
{
    d = Driver;
    return true;
}
void remote_aim(uint16_t id, bool aiming, bool has_point, float x, float y, float z, bool firing)
{
    if (id == Other)
        Gun = {aiming, has_point, firing, x, y, z};
}
void remote_throw(uint16_t, uint8_t, bool)
{
    Throws.push_back(FakeNow / 1000000);
}
bool remote_jump_out(uint16_t, bool)
{
    ++JumpedOut;
    return true;
}
void remote_incar(uint16_t, uint16_t, const InCar &d)
{
    ++CarPackets;
    Car = d;
}
}  // namespace game
}  // namespace mcsamp

namespace
{
void begin(int32_t rate = 30)
{
    Walker = mcsamp::OnFoot();
    Walker.x = 1958.0f;
    Walker.y = 1343.0f;
    Walker.z = 15.3f;
    Walker.health = 100;
    Driver = mcsamp::game::InCar();
    Driver.x = 1960.0f;
    Driver.y = 1350.0f;
    Driver.z = 15.0f;
    start(rate);
    fake_walk(false);
    frames(60);
    clear();
    Gun = Shown();
    Throws.clear();
    JumpedOut = 0;
    CarPackets = 0;
}

void sit(uint8_t seat)  // kenderaan 5, kerusi server
{
    vehicle_in(5, 1960.0f, 1350.0f, 15.0f);
    call(70, (uint16_t)5, seat);
    frames(20);
    clear();
}

// medan dalam paket yang dihantar (bait pertama = nombor paket)
template <typename T> T field(const std::string &d, size_t at)
{
    return value<T>(d, at + 1);
}

int64_t milliseconds()
{
    return FakeNow / 1000000;
}

void pace()
{
    printf("---- how often we send, at 30 / 60 / 120 FPS (server rate 40 ms + 1 player near = 41 ms)\n");
    for (int seat = -1; seat < 1; ++seat)
        for (unsigned ms : {33u, 16u, 8u})
        {
            begin(40);
            if (seat == 0)
                sit(0);
            const int64_t from = milliseconds();
            while (milliseconds() - from < 10000)
            {
                Walker.x += 0.01f;
                Driver.x += 0.01f;
                frame(ms);
            }
            const size_t n = sent(seat ? 207 : 200);
            char what[100];
            snprintf(what, sizeof(what), "%s, one frame every %u ms: %zu packets in 10 s", seat ? "running" : "driving", ms, n);
            check(what, n >= 238 && n <= 248);
        }
}

void thumb()
{
    printf("---- a thumb that never holds the stick quite still\n");
    begin(40);
    Walker.ud = (uint16_t)-100;
    frames(10);
    clear();
    for (int i = 0; i < 625; ++i)
    {
        Walker.lr = (uint16_t)(int16_t)(i % 7 * 3 - 9);
        Walker.x += 0.01f;
        frame(16);
    }
    check("small movements go at the server's rate, not one packet every frame", sent(207) <= 250);
    const auto at_once = [](const char *what, int lr, int ud) {
        frames(3);
        for (int i = 0; i < 8 && Sent.empty(); ++i)
            frame(8);  // baru sahaja dihantar: yang seterusnya belum masanya
        clear();
        Walker.lr = (uint16_t)(int16_t)lr;
        Walker.ud = (uint16_t)(int16_t)ud;
        Walker.x += 0.01f;
        frame(8);
        const std::string *d = last(207);
        check(what, d && field<int16_t>(*d, 0) == lr && field<int16_t>(*d, 2) == ud);
    };
    at_once("a sharp turn goes in the same frame", 100, -20);
    at_once("letting go goes in the same frame", 0, 0);
    at_once("starting to walk goes in the same frame", 0, -100);
}

void lost_packets()
{
    printf("---- a packet that gets lost\n");
    begin(40);
    frames(100);
    clear();
    Walker.keys = Fire;
    frame(16);
    Walker.keys = 0;
    frame(16);
    check("one tap on the fire button: pressed and released are both sent", sent(207) == 2 && field<uint16_t>(Sent[0].data, 4) == Fire &&
                                                                               field<uint16_t>(Sent[1].data, 4) == 0);
    frames(8);
    check("the released state is sent twice more within 0.13 s", sent(207) == 4 && field<uint16_t>(Sent[3].data, 4) == 0);
    clear();
    frames(20);
    check("then nothing until the half-second repeat", sent(207) == 0);
    frames(20);
    check("which comes", sent(207) == 1);
}

void app_left()
{
    printf("---- the app is left\n");
    begin();
    Walker.vx = 0.2f;
    Walker.ud = (uint16_t)-128;
    Walker.keys = Gas;
    frames(10);
    clear();
    mc_samp_app_left();
    const std::string *d = last(207);
    check("running: a last packet in three copies, standing still", sent(207) == 3 && d && field<uint32_t>(*d, 0) == 0 && field<uint16_t>(*d, 4) == 0 &&
                                                           field<float>(*d, 38) == 0.0f && field<float>(*d, 6) == Walker.x);
    begin();
    sit(0);
    Driver.vx = 0.8f;
    Driver.keys = Gas;
    frames(10);
    clear();
    mc_samp_app_left();
    d = last(200);
    check("driving: a last packet in three copies, the car stands still", sent(200) == 3 && sent(207) == 0 && d && field<uint16_t>(*d, 6) == 0 &&
                                                                 field<float>(*d, 36) == 0.0f && field<float>(*d, 24) == Driver.x);
    begin();
    sit(1);
    frames(10);
    clear();
    mc_samp_app_left();
    check("as a passenger: his seat in three copies", sent(211) == 3 && sent(207) == 0);
    packet(33, nullptr, 0);
    frame(16);
    clear();
    mc_samp_app_left();
    check("not connected: nothing", Sent.empty());
}

// ---------------------------------------------------------------- pemain lain

RakNet::BitStream header(uint16_t id = Other)
{
    RakNet::BitStream bs;
    bs.Write(id);
    return bs;
}

void deliver(uint8_t id, const RakNet::BitStream &bs)
{
    packet(id, bs.GetData(), bs.GetNumberOfBytesUsed());
}

void his_feet(uint16_t keys, uint8_t weapon, uint8_t action = 0)
{
    RakNet::BitStream bs = header();
    bs.Write(false);
    bs.Write(false);
    bs.Write(keys);
    for (float v : {1960.0f, 1343.0f, 15.3f})
        bs.Write(v);
    bs.WriteNormQuat(1.0f, 0.0f, 0.0f, 0.0f);
    bs.Write((uint8_t)0xF0);
    bs.Write(weapon);
    bs.Write(action);
    bs.WriteVector(0.0f, 0.0f, 0.0f);
    bs.Write(false);
    bs.Write(false);
    deliver(ID_PLAYER_SYNC, bs);
}

void his_camera(uint8_t mode, float zoom, float ratio, float up = 0.0f)
{
    RakNet::BitStream bs = header();
    bs.Write(mode);
    for (float v : {0.0f, std::cos(up), std::sin(up), 1960.0f, 1340.0f, 16.0f, 0.0f})  // memandang ke utara
        bs.Write(v);
    bs.Write((uint8_t)(zoom * 63.0f));
    bs.Write((uint8_t)((ratio - 1.0f) * 255.0f));
    deliver(ID_AIM_SYNC, bs);
}

void his_car(float x, float y)
{
    RakNet::BitStream bs = header();
    bs.Write((uint16_t)5);
    for (int i = 0; i < 3; ++i)
        bs.Write((uint16_t)0);
    bs.WriteNormQuat(1.0f, 0.0f, 0.0f, 0.0f);
    for (float v : {x, y, 15.0f})
        bs.Write(v);
    bs.WriteVector(0.0f, 0.0f, 0.0f);
    bs.Write((uint16_t)1000);
    bs.Write((uint8_t)0xF0);
    bs.Write((uint8_t)0);
    for (int i = 0; i < 4; ++i)
        bs.Write(false);
    deliver(ID_VEHICLE_SYNC, bs);
}

float degrees(float side, float front)
{
    return std::atan2(side, front) * 57.29578f;
}

void crosshair()
{
    printf("---- where the other player's gun points\n");
    begin();
    // GTA: silang bidik 0.53 dari kiri, 0.4 dari atas; FOV 70, skrin 16:9
    const float half = std::tan(35.0f / 57.29578f);
    his_camera(53, 1.0f, 16.0f / 9.0f);
    his_feet(Aim, Smg);
    frame(16);
    check("aiming with a point", Gun.aiming && Gun.pointed && !Gun.firing);
    check("a little to the right of the camera's middle", std::fabs(degrees(Gun.x - 1960.0f, Gun.y - 1340.0f) - degrees(half * 0.06f, 1.0f)) < 0.1f);
    check("and above it", std::fabs(degrees(Gun.z - 16.0f, Gun.y - 1340.0f) - degrees(half * 0.2f / (16.0f / 9.0f), 1.0f)) < 0.1f);
    his_camera(53, 0.0f, 4.0f / 3.0f, 0.5f);
    his_feet(Aim, Smg);
    frame(16);
    const float low = std::tan(17.5f / 57.29578f) * 0.2f / (4.0f / 3.0f);
    check("camera looks up, zoomed in, 4:3 screen", std::fabs(degrees(Gun.z - 16.0f, Gun.y - 1340.0f) - (0.5f * 57.29578f + degrees(low, 1.0f))) < 0.1f);
    his_camera(7, 0.0f, 16.0f / 9.0f);
    his_feet(Aim, Sniper);
    frame(16);
    check("a sniper scope points exactly where the camera looks", Gun.pointed && std::fabs(Gun.x - 1960.0f) < 0.01f && std::fabs(Gun.z - 16.0f) < 0.01f);
}

void aim_key()
{
    printf("---- when the other player stops aiming\n");
    begin();
    his_camera(53, 1.0f, 1.7f);
    his_feet(Aim, Colt);
    frames(3);
    check("he aims", Gun.aiming);
    his_feet(0, Colt);
    frame(16);
    check("key released: his arm goes down in the same frame, although his last camera packet still aims", !Gun.aiming);
    his_camera(53, 1.0f, 1.7f);
    frames(5);
    check("a late camera packet from before does not raise it again", !Gun.aiming);
    begin();
    his_camera(53, 1.0f, 1.7f);
    his_feet(0, Colt);
    frame(16);
    check("a client that never sends the key: the camera decides", Gun.aiming);
}

void trigger()
{
    printf("---- his fire key\n");
    begin();
    his_camera(4, 0.0f, 1.7f);
    his_feet(Fire, Smg);
    frame(16);
    check("PC player who fires without aiming: gun up, straight ahead", Gun.aiming && Gun.firing && !Gun.pointed);
    his_feet(Fire, Sniper);
    frame(16);
    check("not with a sniper rifle", !Gun.aiming);

    begin();
    his_camera(53, 1.0f, 1.7f);
    his_feet(Aim, Smg);
    frame(16);
    his_feet(Aim | Fire, Smg);
    his_feet(Aim, Smg);
    frame(16);
    check("pressed and released between two frames: still one shot", Gun.firing);
    frame(16);
    check("only one", !Gun.firing);
    his_feet(Aim | Fire, Smg);
    frames(60);
    check("held: keeps firing for 1 s without news", Gun.firing);
    frames(5);
    check("silent for more than 1 s: he stops firing", !Gun.firing);

    begin();
    his_feet(Fire, Grenade);
    his_feet(0, Grenade);
    frames(20);
    check("a grenade tap inside one frame is thrown", Throws.size() == 2 && Throws[1] - Throws[0] >= 100 && Throws[1] - Throws[0] < 140);
}

void his_seat()
{
    printf("---- his vehicle\n");
    begin();
    vehicle_in(5, 1960.0f, 1350.0f, 15.0f);
    frames(3);
    his_car(1960.0f, 1350.0f);
    frames(3);
    his_car(1961.0f, 1350.0f);
    frame(16);
    check("his packets move the car", CarPackets == 2 && Car.x == 1961.0f);
    call(159, (uint16_t)5, 2060.0f, 1350.0f, 15.0f);
    frame(16);
    his_car(1962.0f, 1350.0f);
    frame(16);
    check("the server moved it 99 m: a packet from the old place is ignored", CarPackets == 2);
    his_car(2060.5f, 1350.0f);
    frame(16);
    his_car(1963.0f, 1350.0f);
    frame(16);
    check("he arrived: every packet counts again", CarPackets == 4);
    call(159, (uint16_t)5, 2160.0f, 1350.0f, 15.0f);
    frames(130);
    his_car(1964.0f, 1350.0f);
    frame(16);
    check("he never arrived: believed again after 2 s", CarPackets == 5);

    mcsamp::game::RemoteSeat s;
    mcsamp::game::remote_remove_from_vehicle(Other);  // GTA: seseorang merampas keretanya
    his_car(1964.0f, 1350.0f);
    frames(60);
    his_car(1964.0f, 1350.0f);
    frame(16);
    check("pulled out by a carjacker: his late packets do not put him back", mcsamp::game::remote_seat(Other, s) && !s.in_vehicle);
    frames(40);
    his_car(1964.0f, 1350.0f);
    frame(16);
    check("he really still drives after 1.5 s: back in", mcsamp::game::remote_seat(Other, s) && s.in_vehicle);
    frames(3);
    his_feet(0, 0, 4);
    frame(16);
    check("on foot with 'leaving a vehicle': he jumps out now", JumpedOut == 1);
}
}  // namespace

int main()
{
    scenario_begin();
    pace();
    thumb();
    lost_packets();
    app_left();
    crosshair();
    aim_key();
    trigger();
    his_seat();
    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
