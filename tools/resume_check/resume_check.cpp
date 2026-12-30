// C++, tools/resume_check/resume_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// Log telefon user 24 Dis 2026: app ditinggalkan 25 minit, balik terus "You are banned from this server"; ketikan skrin pilih
// kelas hilang semasa menunggu server (ping 200 ms); kenderaan tenggelam dilapor sekali sahaja. Game + sambungan + jam palsu
// dari ujian fuzz; server palsu boleh berhenti menjawab.
//
//   g++ -std=gnu++17 -w -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat
//       -o resume_check tools/resume_check/resume_check.cpp
//       <semua .o samp_test kecuali samp_test.o dan RakNetworkFactory.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#include "../fuzz_check/scenario.h"

#include "PacketEnumerations.h"

namespace
{
constexpr uint8_t Banned = ID_CONNECTION_BANNED, Odd = ID_MODIFIED_PACKET;

bool in_state(mcsamp::State s)
{
    return mcsamp::state() == s;
}

void away(unsigned seconds)
{
    FakeNow += (int64_t)seconds * 1000000000;
    frame(16);
}

// berapa ms sampai ujian jadi benar (had 60 s)
template <typename F> unsigned until(F done)
{
    unsigned ms = 0;
    for (; ms < 60000 && !done(); ms += 16)
        frame(16);
    return ms;
}

void connected()
{
    ServerAnswers = true;
    start();
    fake_walk(true);
    frames(20);
    clear();
    Pings = Connects = Disconnects = 0;
}

void from_background()
{
    printf("---- back from the background\n");
    connected();
    frames(60);
    check("while playing: sync is sent", sent(207) > 5);
    FakeNow += 4900ll * 1000000;
    clear();
    frames(30);
    check("a hitch of 4.9 s: nothing is held back", sent(207) > 3 && Pings == 0);

    connected();
    away(60);
    mcsamp::chat_send("typed while checking");
    frames(17);
    check("back after 60 s: nothing is sent for 0.3 s", Sent.empty() && Pings == 0);
    const unsigned ms = until([] { return Pings > 0; });
    frames(2);
    check("the server is asked, its answer ends the check", ms < 100 && logged("still connected after 60.0 s away") == 1);
    check("a chat line typed meanwhile is sent then", sent(1101) == 1);
    clear();
    frames(30);
    check("sync goes on, same connection", sent(207) > 3 && Connects == 0 && in_state(mcsamp::State::Connected) &&
                                               mcsamp::local_player_spawned());

    connected();
    ServerAnswers = false;
    away(1500);
    mcsamp::chat_send("never sent");
    const unsigned lost = until([] { return !in_state(mcsamp::State::Connected); });
    check("back after 25 min, server silent: given up after 2.5 s", lost > 2300 && lost < 2700);
    check("nothing was sent on the dead connection", Sent.empty());
    check("the reason is in the log", logged("gave up waiting while the app was away (1500 s)") == 1);
    check("no old message is kept for the next connection", (frames(5), sent(1101) == 0));
    check("connected again at once", Connects == 1 && in_state(mcsamp::State::Connecting));

    connected();
    ServerAnswers = false;
    away(12);
    const unsigned slow = until([] { return !in_state(mcsamp::State::Connected); });
    check("back after 12 s: the server gets 5 s (phone radio wakes up slowly)", slow > 4800 && slow < 5200);
}

void refused()
{
    printf("---- address refused for 10 s, or a real ban\n");
    connected();
    ServerAnswers = false;
    away(300);
    until([] { return Connects == 1; });
    packet(Banned, nullptr, 0);
    frame(16);
    check("refused after losing the server: not final", in_state(mcsamp::State::WaitConnect) && logged("UI cst") > 0 &&
                                                              logged("You are banned") == 0);
    const unsigned wait = until([] { return Connects == 2; });
    check("the next attempt comes after the 10 s refusal", wait > 10900 && wait < 11200);
    ServerAnswers = true;
    init_game();
    check("connected again", in_state(mcsamp::State::Connected));

    // ban sebenar: balasan sama setiap kali
    connected();
    packet(33, nullptr, 0);
    frame(16);
    clear();
    Connects = 0;
    for (int i = 1; i <= 3; i++)
    {
        until([i] { return (int)Connects == i; });
        packet(Banned, nullptr, 0);
        frame(16);
    }
    check("refused three times in a row = banned", in_state(mcsamp::State::Rejected) && logged("You are banned from this server") == 1);
    frames(2000);
    check("no more attempts after that", Connects == 3);
}

void odd_packets()
{
    printf("---- data that is not a message (packet 38)\n");
    connected();
    packet(Odd, nullptr, 0);
    frame(16);
    check("one odd packet: the server is asked", logged("checking that it still knows us") == 1);
    frames(40);
    check("it answers: nothing changes", in_state(mcsamp::State::Connected) && Connects == 0 && sent(207) > 3);
    for (int i = 0; i < 50; i++)
    {
        packet(Odd, nullptr, 0);
        frame(16);
    }
    check("many odd packets while it answers: asked once in 10 s", in_state(mcsamp::State::Connected) &&
                                                                      logged("checking that it still knows us") == 1);
    connected();
    frames(700);
    ServerAnswers = false;
    clear();
    unsigned answers = 0;  // server yang menolak alamat kita balas setiap datagram begini
    const unsigned ms = until([&] {
        packet(Odd, nullptr, 0);
        return ++answers > 1 && !in_state(mcsamp::State::Connected);
    });
    check("only odd packets: lost within 0.5 s", ms < 500 && logged("refuses our address for 10 s") == 1);
    Incoming.clear();
    const unsigned wait = until([] { return Connects == 1; });
    check("connected again after the refusal", wait > 10900 && wait < 11200);
}

void class_reply(uint8_t allowed, int32_t skin)
{
    RakNet::BitStream bs;
    bs.Write(allowed);
    bs.Write((uint8_t)255);
    bs.Write(skin);
    bs.Write((uint8_t)0);
    for (float v : {1958.0f, 1343.0f, 15.3f, 270.0f})
        bs.Write(v);
    for (int32_t v : {24, 31, 0, 50, 100, 0})
        bs.Write(v);
    rpc(128, bs);
}

int asked_class()
{
    const std::string *d = last(1128);
    return d ? value<int32_t>(*d, 0) : -1;
}

void class_taps()
{
    printf("---- class selection taps while the server answers\n");
    packet(33, nullptr, 0);
    frame(16);
    clear();
    init_game();  // 3 kelas
    frames(3);
    check("the screen asks for class 0", sent(1128) == 1 && asked_class() == 0);
    mc_ui_receive("sp_next", "");
    mc_ui_receive("sp_next", "");
    frame(16);
    check("two taps before the answer: kept, the number moves at once", sent(1128) == 1 && logged("{\"v\":1,\"c\":3,\"n\":3,\"s\":-1}") == 1);
    class_reply(1, 10);
    check("the answer comes: class 2 is asked", sent(1128) == 2 && asked_class() == 2);
    mc_ui_receive("sp_prev", "");
    mc_ui_receive("sp_spawn", "");
    frame(16);
    check("back and SPAWN before the next answer: nothing yet", sent(1128) == 2 && sent(1129) == 0);
    class_reply(1, 30);
    check("class 1 is asked first", sent(1128) == 3 && asked_class() == 1 && sent(1129) == 0);
    class_reply(1, 20);
    check("then the spawn", sent(1129) == 1);
    mc_ui_receive("sp_spawn", "");
    frame(16);
    check("a second SPAWN tap waits for the server", sent(1129) == 1);

    packet(33, nullptr, 0);
    frame(16);
    clear();
    init_game();
    frames(3);
    mc_ui_receive("sp_next", "");
    mc_ui_receive("sp_spawn", "");
    frame(16);
    class_reply(0, 10);
    frame(16);
    check("the server does not allow the class: kept taps are dropped", sent(1128) == 1 && sent(1129) == 0);
    mc_ui_receive("sp_spawn", "");
    frame(16);
    check("and a new tap is ignored", sent(1129) == 0 && logged("class selection button ignored") == 1);
    class_reply(1, 10);
    mc_ui_receive("sp_next", "");
    mc_ui_receive("sp_prev", "");
    frame(16);
    class_reply(1, 20);
    check("forward and back: asked again for the class on the screen", asked_class() == 0);
    class_reply(1, 10);
    check("nothing is left over", sent(1129) == 0 && sent(1128) == 3);
}

void vehicle_pos(uint16_t id, float z)
{
    call(159, id, 1960.0f, 1350.0f, z);
    frames(3);
}

void sunk_vehicle()
{
    printf("---- a vehicle that sinks\n");
    connected();
    fake_walk(false);
    vehicle_in(5, 1960.0f, 1350.0f, 15.0f);
    call(70, (uint16_t)5, (uint8_t)0);
    frames(5);
    clear();
    vehicle_pos(5, -5.0f);
    frames(100);
    check("reported once while we sit in it", sent(1136) == 1);
    vehicle_pos(5, 15.0f);
    vehicle_pos(5, -5.0f);
    frames(100);
    check("lifted out by the server and sunk again: reported again", sent(1136) == 2);
    call(71);
    frames(100);
    call(70, (uint16_t)5, (uint8_t)0);
    frames(100);
    check("driven again under water: reported again (PC)", sent(1136) == 3);
    call(71);
    frames(100);
    vehicle_pos(5, 15.0f);
    vehicle_pos(5, -5.0f);
    check("sunk again after the report without a driver: not ours any more", sent(1136) == 3);
}
}  // namespace

int main()
{
    scenario_begin();
    from_background();
    refused();
    odd_packets();
    class_taps();
    sunk_vehicle();
    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
