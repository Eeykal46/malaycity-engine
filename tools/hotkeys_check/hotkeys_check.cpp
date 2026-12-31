// C++, tools/hotkeys_check/hotkeys_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// Kekunci yang SA-MP PC baca sendiri (source/samp/core/hotkeys.cpp, docs/KAJIAN_R5.md): anak panah + SHIFT dalam pilih kelas, F4, F7, F9,
// F10, menu server dengan papan kekunci, kekunci voice, dan app ditutup. Game + sambungan + jam palsu dari ujian fuzz. Keluar 1 kalau ada
// yang gagal.
#include "../fuzz_check/scenario.h"

#include "../../source/samp/core/dialogs.h"
#include "../../source/samp/core/local_player.h"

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

void f_keys()
{
    printf("---- F4, F7, F9, F10\n");
    start();
    frames(5);
    clear();
    mc_samp_key("f4", 1);
    mc_samp_key("f4", 0);
    mc_samp_key("f4", 1);
    check("F4: told once", logged("Returning to class selection after next death") == 1);
    mc_samp_key("f7", 1);
    mc_samp_key("f7", 0);
    check("F7: chat without outline, HUD stays", logged("UI chat_mode 1") == 1 && logged("FAKE hud_off 0") == 1);
    clear();
    mc_samp_key("f7", 1);
    check("F7 again: chat and HUD hidden", logged("UI chat_mode 0") == 1 && logged("FAKE hud_off 1") == 1);
    clear();
    mc_samp_key("f10", 1);
    mc_samp_key("f10", 1);
    check("F10 held: everything hidden", logged("UI clean 1") == 1);
    mc_samp_key("f10", 0);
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
    mc_samp_key("f9", 1);
    mc_samp_key("f9", 0);
    check("F9: kill feed off", logged("UI kf_on 0") == 1);
    mc_samp_key("f9", 1);
    check("F9: on", logged("UI kf_on 1") == 1);
    mc_samp_key("f3", 1);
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

void leaving()
{
    printf("---- the window is closed\n");
    start();
    frames(5);
    const unsigned before = Disconnects;
    mc_samp_leave();
    check("the server is told", Disconnects == before + 1 && mcsamp::state() == mcsamp::State::Disconnected);
}
}  // namespace

int main()
{
    scenario_begin();
    class_selection();
    f_keys();
    server_menus();
    voice();
    leaving();
    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
