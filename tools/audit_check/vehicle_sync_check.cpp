// C++, tools/audit_check/vehicle_sync_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// Kenderaan yang pemain lain pandu, urutan paket yang dijumpai dalam log telefon 24 Dis 2026 (server UIF): SetVehiclePos
// sampai kepada kita sebelum pemandunya, paketnya yang lama menarik kenderaan tu balik 449 m; SetVehicleZAngle 20 kali sesaat;
// laju dan pusingan yang melampau dari client yang rosak.
//
// Dibina sama dengan audit_check.cpp. Keluar 1 kalau ada yang gagal.
#include "../net_test/offline_rpc.h"

#include "../../mc/samp/core/game.h"
#include "../../mc/samp/core/numbers.h"
#include "../../mc/samp/core/remote_players.h"
#include "../../mc/samp/core/sync_report.h"
#include "../../mc/samp/core/vehicles.h"

#include "PacketEnumerations.h"

namespace
{
constexpr uint16_t Driver = 5, Car = 40;

void joins(uint16_t id)
{
    mcsamp::Player &p = const_cast<mcsamp::Player &>(mcsamp::player(id));
    p.present = true;
    snprintf(p.name, sizeof(p.name), "Driver_%u", (unsigned)id);
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint8_t)255);
    bs.Write((uint32_t)7);
    write_floats(bs, {100.0f, 100.0f, 3.0f, 0.0f});
    bs.Write((uint32_t)0xFF8800FF);
    bs.Write((uint8_t)4);
    for (int i = 0; i < 11; i++)
        bs.Write((uint16_t)999);
    receive(&RPC_WorldPlayerAdd, bs);
}

void vehicle_appears(uint16_t id, float x, float y)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint32_t)411);
    write_floats(bs, {x, y, 3.0f, 0.0f});
    bs.Write((uint8_t)1);
    bs.Write((uint8_t)1);
    bs.Write(1000.0f);
    for (int i = 0; i < 60; ++i)  // interior, kerosakan, siren, komponen, warna: 0
        bs.Write((uint8_t)0);
    receive(&RPC_WorldVehicleAdd, bs);
}

void deliver(RakNet::BitStream &bs)
{
    Packet p = Packet();
    p.data = bs.GetData();
    p.length = bs.GetNumberOfBytesUsed();
    mcsamp::vehicles_packet(&p);
}

void drives(float x, float y, float vx = 0.1f)  // paket 200 dari server
{
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_VEHICLE_SYNC);
    bs.Write(Driver);
    bs.Write(Car);
    for (int i = 0; i < 3; ++i)
        bs.Write((uint16_t)0);
    bs.WriteNormQuat(1.0f, 0.0f, 0.0f, 0.0f);
    write_floats(bs, {x, y, 3.0f});
    bs.WriteVector(vx, 0.0f, 0.0f);
    bs.Write((uint16_t)1000);
    bs.Write((uint8_t)0xFF);
    bs.Write((uint8_t)0);
    for (int i = 0; i < 4; ++i)
        bs.Write(false);
    deliver(bs);
}

void server_moves(float x, float y)
{
    RakNet::BitStream bs;
    bs.Write(Car);
    write_floats(bs, {x, y, 3.0f});
    receive(&RPC_ScrSetVehiclePos, bs);
}

void server_turns(float angle)
{
    RakNet::BitStream bs;
    bs.Write(Car);
    bs.Write(angle);
    receive(&RPC_ScrSetVehicleZAngle, bs);
}

float car_x()
{
    mcsamp::game::VehicleInfo v;
    return mcsamp::game::vehicle_info(Car, v) ? v.pos[0] : NAN;
}

float car_speed()
{
    mcsamp::game::UnoccupiedState s;
    return mcsamp::game::vehicle_unoccupied(Car, s) ? std::fabs(s.d.vx) : NAN;
}
}  // namespace

int main()
{
    using namespace mcsamp;
    RakClientInterface *const k = fake_client();
    register_remote_rpcs(k);
    register_vehicle_rpcs(k);
    joins(Driver);
    vehicle_appears(Car, 100.0f, 100.0f);
    drives(100.0f, 100.0f);
    check("another player drives the vehicle", vehicles_remote_drives(Driver, Car) && car_x() == 100.0f);

    server_moves(600.0f, 100.0f);
    drives(101.0f, 100.0f);  // dihantar sebelum dia terima RPC yang sama
    drives(102.0f, 100.0f);
    check("SetVehiclePos: his older packets do not pull the vehicle back", car_x() == 600.0f);
    drives(601.0f, 100.0f);
    check("    his first packet from the new place counts", car_x() == 601.0f);
    drives(140.0f, 100.0f);
    check("    after that he goes where he likes", car_x() == 140.0f);

    server_moves(600.0f, 100.0f);
    drives(141.0f, 100.0f);
    const bool waits = car_x() == 600.0f;
    usleep(1600000);
    drives(142.0f, 100.0f);
    check("    his game never moved: after 1.5 s his packets count again", waits && car_x() == 142.0f);

    server_moves(143.5f, 100.0f);
    drives(142.4f, 100.0f);
    check("    a small correction does not wait for anything", car_x() == 142.4f);

    const size_t turned = count_log("FAKE vehicle_zangle");
    drives(142.0f, 100.0f);
    for (int i = 0; i < 200; ++i)
        server_turns((float)i);
    check("SetVehicleZAngle while he drives: it comes with his packets", count_log("FAKE vehicle_zangle") == turned);
    check("    200 of them are 23 lines in the log", count_log("SetVehicleZAngle id") < 30);
    usleep(600000);
    server_turns(90.0f);
    check("    he is silent (paused): the server's angle is used at once", count_log("FAKE vehicle_zangle id 40 90.0") == 1);

    drives(142.0f, 100.0f);
    server_moves(700.0f, 100.0f);
    server_turns(270.0f);
    drives(143.0f, 100.0f);
    check("moved and turned at once (start of a race): both at once", car_x() == 700.0f && count_log("FAKE vehicle_zangle id 40 270.0") == 1);
    drives(700.0f, 100.0f);

    drives(142.0f, 100.0f, 1.0e15f);
    check("a speed of 1e15 is cut to one GTA can add up", car_speed() <= SpeedMax * 1.001f && car_speed() > SpeedMax * 0.99f);
    float x = 3.0f, y = -40.0f, z = 0.0f;
    check("    the direction stays", speed_value(x, y, z) && std::fabs(y + SpeedMax) < 0.001f && std::fabs(x - 1.5f) < 0.001f);
    x = NAN;
    check("    not a number is refused", !speed_value(x, y, z));

    SyncMeter m;
    m.add(3, 1.0f);
    m.add(900, 3.0f);
    m.add(3, 2.0f);
    check("sync summary: players, average and the worst one", m.players() == 2 && m.total / m.frames == 2.0f && m.most_id == 900);
    SyncOnFoot = m;
    sync_report_process(1000);
    SyncOnFoot = m;
    sync_report_received(207, 2000);
    sync_report_received(207, 2300);
    sync_report_sent(200);
    sync_report_process(11001);
    check("    one line every 10 s", count_log("sync, last 10 s: on foot: 2 players, 2.00 m off on average, 3.00 m at most (id 900), 0 jumps; driving: nobody; "
                                               "received 207 x2, longest silence 300 ms; sent 200 x1") == 1);
    SyncOnFoot.off = true;
    SyncOnFoot.add(5, 40.0f);
    SyncOnFoot.jump();
    check("    the map is open: not counted", SyncOnFoot.frames == 0 && SyncOnFoot.jumps == 0);
    SyncOnFoot.off = false;
    SyncOnFoot.add(5, 1.0f);
    SyncOnFoot.jump();
    sync_report_received(207, 77000);  // app di latar 66 saat
    sync_report_process(77001);
    check("    the app was in the background: that silence is not the network's",
          count_log("at most (id 5), 1 jumps; driving: nobody; received 207 x1, longest silence 0 ms") == 1);

    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
