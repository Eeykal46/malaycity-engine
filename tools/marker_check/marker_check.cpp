// C++, tools/marker_check/marker_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// Pickup, checkpoint dan ikon peta S14 dipacu dengan RPC yang dibuat di sini, untuk kes yang urutan /s14 tak sentuh:
// lebih 620 pickup, radar GTA penuh, id / jenis / kedudukan salah, paket pendek, id dicipta semula, putus sambungan.
//
//   g++ -std=gnu++17 -w -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat
//       -o marker_check tools/marker_check/marker_check.cpp <semua .o samp_test kecuali samp_test.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#include "../net_test/offline_rpc.h"

#include <cmath>

int &fake_radar_used();  // fake_game.cpp: slot radar GTA yang dipakai

namespace
{
void create_pickup(int32_t id, int32_t model, int32_t type, std::initializer_list<float> pos)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write(model);
    bs.Write(type);
    write_floats(bs, pos);
    receive(&RPC_Pickup, bs);
}

void destroy_pickup(int32_t id)
{
    RakNet::BitStream bs;
    bs.Write(id);
    receive(&RPC_DestroyPickup, bs);
}

void frames(int n)
{
    while (n--)
    {
        mcsamp::game::process();
        mcsamp::pickups_process();
        mcsamp::map_markers_process();
    }
}

void checkpoint(std::initializer_list<float> pos_size)
{
    RakNet::BitStream bs;
    write_floats(bs, pos_size);
    receive(&RPC_SetCheckpoint, bs);
}

void race(uint8_t type, std::initializer_list<float> pos_next_size)
{
    RakNet::BitStream bs;
    bs.Write(type);
    write_floats(bs, pos_next_size);
    receive(&RPC_SetRaceCheckpoint, bs);
}

void map_icon(uint8_t slot, uint8_t icon, uint32_t color, uint8_t style, float x = 5.0f)
{
    RakNet::BitStream bs;
    bs.Write(slot);
    write_floats(bs, {x, 6.0f, 7.0f});
    bs.Write(icon);
    bs.Write(color);
    bs.Write(style);
    receive(&RPC_ScrSetMapIcon, bs);
}

void remove_map_icon(uint8_t slot)
{
    RakNet::BitStream bs;
    bs.Write(slot);
    receive(&RPC_ScrDisableMapIcon, bs);
}

void empty(int *rpc)
{
    RakNet::BitStream bs;
    receive(rpc, bs);
}
}  // namespace

int main()
{
    using namespace mcsamp;
    RakClientInterface *const k = fake_client();
    register_pickup_rpcs(k);
    register_map_marker_rpcs(k);
    const float nan = NAN;

    // ---- pickup (pemain di 0, 0, 0)
    create_pickup(5, 1273, 1, {0.5f, 0.0f, 0.0f});
    frames(12);
    check("standing on a pickup reports it at once, once", count_log("PickUpPickup: id 5 ") == 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    frames(12);
    check("still standing after 1.5 s: no new report", count_log("PickUpPickup: id 5 ") == 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    frames(12);
    check("still standing after 2.2 s: reported again like SA-MP", count_log("PickUpPickup: id 5 ") == 2);
    create_pickup(5, 1274, 1, {50.0f, 0.0f, 0.0f});
    std::this_thread::sleep_for(std::chrono::milliseconds(2200));
    frames(12);
    check("the same id created again somewhere else replaces the old pickup",
          pickups_count() == 1 && count_log("PickUpPickup: id 5 ") == 2);

    create_pickup(-1, 1273, 1, {0.0f, 0.0f, 0.0f});
    create_pickup(4096, 1273, 1, {0.0f, 0.0f, 0.0f});
    create_pickup(6, 1273, 1, {nan, 0.0f, 0.0f});
    {
        RakNet::BitStream shorter;
        shorter.Write((int32_t)7);
        shorter.Write((int32_t)1273);
        receive(&RPC_Pickup, shorter);
        empty(&RPC_DestroyPickup);
    }
    destroy_pickup(4096);
    destroy_pickup(9);
    check("bad ids, positions and short packets create nothing", pickups_count() == 1);
    create_pickup(6, 1273, 0, {0.0f, 0.0f, 0.0f});
    create_pickup(6, 1273, 256, {0.0f, 0.0f, 0.0f});  // GTA simpan satu bait: 256 = 0
    frames(12);
    check("type 0 is known but not shown", pickups_count() == 2 && count_log("type 0 is not shown") == 2 &&
          count_log("PickUpPickup: id 6 ") == 0);
    destroy_pickup(5);
    destroy_pickup(6);
    check("destroyed", pickups_count() == 0);

    for (int id = 0; id < 700; id++)
        create_pickup(id, 1273, 1, {id < 690 ? 100.0f + id : 0.0f, 0.0f, 0.0f});
    frames(200);
    check("700 pickups: 620 in GTA, the last ones wait", pickups_count() == 700 && count_log("PickUpPickup: id 69") == 0);
    for (int id = 0; id < 100; id++)
        destroy_pickup(id);
    frames(200);
    check("free slots go to the waiting pickups", count_log("PickUpPickup: id 69") == 10);
    pickups_reset();
    check("disconnect removes all", pickups_count() == 0);
    create_pickup(4095, 348, 3, {0.0f, 0.0f, 0.0f});
    frames(12);
    check("a pickup GTA removed by itself (type 3) is reported once and destroyed later without harm",
          count_log("PickUpPickup: id 4095 ") == 1 && count_log("FAKE pickup model 348 type 3 taken by GTA, gone") == 1);
    create_pickup(1, 1273, 1, {0.0f, 0.0f, 0.0f});  // slot GTA yang sama dipakai semula
    destroy_pickup(4095);
    frames(12);
    check("its old handle does not touch the pickup that got the slot", count_log("PickUpPickup: id 1 ") == 1);
    pickups_reset();

    // ---- checkpoint
    checkpoint({1.0f, 2.0f, 3.0f, 4.0f});
    frames(3);
    check("checkpoint: cylinder and one red square", count_log("FAKE checkpoint cylinder at 1.00 2.00 3.00, radius 4.00") == 1 &&
          count_log("square AA0000FF scale 3 at 1.00 2.00 3.00, short range") == 1 && fake_radar_used() == 1);
    checkpoint({nan, 2.0f, 3.0f, 4.0f});
    checkpoint({9.0f, 2.0f, 3.0f});  // tiada saiz
    frames(3);
    check("bad checkpoint packets change nothing", count_log("FAKE checkpoint cylinder") == 1 && fake_radar_used() == 1);
    checkpoint({9.0f, 2.0f, 3.0f, 1.0f});
    frames(3);
    check("moved checkpoint: still one square", count_log("FAKE checkpoint cylinder at 9.00") == 1 && fake_radar_used() == 1);
    empty(&RPC_DisableCheckpoint);
    empty(&RPC_DisableCheckpoint);
    frames(3);
    check("disabled twice: nothing left", count_log("FAKE checkpoint cylinder gone") == 1 && fake_radar_used() == 0);

    race(0, {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f});
    race(9, {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f});
    race(1, {nan, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f});
    check("race type 9 or a bad position is ignored", count_log("FAKE race checkpoint 1 created: type 0") == 1 &&
          count_log("FAKE race checkpoint 2 created") == 0 && fake_radar_used() == 1);
    race(1, {1.0f, 2.0f, 3.0f, nan, nan, nan, 7.0f});
    check("the next race checkpoint replaces the old one, a bad next point is not used",
          count_log("FAKE race checkpoint 1 removed") == 1 &&
          count_log("FAKE race checkpoint 2 created: type 1 at 1.00 2.00 3.00, next 1.00 2.00 3.00") == 1 && fake_radar_used() == 1);
    empty(&RPC_DisableRaceCheckpoint);
    check("race checkpoint disabled", count_log("FAKE race checkpoint 2 removed") == 1 && fake_radar_used() == 0);

    // ---- ikon peta
    map_icon(0, 0, 0xFF3355FF, 1);
    map_icon(1, 0, 3, 0);
    map_icon(2, 0, 1005, 9);
    check("coloured squares: RGBA (scale 3), player colour (scale 2), checkpoint colour; unknown style = local",
          count_log("square FF3355FF scale 3 at 5.00 6.00 7.00") == 1 && count_log("square DC143CFF scale 2") == 1 &&
          count_log("square AA0000FF scale 3 at 5.00 6.00 7.00, short range") == 1);
    map_icon(3, 56, 0, 1);
    map_icon(4, 255, 0, 2);
    map_icon(5, 63, 0, 3);
    check("icons GTA cannot name become the cash icon; styles 2 and 3 add a cylinder",
          count_log("sprite 52 at 5.00 6.00 7.00") == 2 && count_log("sprite 52 at 5.00 6.00 7.00, short range, red cylinder") == 1 &&
          count_log("sprite 63 at 5.00 6.00 7.00, red cylinder") == 1);
    map_icon(100, 30, 0, 0);
    map_icon(6, 30, 0, 0, nan);
    remove_map_icon(100);
    remove_map_icon(99);
    check("bad slots and positions are ignored", map_icons() == 6 && fake_radar_used() == 6);
    map_icon(5, 30, 0, 0);
    remove_map_icon(3);
    check("a used slot is replaced, a removed one is gone", map_icons() == 5 && fake_radar_used() == 5);

    fake_radar_used() = 250;
    map_icon(7, 31, 0, 1);
    checkpoint({1.0f, 1.0f, 1.0f, 2.0f});
    frames(130);
    check("radar full: icon and checkpoint wait", count_log("sprite 31") == 0 && count_log("no free slot for a server marker") == 1);
    fake_radar_used() = 20;
    frames(130);
    check("they appear when a slot is free", count_log("sprite 31") == 1 && fake_radar_used() == 22);
    fake_radar_used() = 7;  // 6 ikon + checkpoint
    map_markers_reset();
    frames(3);
    check("disconnect removes all", map_icons() == 0 && fake_radar_used() == 0 && count_log("FAKE checkpoint cylinder gone") == 2);

    map_clicked(10.0f, 20.0f);
    check("a map click without a server sends nothing", count_log("ClickMap") == 0);

    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
