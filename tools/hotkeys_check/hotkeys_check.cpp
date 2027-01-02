// C++, tools/hotkeys_check/hotkeys_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// Kekunci yang SA-MP PC baca sendiri (source/samp/core/hotkeys.cpp, docs/KAJIAN_R5.md): anak panah + SHIFT dalam pilih kelas, F4, F5
// (statistik, net_stats.cpp), F7, F9, F10, menu server dengan papan kekunci, kekunci voice, dan app ditutup. Game + sambungan + jam palsu dari ujian fuzz. Keluar 1 kalau ada
// yang gagal.
#include "../fuzz_check/scenario.h"

#include "../../source/samp/core/dialogs.h"
#include "../../source/samp/core/extension.h"
#include "../../source/samp/core/hotkeys.h"
#include "../../source/samp/core/local_player.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>

void fake_press(char key);  // fake_game.cpp

namespace
{
void disconnected()
{
    packet(33 /* ID_CONNECTION_LOST */, nullptr, 0);
    frame(16);
    for (Packet *p : Incoming)
        free_packet(nullptr, p);
    Incoming.clear();
}

void class_answer(bool allowed)
{
    RakNet::BitStream bs;
    bs.Write((uint8_t)allowed);
    if (allowed)
        spawn_info(bs);
    rpc(128, bs);
}

int ask_class()  // kelas yang diminta terakhir, -1 = tiada
{
    const std::string *d = last(1128);
    return d ? value<int32_t>(*d, 0) : -1;
}

void show_dialog(const char *text)
{
    RakNet::BitStream bs;
    bs.Write((int16_t)4);
    bs.Write((uint8_t)0);
    for (const char *s : {text, "OK", ""})
    {
        bs.Write((uint8_t)strlen(s));
        bs.Write(s, (int)strlen(s));
    }
    stringCompressor->EncodeString(text, 4096, &bs);
    rpc(61, bs);
}

void class_selection()
{
    printf("---- class selection: arrows and SHIFT\n");
    disconnected();
    clear();
    check("nothing to choose yet: the arrows belong to the game", !mc_samp_key("left", 1) && !mc_samp_key("left", 0));
    init_game();
    frames(5);
    class_answer(true);
    check("class 1 is asked for", ask_class() == 0);
    clear();
    check("the keys are SA-MP's now", mc_samp_key("right", 1));
    frames(60);
    check("the first 2 seconds: ignored", !sent(1128));
    for (int i = 0; i < 80 && !sent(1128); i++)
        frame(16);
    check("still held after that: the next class", ask_class() == 1 && sent(1128) == 1);
    class_answer(true);
    frames(14);
    check("held, 224 ms later: not yet", sent(1128) == 1);
    frames(3);
    check("250 ms: the next one", ask_class() == 2 && sent(1128) == 2);
    frames(40);
    check("held while the server has not answered: it waits", sent(1128) == 2);
    check("the release goes to the game too", !mc_samp_key("right", 0));
    class_answer(true);
    frames(40);
    check("released: it stops", sent(1128) == 2);
    mc_samp_key("left", 1);
    frames(2);
    check("LEFT at once: the class before", ask_class() == 1);
    mc_samp_key("left", 0);
    mc_samp_key("left", 1);
    frames(1);
    mc_samp_key("left", 0);
    frames(5);
    check("a tap before the answer waits for it", ask_class() == 1);
    class_answer(true);
    frames(2);
    check("and is not lost", ask_class() == 0);
    class_answer(true);
    frames(30);
    clear();
    mc_samp_key("right", 1);
    mc_samp_key("right", 0);
    frames(2);
    check("a tap that begins and ends inside one slow frame counts", sent(1128) == 1 && ask_class() == 1);
    class_answer(true);
    frames(30);
    clear();
    show_dialog("rules");
    mc_samp_key("right", 1);
    mc_samp_key("right", 0);
    mc_samp_key("left", 1);
    mc_samp_key("shift", 1);
    frames(60);
    check("a dialog is open: neither", !sent(1128) && !sent(1129));
    mc_samp_key("left", 0);
    mc_samp_key("shift", 0);
    show_dialog(" ");
    mc_ui_receive("dlg_resp", "[4,1,-1,\"\"]");
    frames(5);
    clear();
    mc_samp_key("shift", 1);
    frames(200);
    check("SHIFT held for 3 seconds: one spawn request", sent(1129) == 1);
    RakNet::BitStream no;
    no.Write((uint8_t)0);
    rpc(129, no);
    frames(200);
    check("the server said no: not asked again until SHIFT is pressed again", sent(1129) == 1);
    mc_samp_key("shift", 0);
    mc_samp_key("shift", 1);
    frames(5);
    check("pressed again: asked again", sent(1129) == 2);
    RakNet::BitStream yes;
    yes.Write((uint8_t)2);
    rpc(129, yes);
    frames(5);
    check("spawned", sent(1052) == 1 && !mcsamp::local_player_class_screen());
    mc_samp_key("shift", 0);
    clear();
    check("playing: SHIFT and the arrows belong to the game", !mc_samp_key("shift", 1) && !mc_samp_key("right", 1));
    frames(100);
    check("and choose nothing", !sent(1128) && !sent(1129));
    mc_samp_key("shift", 0);
    mc_samp_key("right", 0);
}

// Ditekan, dan thread game membaca baris gilirnya
void key(const char *name, int down)
{
    mc_samp_key(name, down);
    mcsamp::hotkeys_process();
}

void f_keys()
{
    printf("---- F4, F7, F9, F10\n");
    start();
    frames(5);
    clear();
    key("f4", 1);
    key("f4", 0);
    key("f4", 1);
    check("F4: told once", logged("Returning to class selection after next death") == 1);
    key("f7", 1);
    key("f7", 0);
    check("F7: chat without outline, HUD stays", logged("UI chat_mode 1") == 1 && logged("FAKE hud_off 0") == 1);
    clear();
    key("f7", 1);
    check("F7 again: chat and HUD hidden", logged("UI chat_mode 0") == 1 && logged("FAKE hud_off 1") == 1);
    clear();
    key("f10", 1);
    key("f10", 1);
    check("F10 held: everything hidden", logged("UI clean 1") == 1);
    key("f10", 0);
    check("released: back, but the HUD stays hidden by F7", logged("UI clean 0") == 1 && logged("FAKE hud_off 1") == 2 && logged("FAKE hud_off 0") == 0);
    clear();
    mc_ui_receive("ready", "[]");
    frame(16);
    check("the page was loaded again: told once more", logged("UI chat_mode 0") == 1 && logged("UI kf_on") == 0);
    clear();
    mc_ui_receive("hotkey", "[\"f7\",1]");
    frame(16);
    check("F7 pressed in an open panel: normal again", logged("UI chat_mode 2") == 1 && logged("FAKE hud_off 0") == 1);
    mc_ui_receive("hotkey", "[\"f7\",0]");
    frame(16);
    check("its release does nothing", logged("UI chat_mode") == 1);
    clear();
    mc_ui_receive("hotkey", "[\"list\",1]");
    frame(16);
    check("the player list is open: the HUD is hidden", logged("FAKE hud_off 1") == 1);
    mc_ui_receive("hotkey", "[\"list\",0]");
    frame(16);
    check("closed: it is back", logged("FAKE hud_off 0") == 1);
    mc_ui_receive("hotkey", "[\"list\",1]");
    mc_ui_receive("ready", "[]");
    frame(16);
    check("the page was loaded again with the list open: back too", logged("FAKE hud_off 0") == 2);
    key("f9", 1);
    key("f9", 0);
    check("F9: kill feed off", logged("UI kf_on 0") == 1);
    key("f9", 1);
    check("F9: on", logged("UI kf_on 1") == 1);
    key("f3", 1);
}

// ---- F5
double stat(const char *name)  // dari mesej "stats" terakhir, -1000 = tiada
{
    const std::string key = std::string("\"") + name + "\":";
    for (size_t i = Lines.size(); i-- > 0;)
        if (Lines[i].find("UI stats {") != std::string::npos)
        {
            const size_t at = Lines[i].find(key);
            return at == std::string::npos ? -1000 : atof(Lines[i].c_str() + at + key.size());
        }
    return -1000;
}

bool near_to(double value, double wanted, double off)
{
    return value > wanted - off && value < wanted + off;
}

std::vector<double> graph(int which)  // 0 FPS, 1 ping, 2 turun, 3 naik; dari mesej terakhir
{
    std::vector<double> points;
    for (size_t i = Lines.size(); i-- > 0;)
    {
        size_t at = Lines[i].find("\"h\":[[");
        if (at == std::string::npos)
            continue;
        for (at += 5; which-- > 0;)
            at = Lines[i].find('[', at + 1);
        for (const char *p = Lines[i].c_str() + at; *p == '[' || *p == ',';)
        {
            char *end;
            points.push_back(strtod(p + 1, &end));
            p = end;
        }
        break;
    }
    return points;
}

void traffic(int n, unsigned received, unsigned sent, unsigned resent)  // bait setiap frame
{
    for (int i = 0; i < n; i++)
    {
        Stats.bitsReceived += received * 8;
        Stats.totalBitsSent += sent * 8;
        Stats.messagesTotalBitsResent += resent * 8;
        frame(16);
    }
}

void statistics()
{
    printf("---- F5: statistics\n");
    start();
    for (uint16_t id = 1; id <= 3; id++)
    {
        vehicle_in(id, 10.0f * id, 0.0f, 3.0f);
        object_in(id, 1337, 0.0f, 10.0f * id, 3.0f);
    }
    remote_in(7, 5.0f, 5.0f, 3.0f);  // start() sudah letak seorang
    Stats.connectionStartTime = 1000;
    Stats.bitsReceived = 0xFFFFFF00u;  // 512 MB sudah diterima: kaunter 32-bit pusing balik di tengah ujian
    traffic(130, 320, 96, 0);
    check("nobody asked: nothing is sent to the page, the server is not pinged", !logged("UI stats") && !Pings);
    clear();
    key("f5", 1);
    check("F5: the numbers are there at once", logged("UI stats {") == 1);
    check("and the HUD of GTA is hidden", logged("FAKE hud_off 1") == 1);
    check("62 frames a second", near_to(stat("fps"), 62.5, 1.1));
    check("speed: 19.5 KB/s down, 5.9 up", near_to(stat("down"), 19.5, .2) && near_to(stat("up"), 5.9, .1));
    check("nothing lost, ping not known yet", stat("loss") == 0 && stat("ping") == -1);
    check("2 players, 3 vehicles of 1 model, 3 objects", stat("near") == 2 && stat("veh") == 3 && stat("vmod") == 1 && stat("obj") == 3);
    check("on foot send rate with 2 players near", stat("car") == 0 && stat("rate") == mcsamp::local_player_send_rate());
    check("lag compensation of the server", stat("lag") == mcsamp::settings().lag_compensation);
    check("memory", stat("st") == 214 && stat("sm") == 512 && stat("mem") == 912);
    std::vector<double> down = graph(2);
    check("the graph begins where the connection began", graph(0).size() >= 4 && down.size() == graph(0).size() && down.back() > 19 && down.back() < 20);
    check("no ping before it is measured", graph(1).back() == -1 && !Pings);
    LastPing = 38;
    clear();
    mc_ui_receive("hotkey", "[\"graph\",1]");
    key("f5", 1);
    traffic(96, 640, 96, 0);
    check("held: every 0.5 s", logged("UI stats {") == 3);
    check("a page with the graph: the server is asked once a second", Pings == 1 || Pings == 2);
    check("the ping has been measured, the download doubled", stat("ping") == 38 && near_to(stat("down"), 39.0, .5));
    traffic(320, 320, 96, 12);
    check("5 s of trouble in the last 10 s: 6 % lost", near_to(stat("loss"), 6.25, 1.0));
    traffic(672, 320, 96, 0);
    check("10 s without: 0 %", stat("loss") == 0);
    Stats = RakNetStatisticsStruct();
    Stats.connectionStartTime = 90000;
    traffic(35, 320, 96, 0);
    check("a new connection counts from zero: no false peak", stat("down") >= 0 && stat("down") < 21 && stat("up") >= 0 && stat("up") < 7);
    clear();
    key("f5", 0);
    check("released: gone, the HUD is back", logged("UI stats null") == 1 && logged("FAKE hud_off 0") == 1);
    Pings = 0;
    traffic(3750 - 63, 320, 96, 0);
    check("nothing is sent to the page any more", logged("UI stats") == 1);
    check("but the ping is still measured for the graph", Pings >= 56 && Pings <= 60);
    LastPing = 250;
    traffic(32 * 3, 320, 96, 0);  // tersekat 1.5 saat
    LastPing = 38;
    for (int i = 0; i < 12; i++)
        frame(100);  // 10 FPS selama 1.2 saat
    clear();
    key("f5", 1);
    const std::vector<double> fps = graph(0), ping = graph(1);
    check("pressed after 60 s: 120 points of each", fps.size() == 120 && ping.size() == 120 && graph(2).size() == 120 && graph(3).size() == 120);
    check("the slow second is at its end", near_to(fps[119], 10, 1) && near_to(fps[100], 62.5, .6));
    check("the ping peak shortly before", *std::max_element(ping.begin(), ping.end()) == 250 && ping[119] == 38 && ping[110] == 38);
    key("f5", 0);
    clear();
    mc_ui_receive("hotkey", "[\"f5\",1]");
    frame(16);
    check("the same from a panel of the page", logged("UI stats {") == 1);
    disconnected();
    traffic(130, 0, 0, 0);
    check("connection lost: the frame rate stays, the rest is empty", near_to(stat("fps"), 62.5, 1.1) && stat("down") == 0 && stat("ping") == -1);
    mc_ui_receive("hotkey", "[\"f5\",0]");
    mc_ui_receive("hotkey", "[\"graph\",0]");
    frame(16);
}

// ---- menu server
void text32(RakNet::BitStream &bs, const char *text)
{
    char t[32] = {};
    snprintf(t, sizeof(t), "%s", text);
    bs.Write(t, 32);
}

void server_menu(uint8_t id, bool usable, std::initializer_list<const char *> rows, unsigned off)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint32_t)0);
    text32(bs, "Shop");
    for (float v : {10.0f, 100.0f, 200.0f})
        bs.Write(v);
    bs.Write((uint32_t)usable);
    for (int i = 0; i < 12; i++)
        bs.Write((uint32_t)!(off >> i & 1));
    text32(bs, "");
    bs.Write((uint8_t)rows.size());
    for (const char *r : rows)
        text32(bs, r);
    rpc(76, bs);
    call(77, id);
}

void press(char key)
{
    fake_press(key);
    frame(16);
}

void server_menus()
{
    printf("---- server menu with the keyboard\n");
    start();
    frames(5);
    clear();
    server_menu(5, true, {"Sultan", "Infernus", "", "NRG", "Bus"}, 1u << 1);
    check("the first row is marked", logged("UI menu_sel 0") == 1);
    press('d');
    check("down: rows that are off or empty are skipped", logged("UI menu_sel 3") == 1 && logged("FAKE menu_sound move") == 1);
    press('d');
    press('d');
    check("down from the last row: the first", logged("UI menu_sel 4") == 1 && logged("UI menu_sel 0") == 2);
    press('u');
    check("up from the first row: the last", logged("UI menu_sel 4") == 2);
    mc_ui_receive("menu_at", "[5,3]");
    frame(16);
    press('p');
    check("a row marked with the mouse, then SPACE: that row (RPC 132)", sent(1132) == 1 && (uint8_t)(*last(1132))[0] == 3 && logged("UI menu_hide") == 1);
    press('p');
    press('x');
    check("the menu is gone: nothing more is sent", sent(1132) == 1 && sent(1140) == 0);
    clear();
    server_menu(6, true, {"One", "Two"}, 0);
    press('x');
    check("ENTER / F: exit (RPC 140)", sent(1140) == 1 && sent(1132) == 0 && logged("FAKE menu_sound exit") == 1);
    clear();
    server_menu(7, false, {"Read", "only"}, 0);
    press('d');
    press('p');
    check("a menu that cannot be used: no row, nothing picked", logged("UI menu_sel -1") == 1 && sent(1132) == 0);
    press('x');
    check("it can be left", sent(1140) == 1);
}

// ---- voice
void voice_control(uint16_t type, std::initializer_list<uint8_t> data)
{
    std::vector<uint8_t> b;
    for (uint16_t v : {type, (uint16_t)data.size()})
    {
        b.push_back((uint8_t)v);
        b.push_back((uint8_t)(v >> 8));
    }
    b.insert(b.end(), data.begin(), data.end());
    packet(222, b.data(), b.size());
    frame(16);
}

void voice()
{
    printf("---- voice keys\n");
    disconnected();
    const uint8_t accepted[12] = {127, 0, 0, 1, 0x61, 0x1E, 0, 0, 1, 2, 3, 4};
    packet(34 /* ID_CONNECTION_REQUEST_ACCEPTED */, accepted, sizeof(accepted));
    frame(16);
    init_game();
    frames(30);
    clear();
    mc_samp_voice_key(0x42, 1);
    mc_samp_voice_key('W', 1);
    frames(30);
    check("no voice keys on this server: B is an ordinary key", logged("UI mic") == 0);
    mc_samp_voice_key(0x42, 0);
    mc_samp_voice_key('W', 0);
    voice_control(6, {0x42});
    voice_control(6, {0x5A});
    mc_samp_voice_key('W', 1);
    frames(30);
    check("W while B and Z talk: nothing", logged("UI mic") == 0);
    mc_samp_voice_key(0x42, 1);
    frames(2);
    check("B held: the island says so", logged("UI mic {\"st\":1") == 1);
    mc_samp_voice_key(0x5A, 1);
    mc_samp_voice_key(0x42, 0);
    frames(2);
    check("Z pressed before B is released: still talking", logged("UI mic") == 1);
    mc_samp_voice_key(0x5A, 0);
    frames(2);
    check("both released: quiet", logged("UI mic {\"st\":0") == 1);
    mc_samp_voice_key('W', 0);
}

std::vector<mcsamp::ExtensionKey> Keys;

void other_systems()
{
    printf("---- keys and interface events for the systems above SA-MP\n");
    start();
    frames(5);
    mcsamp::Extension system = {};
    system.key = [](const mcsamp::ExtensionKey &k) { Keys.push_back(k); };
    system.ui = [](const char *event, const std::string &args) { return std::string(event) == "mine" && args == "[1]"; };
    mcsamp::extension_set(system);
    clear();
    mc_samp_keyboard(4, 'a', MC_HELD_SHIFT, 1, 0);
    mc_samp_keyboard(4, 'a', 0, 1, 1);
    mc_samp_keyboard(4, 'a', 0, 0, 0);
    check("not before the next frame", Keys.empty());
    frames(1);
    check("every key with what is held, repeats too", Keys.size() == 3 && Keys[0].scancode == 4 && Keys[0].symbol == 'a' && Keys[0].held == MC_HELD_SHIFT && Keys[0].down &&
                                                          !Keys[0].repeat && Keys[1].repeat && !Keys[2].down);
    Keys.clear();
    for (const char *name : {"alt", "f", "h", "y", "n", "2", "x"})
        mc_ui_receive("key", ("[\"" + std::string(name) + "\"]").c_str());
    frames(2);
    const int expected[] = {226, 9, 11, 28, 17, 31};
    bool good = Keys.size() == 12;
    for (size_t i = 0; good && i < 12; i++)
        good = Keys[i].scancode == expected[i / 2] && Keys[i].down == (i % 2 == 0) && Keys[i].symbol == (i < 2 ? 0u : (uint32_t)"fhyn2"[i / 2 - 1]);
    check("the key buttons of the phone are keys too", good);
    Keys.clear();
    for (int i = 0; i < 5000; i++)
        mc_samp_keyboard(5, 'b', 0, i % 2 == 0, 0);
    frames(1);
    check("the game stood still: the queue has a limit", Keys.size() == 1024);
    clear();
    mc_ui_receive("mine", "[1]");
    mc_ui_receive("nobodys", "[1]");
    frames(1);
    check("an event of the interface that only such a system knows", logged("mcui: mine") == 0 && logged("mcui: nobodys") == 1);
    mcsamp::extension_set({});
}

void leaving()
{
    printf("---- the window is closed\n");
    start();
    frames(5);
    const unsigned before = Disconnects;
    mc_samp_leave();
    check("the server is told", Disconnects == before + 1 && mcsamp::state() == mcsamp::State::Disconnected);

    // PC: thread tetingkap yang meminta, semasa thread game membaca mesej server
    for (const bool playing : {true, false})
    {
        start();
        frames(5);
        const unsigned told = Disconnects;
        std::atomic<bool> gone{false};
        std::thread window([&] {
            mc_samp_leave();
            gone = true;
        });
        for (int ms = 0; ms < 3000 && !gone; ++ms)
        {
            if (playing)
                frames(1);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        window.join();
        check(playing ? "by the game itself when another thread asks" : "without it when the game stands still",
              Disconnects == told + 1 && (DisconnectedBy == std::this_thread::get_id()) == playing && mcsamp::state() == mcsamp::State::Disconnected);
    }
}
}  // namespace

int main()
{
    scenario_begin();
    class_selection();
    f_keys();
    statistics();
    server_menus();
    voice();
    other_systems();
    leaving();
    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
