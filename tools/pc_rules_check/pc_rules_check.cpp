// C++, tools/pc_rules_check/pc_rules_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// Peraturan kecil samp.dll 0.3.7-R5 yang ditemui masa client kita dibanding baris demi baris dengan R5 (31 Dis 2026,
// docs/KAJIAN_R5.md): dialog kosong, jam dunia, teks game kosong, peluru tolak, penggera + siren, spawn semula lepas mati, sync bidikan
// ikut lag compensation, drive-by penumpang dengan semua senjata, kekunci G. Peluru (206) diuji atas GTA sebenar: gta_harness/shot_check.
// Game + sambungan + jam palsu dari ujian fuzz.
//
//   g++ -std=gnu++17 -w -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat
//       -o pc_rules_check tools/pc_rules_check/pc_rules_check.cpp
//       <semua .o samp_test kecuali samp_test.o dan RakNetworkFactory.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#include "../fuzz_check/scenario.h"

#include "../../source/samp/core/dialogs.h"
#include "../../source/samp/core/game.h"
#include "../../source/samp/core/world.h"

void fake_press(char key);  // fake_game.cpp: kekunci F / G / H papan kekunci PC

namespace
{
void session()
{
    start();
    frames(5);
    clear();
}

// ---- 61 ShowPlayerDialog
void dialog(int16_t id, const char *title, const char *text)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint8_t)0);
    for (const char *s : {title, "OK", "Cancel"})
    {
        bs.Write((uint8_t)strlen(s));
        bs.Write(s, (int)strlen(s));
    }
    stringCompressor->EncodeString(text, 4096, &bs);
    rpc(61, bs);
}

void dialogs()
{
    printf("---- dialogs without a title or a text\n");
    session();
    dialog(5, "Login", "Password:");
    check("a dialog", logged("UI dlg {\"id\":5") == 1 && mcsamp::dialog_is_open());
    clear();
    dialog(6, "", "text");
    dialog(7, "title", "");
    dialog(-1, "", "");
    check("no title or no text: ignored, the open one stays, also for id -1", logged("UI dlg") == 0 && mcsamp::dialog_is_open());
    dialog(-1, " ", " ");
    check("id -1 with spaces closes it (open.mp)", logged("UI dlg_hide") == 1 && !mcsamp::dialog_is_open());
}

// ---- 94 SetWorldTime, 29 SetPlayerTime, 73 GameText
void game_text(const char *text)
{
    RakNet::BitStream bs;
    for (int32_t v : {3, 2000, (int32_t)strlen(text)})
        bs.Write(v);
    bs.Write(text, (int)strlen(text));
    rpc(73, bs);
}

void time_and_text()
{
    printf("---- world time and game text\n");
    session();
    call(29, (uint8_t)10, (uint8_t)45);
    call(94, (uint8_t)21);
    check("SetWorldTime changes the hour, the minutes stay (21:45)", mcsamp::world_hour() == 21 && mcsamp::world_minute() == 45);
    game_text("");
    check("an empty GameText does not wipe the one on the screen", logged("FAKE game_text") == 0);
    game_text("hello");
    check("GameText", logged("FAKE game_text style 3, 2000 ms: hello") == 1);
}

// ---- 22 GivePlayerWeapon
void ammo()
{
    printf("---- ammo\n");
    session();
    call(21);
    call(22, (int32_t)24, (int32_t)50);
    call(22, (int32_t)24, (int32_t)-20);
    check("-20 bullets: 30 left", logged("FAKE give_weapon 24 ammo -20 (slot 2 now 30)") == 1);
    call(22, (int32_t)24, (int32_t)-500);
    check("-500 bullets: none left", logged("FAKE give_weapon 24 ammo -500 (slot 2 now 0)") == 1);
    call(22, (int32_t)31, (int32_t)2000000);
    check("2000000 bullets: GTA's limit", logged("FAKE give_weapon 31 ammo 99999") == 1);
}

// ---- 24 SetVehicleParamsEx: enjin, lampu, penggera, kunci, bonet, but, objektif, siren, 4 pintu, 4 tingkap (255 = tak diubah)
void vehicle_params(uint8_t alarm, uint8_t siren)
{
    RakNet::BitStream bs;
    bs.Write((uint16_t)3);
    for (uint8_t v : {(uint8_t)255, (uint8_t)255, alarm, (uint8_t)255, (uint8_t)255, (uint8_t)255, (uint8_t)255, siren})
        bs.Write(v);
    for (int i = 0; i < 8; i++)
        bs.Write((uint8_t)255);
    rpc(24, bs);
}

void alarm_and_siren()
{
    printf("---- alarm and siren\n");
    session();
    vehicle_in(3, 1962.0f, 1343.0f, 15.0f);
    frames(5);
    clear();
    vehicle_params(0, 255);
    check("alarm off also switches the siren off", logged("FAKE vehicle_siren id 3 on 0") == 1 && logged("FAKE vehicle_alarm id 3 on 0") == 1);
    clear();
    vehicle_params(0, 1);
    size_t off = 0, on = 0;
    for (size_t i = 0; i < Lines.size(); i++)
    {
        off = Lines[i].find("FAKE vehicle_siren id 3 on 0") != std::string::npos ? i + 1 : off;
        on = Lines[i].find("FAKE vehicle_siren id 3 on 1") != std::string::npos ? i + 1 : on;
    }
    check("alarm off, siren on in one call: the siren is on", on > off);
}

// ---- mati
void die()
{
    frames(200);
    clear();
    call(14, 0.0f);
    for (int i = 0; i < 1500 && !sent(1052) && !sent(1128); i++)
        frame(16);
}

void after_death()
{
    printf("---- after a death\n");
    session();
    die();
    check("the server had answered a class request: spawn again (RPC 52)", sent(1053) == 1 && sent(1052) == 1 && sent(1128) == 0);

    // server RP: dialog log masuk, SetSpawnInfo + SpawnPlayer, pilihan kelas tak pernah dijawab
    packet(33 /* ID_CONNECTION_LOST */, nullptr, 0);
    frame(16);
    for (Packet *p : Incoming)
        free_packet(nullptr, p);
    Incoming.clear();
    init_game();
    frames(5);
    RakNet::BitStream info, now;
    spawn_info(info);
    rpc(68, info);
    now.Write((uint8_t)2);
    rpc(129, now);
    frames(5);
    check("SetSpawnInfo + SpawnPlayer without an answer to the class request", sent(1052) >= 1);
    die();
    check("no answer yet: class selection first, like SA-MP PC (RPC 128)", sent(1053) == 1 && sent(1128) == 1 && sent(1052) == 0);
}

// ---- lag compensation dalam InitGame: kadar sync bidikan 203 semasa membidik
size_t aim_packets(int32_t lag, int32_t weapon_rate)
{
    packet(33, nullptr, 0);
    frame(16);
    for (Packet *p : Incoming)
        free_packet(nullptr, p);
    Incoming.clear();
    RakNet::BitStream bs;
    for (bool b : {true, false, false, false})
        bs.WriteCompressed(b);
    bs.Write(200.0f);
    bs.WriteCompressed(false);
    bs.Write(70.0f);
    for (bool b : {false, true, false})
        bs.WriteCompressed(b);
    bs.Write((int32_t)3);
    bs.Write((uint16_t)5);
    bs.WriteCompressed(true);
    bs.Write((int32_t)1);
    bs.Write((uint8_t)12);
    bs.Write((uint8_t)10);
    bs.Write(0.008f);
    bs.WriteCompressed(false);
    bs.Write((int32_t)0);
    bs.WriteCompressed(false);
    for (int32_t v : {30, 30, weapon_rate, 10, lag})
        bs.Write(v);
    bs.Write((uint8_t)4);
    bs.Write("Test", 4);
    const std::vector<char> models(212, 0);
    bs.Write(models.data(), 212);
    bs.Write((int32_t)0);
    rpc(139, bs);
    RakNet::BitStream info, now;
    info.Write((uint8_t)1);
    spawn_info(info);
    rpc(128, info);
    now.Write((uint8_t)2);
    rpc(129, now);
    frames(20);
    call(22, (int32_t)24, (int32_t)50);
    frames(5);
    fake_aim(3.0, false);
    clear();
    for (int i = 0; i < 200; i++)  // 2 s, kamera bergerak (203 yang sama tak dihantar semula)
    {
        call(12, 1958.0f + 0.01f * (float)i, 1343.0f, 15.3f);  // SetPlayerPos
        frame(10);
    }
    return sent(203);
}

void aim_rate()
{
    printf("---- aim packets while aiming, 2 seconds\n");
    const size_t normal = aim_packets(1, 30), position = aim_packets(2, 30), off = aim_packets(0, 30), odd = aim_packets(7, 30);
    printf("     lag compensation 1: %u, 2: %u, 0: %u, 7: %u\n", (unsigned)normal, (unsigned)position, (unsigned)off, (unsigned)odd);
    check("on (1 and 2): ten a second, the bullets have their own packet", normal >= 15 && normal <= 22 && position >= 15 && position <= 22);
    check("off (0 or any other number): at the weapon rate of the server", off > 40 && odd == off);
}

// ---- drive-by penumpang (H), kekunci G
void driveby()
{
    printf("---- passenger: H with every gun, G\n");
    session();
    vehicle_in(3, 1962.0f, 1343.0f, 15.0f);
    frames(5);
    clear();
    fake_press('g');
    frames(200);
    check("G: into the nearest vehicle as a passenger", logged("passenger seat (G): vehicle 3") == 1 && logged("FAKE seated in vehicle 3 as passenger") == 1 && sent(1026) == 1);
    fake_press('g');
    frames(5);
    check("G again in the vehicle does nothing", logged("passenger seat (G)") == 1);
    call(21);
    call(22, (int32_t)24, (int32_t)5);
    clear();
    fake_press('h');
    frames(5);
    check("Desert Eagle: leans out", logged("drive-by on (H, weapon 24)") == 1 && logged("FAKE drive-by start") == 1);
    call(145, (uint8_t)24, (uint16_t)0);
    frames(5);
    check("no bullets left: sits down again", logged("FAKE drive-by stop") == 1);
    clear();
    fake_press('h');
    frames(5);
    check("no bullets: does not lean out", logged("FAKE drive-by start") == 0 && logged("needs a gun with ammo") == 1);
    call(22, (int32_t)16, (int32_t)5);
    clear();
    fake_press('h');
    frames(5);
    check("grenade: does not lean out", logged("FAKE drive-by start") == 0);
    call(22, (int32_t)46, (int32_t)1);
    clear();
    fake_press('h');
    frames(5);
    check("parachute in his hand: put away", logged("FAKE drive-by start") == 0 && logged("FAKE armed_weapon 0") == 1);
}
}  // namespace

int main()
{
    scenario_begin();
    dialogs();
    time_and_text();
    ammo();
    alarm_and_siren();
    after_death();
    aim_rate();
    driveby();
    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
