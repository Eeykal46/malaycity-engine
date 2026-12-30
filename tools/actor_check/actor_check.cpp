// C++, tools/actor_check/actor_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// S18 aktor (RPC 171 - 176, 178; jawapan 177, sasaran dalam 204 + 168) + menu server (76 - 78; jawapan 132, 140): setiap
// turutan yang server boleh hantar, paket rosak, kolam ped GTA penuh, dan JSON tepat yang sampai ke mcui.
//
//   g++ -std=gnu++17 -w -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat
//       -o actor_check tools/actor_check/actor_check.cpp
//       <semua .o samp_test kecuali samp_test.o dan RakNetworkFactory.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#include "../fuzz_check/scenario.h"

#include "../../source/samp/core/actors.h"
#include "../../source/samp/core/menus.h"

#include <limits>

// tools/net_test/fake_actor.cpp
void fake_actor_room(int peds);
void fake_actor_lost(uint16_t id);
void fake_actor_action(const char *action);

namespace
{
const float Nan = std::numeric_limits<float>::quiet_NaN(), Inf = std::numeric_limits<float>::infinity();

void show(uint16_t id, uint32_t skin, float x, float y, float z, float angle = 90.0f, float health = 100.0f, uint8_t invulnerable = 0)
{
    call(171, id, skin, x, y, z, angle, health, invulnerable);
}

void animate(uint16_t id, const char *lib, const char *name, bool loop = true)
{
    RakNet::BitStream bs;
    bs.Write(id);
    for (const char *t : {lib, name})
    {
        bs.Write((uint8_t)strlen(t));
        bs.Write(t, (int)strlen(t));
    }
    bs.Write(4.1f);
    for (bool b : {loop, false, false, false})
        bs.Write(b);
    bs.Write((uint32_t)0);
    rpc(173, bs);
}

void spawned()
{
    start();
    frames(5);
    clear();
}

void lost_connection()
{
    packet(33 /* ID_CONNECTION_LOST */, nullptr, 0);
    frame(16);
}

struct Damage
{
    bool taking = true;
    uint16_t actor = 0;
    float amount = 0.0f;
    uint32_t weapon = 0, part = 0;
};
Damage last_damage()
{
    Damage d;
    if (const std::string *s = last(1177))
    {
        RakNet::BitStream bs((unsigned char *)s->data(), (unsigned)s->size(), false);
        bs.Read(d.taking);
        bs.Read(d.actor);
        bs.Read(d.amount);
        bs.Read(d.weapon);
        bs.Read(d.part);
    }
    return d;
}

void showing()
{
    printf("---- actors: show, hide, change\n");
    spawned();
    show(5, 211, 1960.0f, 1350.0f, 15.5f, 180.0f, 55.0f);
    check("shown", logged("FAKE actor 5 created: skin 211 at 1960.0 1350.0 15.5 angle 180.0 health 55.0") == 1 &&
          logged("ShowActor: id 5 skin 211 at (1960.00, 1350.00, 15.50) angle 180.0, health 55.0") == 1 && mcsamp::actor_created(5));
    show(5, 0, 1961.0f, 1350.0f, 15.5f, 0.0f, 100.0f, 1);
    check("shown again under the same id: the old one goes", logged("FAKE actor 5 removed") == 1 &&
          logged("FAKE actor 5 created: skin 0 at 1961.0 1350.0 15.5 angle 0.0 health 100.0 invulnerable") == 1 &&
          logged(", invulnerable, replaces the old one") == 1);
    clear();
    call(175, (uint16_t)5, 45.5f);
    call(176, (uint16_t)5, 1.0f, 2.0f, 3.0f);
    call(178, (uint16_t)5, 20.0f);
    call(174, (uint16_t)5);
    check("angle, position, health, clear animations", logged("FAKE actor 5 turns to 45.5") == 1 && logged("FAKE actor 5 moved to 1.0 2.0 3.0") == 1 &&
          logged("FAKE actor 5 health 20.0") == 1 && logged("FAKE clear_animation actor 5") == 1);
    call(178, (uint16_t)5, 0.0f);
    call(178, (uint16_t)5, 80.0f);
    check("health 0: dead for good, like SA-MP", logged("FAKE actor 5 falls down dead") == 1 && logged("FAKE actor 5 health 80.0 (already dead)") == 1);
    clear();
    call(172, (uint16_t)5);
    check("hidden", logged("FAKE actor 5 removed") == 1 && logged("HideActor: id 5, 0 left") == 1 && !mcsamp::actor_created(5));
    call(172, (uint16_t)5);
    call(174, (uint16_t)5);
    call(175, (uint16_t)6, 1.0f);
    call(176, (uint16_t)999, 1.0f, 2.0f, 3.0f);
    call(178, (uint16_t)1000, 1.0f);
    animate(65535, "PED", "IDLE_CHAT");
    check("calls for actors that are not there do nothing", logged("ignored: actor") == 6 && logged("FAKE") == 1);
    clear();
    show(1000, 0, 0, 0, 0);
    show(65535, 0, 0, 0, 0);
    show(7, 0, Nan, 0, 0);
    show(7, 0, 0, Inf, 0);
    show(7, 0, 0, 0, 0, Nan);
    show(7, 0, 0, 0, 0, 0.0f, Nan);
    check("broken ids and numbers are ignored", logged("ShowActor ignored") == 6 && logged("FAKE") == 0);
    show(7, 0, 0, 0, -1.0e20f, 0.0f, Inf);
    check("far away and endless health stay inside what GTA can count with", logged("created: skin 0 at 0.0 0.0 -100000.0 angle 0.0 health 1000000015") == 1);
    show(7, 0, 0, 0, 0, 765.0f);
    call(175, (uint16_t)7, -90.0f);
    call(175, (uint16_t)7, -4000.0f);
    check("an angle loses its full turns (GTA cuts headings at 1432 degrees)", logged("created: skin 0 at 0.0 0.0 0.0 angle 45.0 health 100") == 1 &&
          logged("FAKE actor 7 turns to -90.0") == 1 && logged("FAKE actor 7 turns to -40.0") == 1);
    call(172, (uint16_t)7);
    clear();
    show(7, 312, 0, 0, 0);
    show(8, 0xFFFFFFFF, 0, 0, 0);
    check("not a ped skin: not shown, but known", logged("not a ped skin") == 2 && logged("FAKE") == 0 && !mcsamp::actor_created(7));
    clear();
    call(175, (uint16_t)7, 5.0f);
    call(176, (uint16_t)7, Nan, 0.0f, 0.0f);
    call(176, (uint16_t)7, 1.0f, 0.0f, 0.0f);
    call(175, (uint16_t)7, Inf);
    call(178, (uint16_t)7, Nan);
    animate(7, "PED", "IDLE_CHAT");
    call(174, (uint16_t)7);
    call(172, (uint16_t)7);
    frames(130);
    check("changes of an actor without a ped do not reach the game", logged("FAKE a") == 0 && logged("FAKE clear") == 0 && logged("is not a number") == 3);
    show(9, 0, 1.0f, 2.0f, 3.0f);
    clear();
    for (int number : {171, 172, 173, 174, 175, 176, 178})
        for (size_t n = 0; n < 6; n++)
        {
            const uint8_t data[] = {9, 0, 1, 1, 1, 1};  // id 9, kemudian terpotong
            if ((number == 172 || number == 174) && n >= 2)
                continue;
            if (number != 175 || n < 6)
                rpc(number, data, n);
        }
    check("short packets do nothing", logged("FAKE") == 0 && mcsamp::actor_created(9));
}

void animations()
{
    printf("---- actors: animations\n");
    spawned();
    for (uint16_t i = 0; i < 60; i++)
    {
        show(i, i, 1960.0f + i, 1350.0f, 15.5f);
        animate(i, "RIOT", "RIOT_CHANT");
    }
    check("60 actors wait for the same library", logged("FAKE animation actor") == 0);
    call(172, (uint16_t)3);
    call(174, (uint16_t)4);
    animate(5, "PED", "IDLE_CHAT");
    frames(30);
    check("all of them play when it is loaded, except hidden, cleared and replaced", logged("FAKE animation actor") == 58 &&
          logged("FAKE animation actor 3 ") == 0 && logged("FAKE animation actor 4 ") == 0 && logged("FAKE animation actor 5 PED:IDLE_CHAT loop 1") == 1 &&
          logged("FAKE animation actor 59 RIOT:RIOT_CHANT loop 1 time 0") == 1);
    clear();
    animate(1, "SEX", "SEX_1_W");
    animate(1, "sex", "SEX_1_W");
    animate(1, "", "X");
    animate(1, "PED", "");
    animate(1, "NOSUCHLIB", "X");
    animate(1, "A_LIBRARY_NAME_LONGER_THAN_GTA_ALLOWS", "X");
    frames(30);
    check("SEX, empty, unknown and too long names are ignored", logged("FAKE animation actor") == 0);
}

void waiting()
{
    printf("---- actors: no room in GTA, ped removed by GTA\n");
    spawned();
    fake_actor_room(2);
    show(1, 1, 1960.0f, 1350.0f, 15.5f);
    show(2, 2, 1961.0f, 1350.0f, 15.5f);
    show(3, 3, 1962.0f, 1350.0f, 15.5f);
    check("the third one waits", logged("GTA has no room for another ped now, waiting") == 1 && !mcsamp::actor_created(3));
    call(176, (uint16_t)3, 5.0f, 6.0f, 7.0f);
    call(175, (uint16_t)3, 33.0f);
    call(178, (uint16_t)3, 44.0f);
    animate(3, "PED", "IDLE_CHAT");
    frames(130);
    check("still waiting, nothing reaches the game", logged("actor 3") == 0 || logged("FAKE actor 3") + logged("FAKE animation actor 3") == 0);
    call(172, (uint16_t)1);
    clear();
    frames(61);
    check("room again: shown with the newest place, angle, health and animation",
          logged("FAKE actor 3 created: skin 3 at 5.0 6.0 7.0 angle 33.0 health 44.0") == 1 && logged("ShowActor: id 3 is shown now") == 1 &&
          logged("FAKE animation actor 3 PED:IDLE_CHAT") == 1);
    fake_actor_room(1000);
    animate(2, "PED", "WAVE", false);
    clear();
    fake_actor_lost(2);
    fake_actor_lost(3);
    frames(61);
    check("GTA removed the ped: made again, a loop goes on, a single animation does not", logged("its ped was removed by GTA, making it again") == 2 &&
          logged("created") == 2 && logged("FAKE animation actor 3 ") == 1 && logged("FAKE animation actor 2 ") == 0);
    fake_actor_room(0);
    show(20, 1, 0, 0, 0);
    call(172, (uint16_t)20);
    fake_actor_room(1000);
    clear();
    frames(130);
    check("hidden while waiting: never shown", logged("actor 20") == 0 && logged("id 20") == 0);
}

void damage()
{
    printf("---- actors: damage and targets\n");
    spawned();
    show(5, 0, 1960.0f, 1350.0f, 15.5f);
    show(6, 0, 1962.0f, 1350.0f, 15.5f, 0.0f, 100.0f, 1);
    clear();
    fake_actor_action("hit:5");
    const Damage d = last_damage();
    check("hit: bullet sync + RPC 177 with the raw damage", sent(206) == 1 && sent(1177) == 1 && sent(1115) == 0 && !d.taking && d.actor == 5 &&
          d.amount == 25.0f && d.weapon == 24 && d.part == 3 && last(1177)->size() == 15 && (*last(206))[1] == 0);
    fake_actor_action("hit:6");
    check("invulnerable: bullet sync only", sent(206) == 2 && sent(1177) == 1);
    clear();
    const uint32_t parts[][2] = {{0, 7}, {1, 3}, {2, 9}, {3, 3}, {6, 6}, {9, 9}, {10, 3}, {255, 3}};
    bool same = true;
    for (const auto &p : parts)
    {
        mcsamp::actor_local_damage(5, 1.0f, 0, p[0]);
        same = same && last_damage().part == p[1];
    }
    check("body parts are always 3 to 9", same && sent(1177) == 8);
    mcsamp::actor_local_damage(7, 1.0f, 0, 3);
    mcsamp::actor_local_damage(1000, 1.0f, 0, 3);
    mcsamp::actor_local_damage(5, Nan, 0, 3);
    check("no actor or no number: nothing sent", sent(1177) == 8);

    clear();
    fake_actor_action("aim:5");
    frames(10);
    const std::string *w = last(204);
    check("locked on: packet 204 names the actor", w && value<uint16_t>(*w, 1) == 0xFFFF && value<uint16_t>(*w, 3) == 5 &&
          logged("target player -1, target actor 5,") >= 1);
    clear();
    frames(110);
    w = last(204);
    check("target gone: 204 says none", w && value<uint16_t>(*w, 3) == 0xFFFF && logged("target actor") == 0);

    // kamera palsu 4 m di selatan pemain (1958, 1343, 15.8), 1.6 m lebih tinggi, menunduk 0.2 rad ke utara
    clear();
    RakNet::BitStream on;
    on.Write(true);
    rpc(170, on);
    show(8, 0, 1958.0f, 1349.0f, 15.5f);
    frames(10);
    const std::string *t = last(1168);
    check("camera target: the actor in front (RPC 168)", t && value<uint16_t>(*t, 0) == 0xFFFF && value<uint16_t>(*t, 2) == 0xFFFF &&
          value<uint16_t>(*t, 4) == 0xFFFF && value<uint16_t>(*t, 6) == 8 && logged("player none, actor 8, RPC 168 sent") == 1);
    call(176, (uint16_t)8, 1958.0f, 1360.0f, 13.0f);
    frames(10);
    t = last(1168);
    check("farther than 20 m: no target", t && value<uint16_t>(*t, 6) == 0xFFFF);
    call(172, (uint16_t)8);

    spawned();
    show(5, 0, 1960.0f, 1350.0f, 15.5f);
    rpc(170, RakNet::BitStream());
    clear();
    lost_connection();
    check("connection lost: every actor goes", logged("FAKE actor 5 removed") == 1 && logged("actors: 1 removed") == 1 && !mcsamp::actor_created(5));
    init_game();
    frames(5);
    show(5, 0, 1960.0f, 1350.0f, 15.5f);
    mcsamp::actor_local_damage(5, 1.0f, 0, 3);
    check("no damage reports before the spawn", sent(1177) == 0);
}

void many()
{
    printf("---- actors: a full server\n");
    spawned();
    for (uint16_t i = 0; i < 1000; i++)
        show(i, i % 312, (float)i, 0.0f, 3.0f);
    check("all 1000 ids work", mcsamp::actor_created(0) && mcsamp::actor_created(999));
    for (uint16_t i = 0; i < 1000; i++)
        call(172, i);
    check("the log stays short", Lines.size() < 1000 + 1000 + 130 && logged("ShowActor: id") == 60 && logged("not logged any more") == 2);
    check("all gone", logged("FAKE actor") == 2000 && !mcsamp::actor_created(500));
}

// ---------------------------------------------------------------- menu
typedef std::vector<std::string> Texts;

void text32(RakNet::BitStream &bs, const std::string &t)
{
    char raw[32];
    for (int i = 0; i < 32; i++)
        raw[i] = (char)(0xCC + i);  // sampah selepas penamat, macam server sebenar
    memcpy(raw, t.data(), t.size() < 32 ? t.size() : 32);
    if (t.size() < 32)
        raw[t.size()] = 0;
    bs.Write(raw, 32);
}

RakNet::BitStream &menu_data(uint8_t id, const char *title, const Texts &a, const Texts *b = nullptr, bool enabled = true, unsigned rows_off = 0,
                             int count_a = -1, int count_b = -1)
{
    static RakNet::BitStream bs;
    bs.Reset();
    bs.Write(id);
    bs.Write((uint32_t)(b ? 1 : 0));
    text32(bs, title);
    for (float v : {200.0f, 120.0f, 150.0f})
        bs.Write(v);
    if (b)
        bs.Write(90.0f);
    bs.Write((uint32_t)enabled);
    for (int i = 0; i < 12; i++)
        bs.Write((uint32_t)!(rows_off >> i & 1));
    for (const Texts *c : {&a, b})
        if (c)
        {
            const int n = (int)c->size() - 1, sent_count = c == b ? count_b : count_a;
            text32(bs, (*c)[0]);
            bs.Write((uint8_t)(sent_count < 0 ? n : sent_count));
            for (int i = 1; i <= n; i++)
                text32(bs, (*c)[(size_t)i]);
        }
    return bs;
}

void ui(const char *event, const char *args)
{
    mc_ui_receive(event, args);
    frame(16);
}

const std::string *last_ui(const char *event)
{
    const std::string start = std::string("UI ") + event + " ";
    for (size_t i = Lines.size(); i-- > 0;)
        if (!Lines[i].compare(0, start.size(), start))
            return &Lines[i];
    return nullptr;
}

bool shown(const char *json)
{
    const std::string *l = last_ui("menu");
    const bool ok = l && *l == std::string("UI menu ") + json;
    if (!ok)
        printf("     got %s\n", l ? l->c_str() : "nothing");
    return ok;
}

const Texts Cars = {"Vehicle", "Infernus", "Turismo", "Rhino"}, Prices = {"Price", "~g~$95,000", "$85,000", "-"};
const char CarsJson[] = "{\"id\":5,\"t\":\"Vehicle Shop\",\"two\":1,\"on\":1,\"h\":[\"Vehicle\",\"Price\"],"
                        "\"r\":[[\"Infernus\",\"~g~$95,000\",1],[\"Turismo\",\"$85,000\",1],[\"Rhino\",\"-\",0]]}";

void menus()
{
    printf("---- menus: show, pick, exit\n");
    spawned();
    call(77, (uint8_t)5);
    check("unknown menu: nothing", logged("UI menu") == 0 && logged("ShowMenu: menu 5, unknown, ignored") == 1);
    rpc(76, menu_data(5, "Vehicle Shop", Cars, &Prices, true, 1u << 2));
    check("made, not on the screen yet", logged("UI menu") == 0 && logged("InitMenu: menu 5 \"Vehicle Shop\", 2 columns, 3 rows") == 1);
    call(77, (uint8_t)5);
    check("shown: exact texts, the junk after them is gone", shown(CarsJson));
    clear();
    ui("menu_row", "[5,2]");
    ui("menu_row", "[5,3]");
    ui("menu_row", "[5,11]");
    ui("menu_row", "[5,12]");
    ui("menu_row", "[5,-1]");
    ui("menu_row", "[5,2147483647]");
    ui("menu_row", "[4,1]");
    ui("menu_row", "[5]");
    ui("menu_row", "");
    ui("menu_row", "[\"a\",{}]");
    ui("menu_exit", "[6]");
    ui("menu_exit", "");
    check("rows that are off, empty or not there, and another menu: nothing sent", sent(1132) == 0 && sent(1140) == 0 && logged("UI menu_hide") == 0);
    ui("menu_row", "[5,1]");
    check("pick: RPC 132 with the row, the menu closes by itself", sent(1132) == 1 && *last(1132) == std::string("\1", 1) && logged("UI menu_hide") == 1 &&
          logged("row 1 \"Turismo\" picked, RPC 132 sent") == 1);
    ui("menu_row", "[5,1]");
    ui("menu_exit", "[5]");
    check("closed: nothing more is sent", sent(1132) == 1 && sent(1140) == 0);
    clear();
    call(77, (uint8_t)5);
    ui("menu_exit", "[5]");
    check("exit: RPC 140 without data", shown(CarsJson) && sent(1140) == 1 && last(1140)->empty() && logged("UI menu_hide") == 1);
    clear();
    call(78, (uint8_t)5);
    check("hide without a menu on the screen: nothing", logged("UI") == 0);
    call(77, (uint8_t)5);
    call(78, (uint8_t)9);
    call(78, (uint8_t)200);
    check("hide of an unknown menu: nothing", logged("UI menu_hide") == 0);
    rpc(76, menu_data(6, "Other", Texts{"", "A"}));
    call(78, (uint8_t)6);
    check("hide of another known menu closes the one on the screen, like SA-MP", logged("UI menu_hide") == 1 && logged("HideMenu: menu 6, menu 5 hidden") == 1);
    clear();
    call(77, (uint8_t)5);
    call(77, (uint8_t)6);
    check("another menu replaces it without an answer", shown("{\"id\":6,\"t\":\"Other\",\"two\":0,\"on\":1,\"h\":[\"\",\"\"],\"r\":[[\"A\",\"\",1]]}") &&
          sent(1140) == 0 && logged("UI menu_hide") == 0);
    ui("menu_row", "[5,0]");
    check("a tap that was meant for the old menu is ignored", sent(1132) == 0 && logged("another menu is open") == 1);
    clear();
    rpc(76, menu_data(6, "Changed", Texts{"", "A", "B"}));
    check("new texts for the menu on the screen show at once", shown("{\"id\":6,\"t\":\"Changed\",\"two\":0,\"on\":1,\"h\":[\"\",\"\"],\"r\":[[\"A\",\"\",1],[\"B\",\"\",1]]}"));
    clear();
    ui("ready", "");
    check("the page was loaded again: the menu comes back", last_ui("menu") != nullptr);
    clear();
    rpc(76, menu_data(7, "Info", Texts{"", "Read only"}, nullptr, false));
    call(77, (uint8_t)7);
    ui("menu_row", "[7,0]");
    check("switched off by the server: shown, cannot be picked", shown("{\"id\":7,\"t\":\"Info\",\"two\":0,\"on\":0,\"h\":[\"\",\"\"],\"r\":[[\"Read only\",\"\",1]]}") &&
          sent(1132) == 0);
    ui("menu_exit", "[7]");
    check("but it can be closed", sent(1140) == 1);
}

void menu_data_rules()
{
    printf("---- menus: data\n");
    spawned();
    const std::string full(32, 'W');
    rpc(76, menu_data(0, full.c_str(), Texts{full, "\xE9\"<b>\\\x01\t~x", "", "", full}, nullptr));
    call(77, (uint8_t)0);
    check("full 32 character texts, quotes, cp1252, control characters, blank rows",
          shown(("{\"id\":0,\"t\":\"" + full + "\",\"two\":0,\"on\":1,\"h\":[\"" + full + "\",\"\"],\"r\":[[\"\xC3\xA9\\\"<b>\\\\   x\",\"\",1],[\"\",\"\",0],"
                 "[\"\",\"\",0],[\"" + full + "\",\"\",1]]}").c_str()));
    clear();
    ui("menu_row", "[0,1]");
    check("a blank row cannot be picked", sent(1132) == 0);
    Texts twelve = {""}, thirteen;
    for (int i = 1; i <= 12; i++)
        twelve.push_back("Row " + std::to_string(i));
    thirteen = twelve;
    thirteen.push_back("Row 13");
    rpc(76, menu_data(127, "Twelve", twelve));
    call(77, (uint8_t)127);
    ui("menu_row", "[127,11]");
    check("the last id and the last row", sent(1132) == 1 && *last(1132) == std::string("\x0B", 1));
    clear();
    rpc(76, menu_data(1, "Bad", thirteen, &twelve));
    call(77, (uint8_t)1);
    check("more than 12 rows: no rows, no second column (SA-MP)", shown("{\"id\":1,\"t\":\"Bad\",\"two\":1,\"on\":1,\"h\":[\"\",\"\"],\"r\":[]}"));
    rpc(76, menu_data(1, "Bad 2", Texts{"H", "One"}, &thirteen));
    call(77, (uint8_t)1);
    check("only the second column is too long: only that one is empty", shown("{\"id\":1,\"t\":\"Bad 2\",\"two\":1,\"on\":1,\"h\":[\"H\",\"\"],\"r\":[[\"One\",\"\",1]]}"));
    clear();
    for (int id : {128, 200, 255})
        rpc(76, menu_data((uint8_t)id, "X", twelve));
    call(77, (uint8_t)128);
    check("ids from 128 are ignored", logged("ids are 0-127") == 3 && logged("UI menu ") == 0);
    clear();
    RakNet::BitStream &whole = menu_data(2, "Cut", Cars, &Prices);
    const std::string bytes((const char *)whole.GetData(), (size_t)whole.GetNumberOfBytesUsed());
    const size_t head = 1 + 4 + 32 + 16 + 4 + 48;  // sebelum lajur
    for (size_t n = 0; n < head; n++)
        rpc(76, (const uint8_t *)bytes.data(), n);
    call(77, (uint8_t)2);
    check("a menu that is cut off in its head is not made", logged("InitMenu") == 0 && logged("UI menu ") == 0);
    for (size_t n = head; n < bytes.size(); n++)
        rpc(76, (const uint8_t *)bytes.data(), n);
    call(77, (uint8_t)2);
    check("cut off in the rows: the rows that arrived", shown("{\"id\":2,\"t\":\"Cut\",\"two\":1,\"on\":1,\"h\":[\"Vehicle\",\"Price\"],"
                                                             "\"r\":[[\"Infernus\",\"~g~$95,000\",1],[\"Turismo\",\"$85,000\",1],[\"Rhino\",\"\",1]]}"));
    rpc(77, nullptr, 0);
    rpc(78, nullptr, 0);
    clear();
    lost_connection();
    check("connection lost: the menu closes, no answer", logged("UI menu_hide") == 1 && sent(1140) == 0);
    init_game();
    frames(3);
    clear();
    call(77, (uint8_t)2);
    check("the next server starts without menus", logged("UI menu ") == 0 && logged("unknown, ignored") == 1);
    clear();
    for (int i = 0; i < 400; i++)
        call(77, (uint8_t)(i & 127));
    check("the log stays short", logged("ShowMenu") <= 100 && logged("not logged any more") == 1);
}
}  // namespace

int main()
{
    scenario_begin();
    showing();
    animations();
    waiting();
    damage();
    many();
    menus();
    menu_data_rules();
    printf("actor_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
