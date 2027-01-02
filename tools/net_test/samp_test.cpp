// C++17, tools/net_test/samp_test.cpp, Linux (CI / mesin pembangun).
// Client ujian SA-MP tanpa GTA: source/samp/core (network.cpp, local_player.cpp, samp_core.cpp, text.cpp, lan_search.cpp)
// + RakNet vendor + game palsu (fake_game.cpp), sambung ke server sebenar (open.mp + source/samp/test/mc_test.amx) untuk uji
// protokol fasa S1, S2 dan S3 tanpa telefon.
//
//   samp_test <host|lan> <port> <name> <seconds> [checks ...] [bot | bot_spawn] [walk]   (lan = cari server WiFi)
//   semakan S1: connected | gmx | join:<name> | quit:<name> | client_check | score:<n> | time:<hour> | rejected
//               | no_answer | notice:<teks> (notis pulau mcui "cst" yang mengandungi teks, contoh notice:Joining the game)
//               | lan_search
//   semakan S2: class:<kelas>:<skin> (jawapan RequestClass) | spawn:<n> (n kali spawn, RPC 52) | death:<n> (RPC 53)
//               | screen:<n> (skrin pilih kelas dibuka n kali) | spawn_denied | fake:<teks> (arahan ke game palsu)
//               | log:<teks> (mana-mana baris log)
//   S4: say:<teks> / cmd:/<arahan> = hantar lewat bar chat selepas spawn ('_' = ruang), wait:<saat> = rehat dulu
//   S5b: on:<teks>=<buat>[@saat] = bila baris log mengandungi teks ('_' = ruang), buat sekali selepas saat (lalai 1):
//        key:<nama> (butang panel kekunci mcui, contoh key:f), press:<f|g|h> (papan kekunci PC / gamepad), press:<u|d|p|x> (menu server dengan papan kekunci: atas, bawah, pilih, keluar), hotkey:<nama>:<1|0> (kekunci F PC), attack (butang tumbuk GTA), stick (kayu bedik ke depan 2 s)
//        S5c: aim (bidik 4 s: mod kamera 53, KEY_HANDBRAKE, kunci sasaran pemain lain pertama), fire (bidik + tembak 3 s:
//        KEY_FIRE, peluru senjata di tangan turun 1 setiap 0.25 s)
//        S6a: enter (naik kenderaan terdekat sebagai pemandu, task 1.5 s), exit (keluar, task 1 s), drive (pandu 3 s)
//        S6c: tap:passenger (tekan butang penumpang, kalau "UI pb" terakhir menunjukkannya)
//        S7a: crash (kenderaan yang dipandu rosak macam langgar dinding: teras hantar RPC 106)
//        S7b: push (kenderaan kosong terdekat / yang kita duduk sebagai penumpang ditolak 2 m/s selama 2 s: sync 209)
//        S9d: swing (butang tumbuk 0.4 s: KEY_FIRE 207, kena pemain lain dekat = GiveDamage), driveby:left /
//        driveby:right (pemandu: KEY_LOOK_* + KEY_FIRE 200 selama 2 s, peluru palsu kena pemain lain = GiveDamage)
//        footkeys:<kekunci>:<saat> (kekunci tambahan dalam sync 207, contoh 144 = bidik + gaya khas tumbukan, 160 = bidik +
//        lompat: tangkis)
//        S9e: hitcar (tembakan palsu kena kenderaan pemain lain pertama yang dalam kenderaan: 206 jenis 2)
//        S9f: hold:<saat> (KEY_FIRE ditahan tanpa bidik: baling bom tangan / satchel, detonator, flamethrower)
//        S9g: carkeys:<kekunci>:<saat> (pemandu: kekunci tambahan dalam sync 200, contoh 1 = KEY_ACTION senapang Hunter,
//        4 = KEY_FIRE roket / flare, 128 = KEY_HANDBRAKE kunci Hydra; beberapa boleh bertindih)
//        S9h: turret:<darjah>:<saat> (pemandu kenderaan turret: kamera mod 18 pusing <darjah> ke kiri selama <saat>,
//        aim 203 setiap kitaran sync 200)
//        S9i: anim:<pustaka>:<nama>:<saat> (animasi bernama pada ped sendiri, ulang selama <saat>, dilapor dalam sync
//        207 macam animasi GTA: contoh PARACHUTE:PARA_float = payung terjun)
//        S8a: modshop (event skrip carmod1 palsu untuk kenderaan yang kita pandu, 0.6 s sekali: masuk Loco Low Co,
//        komponen 1010 + 1009, paintjob 2, warna 3/1, keluar = RPC 96)
//        S10: dlg:<butang>:<item>:<teks> (jawab dialog terakhir "UI dlg" macam mcui: dlg_resp [id, butang, item, teks],
//        teks '_' = ruang), click:<nama> (ketik pemain dalam senarai pemain: sb_click [id])
//        S11c: tdtap:<x>:<y> (jari tekan + angkat pada lapisan sentuh mcui #tds, x y skrin maya textdraw 640 x 448 =
//        td_touch fasa 0 lalu 2), tddown:<x>:<y> / tdmove:<x>:<y> / tdup:<x>:<y> (satu fasa), esc (kekunci ESC panel
//        kekunci = td_cancel)
//        S13 (skrin palsu 1280 x 720, kamera palsu fake_game.cpp): pick:<model> (ketik objek pertama dengan model tu),
//        pick:none (ketik langit), soesc (ESC mod pilih objek), oe:cancel / move / rotate / scale / save (bar editor),
//        drag:<x|y|z>:<banyak> (jari seret pemegang paksi: meter, darjah atau skala ikut mod, 0.3 s)
//        S14: mapclick:<x>:<y> (pemain letak penanda destinasi atas peta jeda GTA, pintu #51)
//        S16: footkeys + stick juga jadi kekunci sync penonton 212
//        S17: menu:1 / menu:0 (menu GTA dibuka / ditutup: audio stream senyap), radio:<peratus> (kuat radio tetapan GTA)
//        S18: actor:hit:<id> (tembakan kita kena aktor: 206 + RPC 177 kalau dia tak kebal), actor:aim:<id> (sasaran kunci
//        1.5 s: paket 204), menurow:<baris> / menuexit (jawab menu server terakhir macam mcui)
//        S19: type:<teks> (taip dalam bar chat, '_' = ruang), pause:<saat> (tiada frame: macam menu jeda, pemain lain nampak
//        ikon AFK), hitobj:<model> (tembakan kita kena objek server pertama dengan model tu: 206 jenis 3)
//        M4: talk:<kekunci>:<saat> (tahan kekunci voice, contoh talk:66:4 = B), voicedevice:0 / :1 (peranti bunyi berhenti / jalan)
//        M4b: button:<saat> (jari tahan butang TALK mcui), button:lock:<saat> (ketik dua kali = kunci, ketik lagi selepas saat tu)
//   mic:<nada> (M4): telefon ni ada mikrofon, bunyinya nada tu (Hz); tiada mic: = dengar sahaja
//   micask:yes / micask:no (M4b): telefon tanya dulu bila TALK pertama kali ditekan, pemain benarkan / tolak
//   cfg:<kunci=nilai> (S20): baris SAMP/sa-mp.cfg yang sudah ada sebelum app dibuka (tiada cfg: = fail belum wujud)
//   semakan S3: line:<a>|<b>|... (satu baris log mengandungi semua bahagian) | count:<n>:<teks> (n baris log)
//   semakan S9c: none:<a>|<b>|... (TIADA baris log yang mengandungi semua bahagian, contoh mesej untuk pemain lain)
//   semakan S15: order:<a>|<b> (baris pertama dengan a muncul sebelum baris pertama dengan b)
//               | between:<a>|<b>|<c> (selepas baris pertama dengan a, b muncul sebelum c)
//   semakan S19: burst:<n>:<teks> (tepat n baris log, semua dalam 0.1 s) | chatlog:<teks> (dalam SAMP/chatlog.txt bot)
//   semakan S20: cfgfile:<kunci=nilai> (baris penuh dalam SAMP/sa-mp.cfg bot selepas app ditutup)
//               | exact:<n>:<a>|<b>|... (tepat n baris log yang mengandungi semua bahagian)
//               | file:<nama>:<a>|<b>|... (satu baris dalam fail SAMP/<nama> bot mengandungi semua bahagian)
//   bot: tekan butang skrin pilih kelas macam pemain. Kali pertama: > > SPAWN (kelas 3, server tolak) < SPAWN;
//        kali seterusnya: SPAWN. Selang 1.5 s. bot_spawn: terus SPAWN kelas 0 (S3). walk: game palsu hantar sync
//        on-foot berjalan dalam bulatan 3 m (S3, pemain lain nampak bot bergerak); tindakan walk:0 = berdiri di tempat server letak, walk:1 = jalan.
//   stdin: setiap baris yang masuk = satu tindakan macam selepas "=" dalam on:, terus dibuat; "quit" atau paip ditutup = tamat, dan
//        semakan dikira (tools/pc/phases.py mengarah pemain kedua begini).
// Keluar 0 bila semua semakan jumpa dalam log; 1 kalau ada yang tiada.
#include "mc_samp.h"

#include "../../source/samp/core/local_player.h"
#include "../../source/samp/core/network.h"
#include "../../source/samp/core/samp_core.h"
#include "../../source/samp/core/camera.h"
#include "../../source/samp/core/textdraws.h"
#include "../../source/samp/core/objects.h"
#include "../../source/samp/core/game.h"
#include "../../source/samp/core/labels.h"
#include "../../source/samp/core/map_markers.h"
#include "../../source/samp/core/world_bounds.h"
#include "../../source/samp/core/object_edit.h"
#include "../../source/samp/core/pickups.h"
#include "../../source/samp/core/voice.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <iostream>
#include <mutex>
#include <sys/stat.h>
#include <unistd.h>
#include <string>
#include <thread>
#include <vector>


void fake_walk(bool on);  // fake_game.cpp (S3: arg "walk")
void fake_stick_up(double duration);  // fake_game.cpp (S5b: pencetus "stick")
void fake_attack();                   // fake_game.cpp (S5b: pencetus "attack")
void fake_press(char key);            // fake_game.cpp (pencetus "press:f", "press:g", "press:h")
void fake_aim(double duration, bool fire);  // fake_game.cpp (S5c: pencetus "aim" / "fire")
void fake_shot_by();                        // fake_game.cpp (S9a: pencetus "shotby")
void fake_combat(const char *action);       // fake_game.cpp (S9b: "hit" / "miss" / "hurt", S9e: "hitcar", S19d: "hitobj:<model>")
void fake_hold(double duration);            // fake_game.cpp (S9f: pencetus "hold:<saat>")
void fake_carkeys(const char *spec);        // fake_game.cpp (S9g: pencetus "carkeys:<kekunci>:<saat>")
void fake_turret(const char *spec);         // fake_game.cpp (S9h: pencetus "turret:<darjah>:<saat>")
void fake_anim(const char *spec);           // fake_game.cpp (S9i: pencetus "anim:<pustaka>:<nama>:<saat>")
void fake_swing();                          // fake_game.cpp (S9d: pencetus "swing" = butang tumbuk)
void fake_actor_action(const char *action);  // fake_actor.cpp (S18a: "actor:hit:<id>" / "actor:aim:<id>")
void fake_footkeys(const char *spec);       // fake_game.cpp (pencetus "footkeys:<kekunci>:<saat>")
void fake_driver_driveby(bool left);        // fake_game.cpp (S9d: pencetus "driveby:left" / "driveby:right")
void fake_vehicle_action(const char *action);  // fake_game.cpp (S6a: enter / exit / drive, S7a: crash, S7b: push, S8a: modshop)
void fake_menu(bool open);                  // fake_sound.cpp (S17: pencetus "menu:1" / "menu:0")
void fake_radio_volume(float volume);       // fake_sound.cpp (S17: pencetus "radio:<peratus>")
void fake_microphone(double tone);          // fake_sound.cpp (M4: arg "mic:<nada>")
void fake_voice_device(bool on);            // fake_sound.cpp (M4: pencetus "voicedevice:0" / "voicedevice:1")
void fake_microphone_question(bool yes);    // fake_sound.cpp (M4b: arg "micask:yes" / "micask:no")
// S4: folder data = /tmp/mc_samp_test/<nama bot>/ (fail /save /rs; S9c fon SAMP/fonts/gtaweap3.ttf palsu dari CI)
std::string DataFolder;

namespace
{
std::mutex Lock;
std::vector<std::string> Log;
auto Start = std::chrono::steady_clock::now();

double seconds()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
}

void record(const std::string &line)
{
    std::lock_guard<std::mutex> k(Lock);
    printf("[%7.3f] %s\n", seconds(), line.c_str());
    fflush(stdout);
    Log.push_back(line);
}

bool has_line(const std::string &needle, size_t from = 0, size_t *found_at = nullptr)
{
    std::lock_guard<std::mutex> k(Lock);
    for (size_t i = from; i < Log.size(); i++)
        if (Log[i].find(needle) != std::string::npos)
        {
            if (found_at)
                *found_at = i;
            return true;
        }
    return false;
}

size_t count_lines(const std::string &needle)
{
    std::lock_guard<std::mutex> k(Lock);
    size_t n = 0;
    for (const std::string &b : Log)
        n += b.find(needle) != std::string::npos ? 1 : 0;
    return n;
}

// Bot skrin pilih kelas: ikut "UI spawn {...}" dari local_player.cpp
bool SpawnScreen;
int ScreenOpenCount;
double OpenTime;
size_t BotStep;

bool SpawnOnly;  // S3: arg "bot_spawn" = terus SPAWN kelas 0 setiap kali skrin dibuka

// S4: arg "say:<teks>" / "cmd:/<arahan>" = dihantar lewat bar chat (chat_send) ikut urutan, 3 s selepas spawn
// pertama, selang 2 s (teks: '_' jadi ruang). "wait:<saat>" = rehat sebelum yang seterusnya (contoh /q selepas S3).
std::vector<std::string> ChatPlan;  // "\t<saat>" = rehat
size_t ChatStep;
double NextChat;  // 0 = belum spawn
bool Quit;  // /q /quit: mc_samp_platform_quit

void bot(bool active)
{
    if (!active || !SpawnScreen)
        return;
    static const char *const FirstPlan[] = {"sp_next", "sp_next", "sp_spawn", "sp_prev", "sp_spawn"};
    static const char *const OtherPlan[] = {"sp_spawn"};
    const bool first = ScreenOpenCount == 1 && !SpawnOnly;
    const char *const *plan = first ? FirstPlan : OtherPlan;
    const size_t n = first ? 5 : 1;
    if (BotStep >= n || seconds() < OpenTime + 1.5 * (double)(BotStep + 1))
        return;
    record(std::string("BOT press ") + plan[BotStep]);
    mc_ui_receive(plan[BotStep], "[]");
    BotStep++;
}

// bar chat mcui: '_' = ruang
void type_chat(std::string text)
{
    for (char &c : text)
        c = c == '_' ? ' ' : c;
    std::string json = "[\"";
    for (char c : text)
    {
        if (c == '"' || c == '\\')
            json += '\\';
        json += c;
    }
    json += "\"]";
    record("BOT chat_send " + text);
    mc_ui_receive("chat_send", json.c_str());
}

void bot_chat()
{
    if (ChatStep >= ChatPlan.size())
        return;
    if (NextChat == 0.0)
    {
        if (has_line("RPC 52 sent"))
            NextChat = seconds() + 3.0;
        return;
    }
    if (seconds() < NextChat)
        return;
    const std::string text = ChatPlan[ChatStep++];
    if (!text.empty() && text[0] == '\t')
    {
        NextChat = seconds() + atof(text.c_str() + 1);
        record("BOT chat wait " + text.substr(1) + " s");
        return;
    }
    NextChat = seconds() + 2.0;
    type_chat(text);
}

// S5b: pencetus "on:<teks>=<buat>[@saat]" (bot balas mesej ujian server, contoh tekan F semasa menari)
struct Trigger
{
    std::string needle, action;
    double delay = 1.0, seen = -1.0;
    bool fired = false;
};
std::vector<Trigger> Triggers;

void add_trigger(const char *arg)
{
    std::string v = arg;
    const size_t eq = v.find('=');
    if (eq == std::string::npos)
        return;
    Trigger t;
    t.needle = v.substr(0, eq);
    t.action = v.substr(eq + 1);
    const size_t at = t.action.find('@');
    if (at != std::string::npos)
    {
        t.delay = atof(t.action.c_str() + at + 1);
        t.action = t.action.substr(0, at);
    }
    for (char &c : t.needle)
        c = c == '_' ? ' ' : c;
    Triggers.push_back(t);
}

// S6c: tekan butang penumpang macam pemain (hanya kalau teras sedang menunjukkannya)
void tap_seat()
{
    bool shown = false;
    {
        std::lock_guard<std::mutex> k(Lock);
        for (size_t i = Log.size(); i-- > 0;)
            if (Log[i].compare(0, 6, "UI pb ") == 0)
            {
                shown = Log[i][6] == '[';
                break;
            }
    }
    record(shown ? "BOT passenger seat button pressed" : "BOT tap: no passenger seat button on the screen");
    if (shown)
        mc_ui_receive("pseat", "");
}

// S10: jawab dialog terakhir yang teras hantar ke mcui ("UI dlg {"id":N,...}"), macam mcui dlgResp
void answer_dialog(const std::string &spec)
{
    long id = -1;
    {
        std::lock_guard<std::mutex> k(Lock);
        const std::string head = "UI dlg {\"id\":";
        for (size_t i = Log.size(); i-- > 0;)
            if (Log[i].compare(0, head.size(), head) == 0)
            {
                id = strtol(Log[i].c_str() + head.size(), nullptr, 10);
                break;
            }
    }
    const size_t a = spec.find(':');
    const size_t b = a == std::string::npos ? std::string::npos : spec.find(':', a + 1);
    if (id < 0 || b == std::string::npos)
    {
        record("BOT dlg: " + std::string(id < 0 ? "no dialog shown" : "bad spec " + spec));
        return;
    }
    std::string json = "[" + std::to_string(id) + "," + std::to_string(atol(spec.substr(0, a).c_str())) + "," +
                       std::to_string(atol(spec.substr(a + 1, b - a - 1).c_str())) + ",\"";
    for (char c : spec.substr(b + 1))
    {
        if (c == '"' || c == '\\')
            json += '\\';
        json += c == '_' ? ' ' : c;
    }
    json += "\"]";
    record("BOT dlg_resp " + json);
    mc_ui_receive("dlg_resp", json.c_str());
}

// S11c: sentuhan lapisan mcui #tds macam index.html: td_touch [fasa, x / lebar, y / tinggi]; spec "x:y" dalam unit
// textdraw 640 x 448 (pecahan skrin sama untuk mana-mana saiz)
void td_touch(int phase, const std::string &spec)
{
    const size_t c = spec.find(':');
    if (c == std::string::npos)
    {
        record("BOT td_touch: bad spec " + spec);
        return;
    }
    char json[96];
    snprintf(json, sizeof(json), "[%d,%.6f,%.6f]", phase, std::atof(spec.substr(0, c).c_str()) / 640.0,
             std::atof(spec.substr(c + 1).c_str()) / 448.0);
    record(std::string("BOT td_touch ") + json);
    mc_ui_receive("td_touch", json);
}

// S13: satu jari palsu atas skrin game, diberi kepada teras setiap frame macam pintu sentuhan #49 di telefon
struct TouchPlan
{
    bool down = false;
    float x = 0.0f, y = 0.0f, dx = 0.0f, dy = 0.0f;  // gerak setiap langkah
    int steps = 0;
    double next = 0.0;
} Touch;

void touch_start(float x, float y, float dx, float dy, int steps)
{
    Touch.down = true;
    Touch.x = x;
    Touch.y = y;
    Touch.dx = dx;
    Touch.dy = dy;
    Touch.steps = steps;
    Touch.next = seconds() + 0.05;
}

void touch_frame()
{
    if (Touch.down && seconds() >= Touch.next)
    {
        Touch.next = seconds() + 0.03;
        if (Touch.steps > 0)
        {
            Touch.steps--;
            Touch.x += Touch.dx;
            Touch.y += Touch.dy;
        }
        else
            Touch.down = false;
    }
    mcsamp::object_edit_touch(0, Touch.down, Touch.x, Touch.y);
}

void tap_object(const std::string &spec)
{
    if (spec == "none")
    {
        record("BOT finger taps the sky");
        touch_start(640.0f, 20.0f, 0.0f, 0.0f, 0);
        return;
    }
    const int model = atoi(spec.c_str());
    for (int id = 0; id < mcsamp::ObjectIds; id++)
    {
        mcsamp::ObjectState s;
        float x = 0.0f, y = 0.0f;
        if (!mcsamp::object_state((uint16_t)id, s) || s.server_model != model ||
            !mcsamp::game::world_to_screen(s.pos, x, y))
            continue;
        char line[96];
        snprintf(line, sizeof(line), "BOT finger taps object %d (model %d) at %.0f,%.0f", id, model, x, y);
        record(line);
        touch_start(x, y, 0.0f, 0.0f, 0);
        return;
    }
    record("BOT pick: no object with model " + spec + " on the screen");
}

void drag_handle(const std::string &spec)
{
    const mcsamp::GizmoLayout &l = mcsamp::object_edit_layout();
    const int axis = spec.empty() ? -1 : spec[0] - 'x';
    if (axis < 0 || axis > 2 || spec.size() < 3 || spec[1] != ':' || !l.valid)
    {
        record("BOT drag: " + std::string(l.valid ? "bad spec " + spec : "no handles on the screen"));
        return;
    }
    // mod dari "UI oe {"m":N,..." terakhir
    int mode = 0;
    {
        std::lock_guard<std::mutex> k(Lock);
        for (size_t i = Log.size(); i-- > 0;)
            if (Log[i].compare(0, 11, "UI oe {\"m\":") == 0)
            {
                mode = Log[i][11] - '0';
                break;
            }
    }
    const float amount = (float)atof(spec.c_str() + 2);
    const float size = std::sqrt(l.per_unit[axis][0] * l.per_unit[axis][0] + l.per_unit[axis][1] * l.per_unit[axis][1]);
    const float pixels = mode == 0 ? amount * size : amount / (mode == 1 ? 400.0f : 2.5f) * 720.0f;
    char line[128];
    snprintf(line, sizeof(line), "BOT finger drags handle %c by %.1f pixels from %.0f,%.0f (%s %+.2f)", "XYZ"[axis],
             pixels, l.handle[axis][0], l.handle[axis][1], mode == 0 ? "move" : mode == 1 ? "rotate" : "scale", amount);
    record(line);
    touch_start(l.handle[axis][0], l.handle[axis][1], l.dir[axis][0] * pixels / 10.0f, l.dir[axis][1] * pixels / 10.0f,
                10);
}

// S18b: jawab menu server yang terakhir dipapar macam mcui: "menurow:<baris>" = menu_row [id, baris], "menuexit" =
// menu_exit [id]
void answer_menu(const std::string &action)
{
    std::string id;
    {
        std::lock_guard<std::mutex> k(Lock);
        for (size_t i = Log.size(); i-- > 0 && id.empty();)
            if (Log[i].compare(0, 14, "UI menu {\"id\":") == 0)
                id = std::to_string(atoi(Log[i].c_str() + 14));
    }
    const bool exit = action == "menuexit";
    const std::string json = "[" + id + (exit ? "" : "," + action.substr(8)) + "]";
    record(std::string("BOT ") + (exit ? "menu_exit " : "menu_row ") + json);
    mc_ui_receive(exit ? "menu_exit" : "menu_row", json.c_str());
}

// S10: ketik pemain ikut nama dalam senarai pemain (mcui sb_click [id])
void click_player(const std::string &name)
{
    for (int i = 0; i < mcsamp::MaxPlayers; i++)
    {
        const mcsamp::Player &p = mcsamp::player(i);
        if (!p.present || name != p.name)
            continue;
        const std::string json = "[" + std::to_string(i) + "]";
        record("BOT sb_click " + name + " " + json);
        mc_ui_receive("sb_click", json.c_str());
        return;
    }
    record("BOT sb_click: no player named " + name);
}

double PausedUntil = 0.0;  // S19a: tiada frame (menu jeda / app ditutup sekejap); thread rangkaian RakNet terus hidup

// S19b: teks /dl + /ctd yang patut dilukis, sekali setiap benda
void debug_labels(const std::vector<mcsamp::LabelSpot> &spots)
{
    static std::vector<std::string> seen;
    for (const mcsamp::LabelSpot &s : spots)
    {
        if (s.id != 0xFFFF)
            continue;
        std::string text = s.label->text;
        const std::string key = text.substr(0, text.find(','));
        if (std::find(seen.begin(), seen.end(), key) != seen.end())
            continue;
        seen.push_back(key);
        std::replace(text.begin(), text.end(), '\n', '/');
        record("LABEL " + text);
    }
}

// M4: kekunci voice yang sedang ditahan
struct HeldKey
{
    int key;
    double until;
};
std::vector<HeldKey> HeldKeys;

void record_talk()
{
    char line[64];
    snprintf(line, sizeof(line), "BOT talks at %.3f",
             std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count());
    record(line);
}

void hold_voice_key(const std::string &spec)
{
    int key = 0;
    double length = 0.0;
    if (sscanf(spec.c_str(), "%d:%lf", &key, &length) != 2)
        return;
    record_talk();
    mcsamp::voice_key((uint8_t)key, true);
    HeldKeys.push_back({key, seconds() + length});
}

// jari pada butang TALK, macam mcui: acara "talk" [1] ditekan, [0] diangkat
struct TalkTouch
{
    double at;
    bool down;
};
std::vector<TalkTouch> TalkTouches;
bool TalkSlow;  // frame selepas tekanan pertama tersekat, macam telefon perlahan yang sedang membuka mikrofon

void touch_talk_button(const std::string &spec)
{
    const double now = seconds();
    record_talk();
    if (spec.compare(0, 5, "lock:") == 0)
    {
        const double end = now + std::atof(spec.c_str() + 5);
        TalkTouches = {{now, true}, {now + 0.1, false}, {now + 0.25, true}, {now + 0.35, false}, {end, true}, {end + 0.1, false}};
        TalkSlow = true;
    }
    else
        TalkTouches = {{now, true}, {now + std::atof(spec.c_str()), false}};
}

void send_talk_touch()
{
    mc_ui_receive("talk", TalkTouches.front().down ? "[1]" : "[0]");
    TalkTouches.erase(TalkTouches.begin());
}

void move_talk_finger()
{
    if (TalkSlow && TalkTouches.size() == 5)  // jari terus mengetik semasa gelung game tersekat 0.6 saat
    {
        TalkSlow = false;
        while (TalkTouches.size() > 2)
        {
            std::this_thread::sleep_for(std::chrono::duration<double>(TalkTouches.front().at - seconds()));
            send_talk_touch();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }
    while (!TalkTouches.empty() && seconds() >= TalkTouches.front().at)
        send_talk_touch();
}

void release_voice_keys()
{
    for (size_t i = HeldKeys.size(); i-- > 0;)
        if (seconds() >= HeldKeys[i].until)
        {
            mcsamp::voice_key((uint8_t)HeldKeys[i].key, false);
            HeldKeys.erase(HeldKeys.begin() + (std::ptrdiff_t)i);
        }
}

void run_action(const std::string &action)
{
    if (action == "quit")
        Quit = true;
    else if (action == "walk:0" || action == "walk:1")
        fake_walk(action == "walk:1");
    else if (!action.compare(0, 3, "ui:"))  // butang halaman mcui tanpa argumen, contoh ui:sp_next (pilih kelas)
        mc_ui_receive(action.c_str() + 3, "[]");
    else if (!action.compare(0, 4, "key:"))
        mc_ui_receive("key", ("[\"" + action.substr(4) + "\"]").c_str());
    else if (action == "attack")
        fake_attack();
    else if (action.compare(0, 6, "press:") == 0)
        fake_press(action[6]);
    else if (action.compare(0, 7, "hotkey:") == 0)
        mc_samp_key(action.substr(7, action.rfind(':') - 7).c_str(), action.back() == '1');
    else if (action == "stick")
        fake_stick_up(2.0);
    else if (action == "shotby")
        fake_shot_by();
    else if (action == "hit" || action == "miss" || action == "hurt" || action == "hitcar" ||
             action.compare(0, 7, "hitobj:") == 0)
        fake_combat(action.c_str());
    else if (action == "swing")
        fake_swing();
    else if (action.compare(0, 6, "actor:") == 0)
        fake_actor_action(action.c_str() + 6);
    else if (action.compare(0, 8, "menurow:") == 0 || action == "menuexit")
        answer_menu(action);
    else if (action.compare(0, 9, "footkeys:") == 0)
        fake_footkeys(action.c_str() + 9);
    else if (action.compare(0, 5, "hold:") == 0)
        fake_hold(std::atof(action.c_str() + 5));
    else if (action.compare(0, 8, "carkeys:") == 0)
        fake_carkeys(action.c_str() + 8);
    else if (action.compare(0, 7, "turret:") == 0)
        fake_turret(action.c_str() + 7);
    else if (action.compare(0, 5, "anim:") == 0)
        fake_anim(action.c_str() + 5);
    else if (action == "driveby:left" || action == "driveby:right")
        fake_driver_driveby(action == "driveby:left");
    else if (action == "aim")
        fake_aim(4.0, false);
    else if (action == "fire")
        fake_aim(3.0, true);
    else if (action == "enter" || action == "exit" || action == "drive" || action == "crash" ||
             action == "push" || action == "modshop")
        fake_vehicle_action(action.c_str());
    else if (action == "tap:passenger")
        tap_seat();
    else if (action.compare(0, 4, "dlg:") == 0)
        answer_dialog(action.substr(4));
    else if (action.compare(0, 6, "click:") == 0)
        click_player(action.substr(6));
    else if (action.compare(0, 6, "tdtap:") == 0)
    {
        td_touch(0, action.substr(6));
        td_touch(2, action.substr(6));
    }
    else if (action.compare(0, 7, "tddown:") == 0)
        td_touch(0, action.substr(7));
    else if (action.compare(0, 7, "tdmove:") == 0)
        td_touch(1, action.substr(7));
    else if (action.compare(0, 5, "tdup:") == 0)
        td_touch(2, action.substr(5));
    else if (action == "esc")
    {
        record("BOT td_cancel (ESC key in the key panel)");
        mc_ui_receive("td_cancel", "[]");
    }
    else if (action.compare(0, 5, "pick:") == 0)
        tap_object(action.substr(5));
    else if (action == "soesc")
    {
        record("BOT so_cancel (ESC key in the key panel)");
        mc_ui_receive("so_cancel", "[]");
    }
    else if (action.compare(0, 5, "drag:") == 0)
        drag_handle(action.substr(5));
    else if (action.compare(0, 9, "mapclick:") == 0)
    {
        float x = 0.0f, y = 0.0f;
        sscanf(action.c_str() + 9, "%f:%f", &x, &y);
        record("BOT waypoint on the pause map at " + action.substr(9));
        mcsamp::map_clicked(x, y);
    }
    else if (action.compare(0, 5, "talk:") == 0)
        hold_voice_key(action.substr(5));
    else if (action.compare(0, 7, "button:") == 0)
        touch_talk_button(action.substr(7));
    else if (action.compare(0, 12, "voicedevice:") == 0)
        fake_voice_device(action[12] == '1');
    else if (action == "menu:1" || action == "menu:0")
        fake_menu(action == "menu:1");
    else if (action.compare(0, 5, "type:") == 0)
        type_chat(action.substr(5));
    else if (action.compare(0, 6, "pause:") == 0)
        PausedUntil = seconds() + std::atof(action.c_str() + 6);
    else if (action.compare(0, 6, "radio:") == 0)
        fake_radio_volume((float)std::atof(action.c_str() + 6) / 100.0f);
    else if (action.compare(0, 3, "oe:") == 0)
    {
        static const char *const Buttons[] = {"cancel", "move", "rotate", "scale", "save"};
        for (int i = 0; i < 5; i++)
            if (action.substr(3) == Buttons[i])
            {
                record("BOT oe_btn [" + std::to_string(i) + "] (" + Buttons[i] + ")");
                mc_ui_receive("oe_btn", ("[" + std::to_string(i) + "]").c_str());
            }
    }
}

// "stdin": setiap baris yang masuk = satu tindakan, sekarang juga (tools/pc/phases.py mengarah pemain kedua). Paip ditutup = keluar
std::mutex OrderLock;
std::deque<std::string> Orders;
void read_orders()
{
    for (std::string line; std::getline(std::cin, line);)
    {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
            line.pop_back();
        std::lock_guard<std::mutex> k(OrderLock);
        Orders.push_back(line);
    }
    std::lock_guard<std::mutex> k(OrderLock);
    Orders.push_back("quit");
}

void run_orders()
{
    for (;;)
    {
        std::string action;
        {
            std::lock_guard<std::mutex> k(OrderLock);
            if (Orders.empty())
                return;
            action = Orders.front();
            Orders.pop_front();
        }
        record("BOT order: " + action);
        run_action(action);
    }
}

void run_triggers()
{
    release_voice_keys();
    move_talk_finger();
    run_orders();
    for (Trigger &t : Triggers)
    {
        if (t.fired)
            continue;
        if (t.seen < 0.0)
        {
            if (has_line(t.needle))
                t.seen = seconds();
            continue;
        }
        if (seconds() < t.seen + t.delay)
            continue;
        t.fired = true;
        record("BOT trigger \"" + t.needle + "\": " + t.action);
        run_action(t.action);
    }
}

// "a|b|c": baris yang mengandungi semua bahagian
std::vector<std::string> parts_of(const std::string &value)
{
    std::vector<std::string> parts;
    for (size_t from = 0;;)
    {
        const size_t bar = value.find('|', from);
        parts.push_back(value.substr(from, bar == std::string::npos ? std::string::npos : bar - from));
        if (bar == std::string::npos)
            return parts;
        from = bar + 1;
    }
}

bool contains_all(const std::string &line, const std::vector<std::string> &parts)
{
    for (const std::string &part : parts)
        if (line.find(part) == std::string::npos)
            return false;
    return true;
}

size_t count_all(const std::string &value)
{
    const std::vector<std::string> parts = parts_of(value);
    std::lock_guard<std::mutex> k(Lock);
    size_t n = 0;
    for (const std::string &l : Log)
        n += contains_all(l, parts);
    return n;
}

bool check(const std::string &s)
{
    if (s == "connected")
        return has_line("-> connected");
    if (s == "rejected")
        return has_line("-> rejected");
    if (s == "no_answer")
        return has_line("server not responding");
    if (s == "lan_search")
        return has_line("WiFi server search: ");
    if (s == "client_check")
        return has_line("ClientCheck: type");
    if (s == "spawn_denied")
        return has_line("RequestSpawn denied");
    if (s == "gmx")
    {
        size_t i = 0;
        return has_line("-> server restarting (gmx)", 0, &i) && has_line("-> connected", i + 1);
    }
    const size_t t = s.find(':');
    if (t == std::string::npos)
        return false;
    const std::string kind = s.substr(0, t), value = s.substr(t + 1);
    if (kind == "join")
        return has_line("ServerJoin: " + value + " (id");
    if (kind == "quit")
        return has_line("ServerQuit: " + value + " (id");
    if (kind == "score")
        return has_line(": score " + value + ",");
    if (kind == "time")
        return has_line("WorldTime: world hour " + value) || has_line(", hour " + value + ", weather");
    if (kind == "notice")
        return has_line("UI cst {\"k\":\"") && has_line("\"t\":\"" + value);
    if (kind == "class")
    {
        const size_t u = value.find(':');
        if (u == std::string::npos)
            return false;
        return has_line("RequestClass class " + value.substr(0, u) + ": allowed 1, skin " + value.substr(u + 1) + ",");
    }
    if (kind == "spawn")
        return count_lines("; RPC 52 sent") >= (size_t)atoi(value.c_str());
    if (kind == "death")
        return count_lines(": RPC 53 sent") >= (size_t)atoi(value.c_str());
    if (kind == "screen")
        return count_lines("class selection screen opened #") >= (size_t)atoi(value.c_str());
    if (kind == "fake")
        return has_line("FAKE " + value);
    if (kind == "log")
        return has_line(value);
    if (kind == "line")
        return count_all(value) > 0;  // satu baris log yang mengandungi semua bahagian "a|b|c"
    if (kind == "none")
        return count_all(value) == 0;  // S9c: TIADA baris log yang mengandungi semua bahagian "a|b|c"
    if (kind == "exact" || kind == "file")
    {
        // exact:<n>:<a>|<b> = tepat n baris log; file:<nama>:<a>|<b> = satu baris dalam SAMP/<nama> bot
        const size_t u = value.find(':');
        if (u == std::string::npos)
            return false;
        const std::string rest = value.substr(u + 1);
        if (kind == "exact")
            return count_all(rest) == (size_t)atoi(value.c_str());
        const std::vector<std::string> parts = parts_of(rest);
        FILE *f = fopen((DataFolder + "SAMP/" + value.substr(0, u)).c_str(), "rb");
        char line[1024];
        bool found = false;
        while (f && !found && fgets(line, sizeof(line), f))
            found = contains_all(line, parts);
        if (f)
            fclose(f);
        return found;
    }
    if (kind == "order")
    {
        // order:<a>|<b> = baris pertama yang mengandungi a muncul sebelum baris pertama yang mengandungi b
        const size_t u = value.find('|');
        size_t a = 0, b = 0;
        return u != std::string::npos && has_line(value.substr(0, u), 0, &a) && has_line(value.substr(u + 1), 0, &b) && a < b;
    }
    if (kind == "between")
    {
        // between:<a>|<b>|<c> = selepas baris pertama dengan a, satu baris dengan b muncul sebelum baris dengan c
        const std::vector<std::string> p = parts_of(value);
        size_t a = 0, b = 0, c = 0;
        return p.size() == 3 && has_line(p[0], 0, &a) && has_line(p[1], a, &b) && has_line(p[2], a, &c) && b < c;
    }
    if (kind == "chatlog" || kind == "cfgfile")  // S19b: baris chatlog.txt mengandungi teks; S20: baris penuh sa-mp.cfg
    {
        const bool whole = kind == "cfgfile";
        FILE *f = fopen((DataFolder + (whole ? "SAMP/sa-mp.cfg" : "SAMP/chatlog.txt")).c_str(), "rb");
        char line[1024];
        bool found = false;
        while (f && !found && fgets(line, sizeof(line), f))
            found = whole ? value + "\r\n" == line : strstr(line, value.c_str()) != nullptr;
        if (f)
            fclose(f);
        return found;
    }
    if (kind == "burst")
    {
        // burst:<n>:<teks> = n baris log dengan teks dalam 0.1 s ("[ 12.345] ..." di depan baris teras)
        const size_t u = value.find(':');
        std::vector<double> times;
        std::lock_guard<std::mutex> k(Lock);
        for (const std::string &l : Log)
            if (u != std::string::npos && l.find(value.substr(u + 1)) != std::string::npos && l[0] == '[')
                times.push_back(atof(l.c_str() + 1));
        const size_t n = (size_t)atoi(value.c_str());
        return n > 0 && times.size() == n && times.back() - times.front() <= 0.1;
    }
    if (kind == "count")
    {
        // count:<n>:<teks> = sekurang-kurangnya n baris log mengandungi teks
        const size_t u = value.find(':');
        if (u == std::string::npos)
            return false;
        return count_lines(value.substr(u + 1)) >= (size_t)atoi(value.substr(0, u).c_str());
    }
    return false;
}
}  // namespace

extern "C" void mc_samp_platform_log(const char *line)
{
    record(line ? line : "");
}

bool base64_decode(const std::string &in, std::vector<unsigned char> &out)
{
    out.clear();
    if (in.size() % 4)
        return false;
    auto value = [](char c) -> int {
        if (c >= 'A' && c <= 'Z')
            return c - 'A';
        if (c >= 'a' && c <= 'z')
            return c - 'a' + 26;
        if (c >= '0' && c <= '9')
            return c - '0' + 52;
        return c == '+' ? 62 : c == '/' ? 63 : -1;
    };
    for (size_t i = 0; i < in.size(); i += 4)
    {
        int v[4], pad = 0;
        for (int j = 0; j < 4; j++)
        {
            const char c = in[i + j];
            if (c == '=' && i + 4 == in.size() && j >= 2)
            {
                v[j] = 0;
                pad++;
                continue;
            }
            if (pad || (v[j] = value(c)) < 0)
                return false;
        }
        const uint32_t n = (uint32_t)v[0] << 18 | (uint32_t)v[1] << 12 | (uint32_t)v[2] << 6 | (uint32_t)v[3];
        out.push_back((unsigned char)(n >> 16));
        if (pad < 2)
            out.push_back((unsigned char)(n >> 8));
        if (pad < 1)
            out.push_back((unsigned char)n);
    }
    return true;
}

// S9c: fon ikon senjata (base64 ~140 KB dari teras): rekod ringkasan sahaja, nyahkod + banding dengan fail data,
// kemudian jawab macam mcui ("wfont_ok" [bait]) supaya laluan log teras diuji
void weapon_font(const char *json)
{
    std::string b = json ? json : "";
    if (b.size() >= 2 && b.front() == '"' && b.back() == '"')
        b = b.substr(1, b.size() - 2);
    std::vector<unsigned char> data, file;
    const bool ok = base64_decode(b, data);
    if (FILE *f = fopen((DataFolder + "SAMP/fonts/gtaweap3.ttf").c_str(), "rb"))
    {
        unsigned char chunk[4096];
        size_t n;
        while ((n = fread(chunk, 1, sizeof(chunk), f)) > 0)
            file.insert(file.end(), chunk, chunk + n);
        fclose(f);
    }
    char line[200];
    snprintf(line, sizeof(line), "UI wfont base64 %zu chars, decodes to %zu bytes%s, same as the data file: %s", b.size(),
             data.size(), ok ? "" : " (BAD base64)", ok && !file.empty() && file == data ? "yes" : "no");
    record(line);
    if (ok && !data.empty())
        mc_ui_receive("wfont_ok", ("[" + std::to_string(data.size()) + "]").c_str());
}

extern "C" void mc_ui_send(const char *ev, const char *json)
{
    if (ev && !strcmp(ev, "wfont"))
    {
        weapon_font(json);
        return;
    }
    record(std::string("UI ") + (ev ? ev : "") + " " + (json ? json : ""));
    if (ev && json && !strcmp(ev, "spawn"))
    {
        const bool open_ = strstr(json, "\"v\":1") != nullptr;
        if (open_ && !SpawnScreen)
        {
            ScreenOpenCount++;
            OpenTime = seconds();
            BotStep = 0;
        }
        SpawnScreen = open_;
    }
}

extern "C" void mc_ui_show(int visible)
{
    record(std::string("UI show ") + (visible ? "1" : "0"));
}

extern "C" int mc_samp_platform_data_path(const char *relative, char *out, size_t size)
{
    if (!relative || strstr(relative, ".."))
        return 0;
    std::string full = DataFolder + relative;
    for (size_t i = 1; i < full.size(); i++)
        if (full[i] == '/')
            mkdir(full.substr(0, i).c_str(), 0755);
    return snprintf(out, size, "%s", full.c_str()) < (int)size;
}

extern "C" void mc_samp_platform_quit(void)
{
    record("QUIT app");
    Quit = true;
}

extern "C" int mc_samp_platform_set_fps(int limit, int *paced)
{
    *paced = limit >= 60;  // skrin 60 Hz
    return 60;
}

#ifndef _WIN32  // samp_bot.exe: fon Windows sebenar
extern "C" void *mc_samp_platform_system_font(const char *, int, size_t *, int *, char *, size_t)  // telefon
{
    return nullptr;
}
#endif

// fail bundle app = source/ui/<path> dalam repo (CI jalan dari akar repo); client ujian tak lukis nametag
extern "C" void *mc_samp_platform_load_asset(const char *path, size_t *size)
{
    std::string full = std::string("source/ui/") + (path ? path : "");
    const char *roots = getenv("MC_TEST_ROOTS");  // S19c: akar sijil server ujian (tools/stream_check/tls_server.py)
    if (roots && path && !strcmp(path, "mcui/ca/cacert.pem"))
        full = roots;
    FILE *f = fopen(full.c_str(), "rb");
    if (!f)
        return nullptr;
    std::vector<char> data;
    char chunk[4096];
    size_t n;
    while ((n = fread(chunk, 1, sizeof(chunk), f)) > 0)
        data.insert(data.end(), chunk, chunk + n);
    fclose(f);
    void *buf = data.empty() ? nullptr : malloc(data.size());
    if (buf)
    {
        memcpy(buf, data.data(), data.size());
        if (size)
            *size = data.size();
    }
    return buf;
}

// Pengesan crash (source/samp/core/crash_trace.cpp): laporan yang pengendali crash platform tulis, dijana sekali 2 s lepas
// tersambung (RPC InitGame / ServerJoin masih dalam 48 terakhir) dan dirakam "crash report: ..." untuk semakan CI.
void crash_report_selftest()
{
    char path[] = "/tmp/mc_samp_crash_XXXXXX";
    const int fd = mkstemp(path);
    if (fd < 0)
        return;
    mc_samp_crash_report(fd);
    lseek(fd, 0, SEEK_SET);
    std::string text;
    char buf[4096];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0)
        text.append(buf, (size_t)n);
    close(fd);
    unlink(path);
    size_t start = 0;
    while (start < text.size())
    {
        size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        record("crash report: " + text.substr(start, end - start));
        start = end + 1;
    }
}

// Ada hanya bila source/malaycity dipaut sekali (tools/cef_check/build.sh): platform 3 = PC, 1 = Android (pilihan "phone"); build 1
extern "C" void mc_malaycity_start(int platform, int build) __attribute__((weak));

int main(int argc, char **argv)
{
    if (argc < 5)
    {
        fprintf(stderr, "usage: %s <host> <port> <name> <seconds> [checks ...]\n", argv[0]);
        return 2;
    }
    const double duration = atof(argv[4]);
    DataFolder = std::string("/tmp/mc_samp_test/") + argv[3] + "/";
    char config[1024];
    mc_samp_platform_data_path("SAMP/sa-mp.cfg", config, sizeof(config));  // cipta folder
    remove(config);
    for (int i = 5; i < argc; i++)
        if (!strncmp(argv[i], "cfg:", 4))
            if (FILE *f = fopen(config, "ab"))
            {
                fprintf(f, "%s\r\n", argv[i] + 4);
                fclose(f);
            }
    for (int i = 5; i < argc; i++)
        if (!strncmp(argv[i], "mic:", 4))
            fake_microphone(atof(argv[i] + 4));
        else if (!strncmp(argv[i], "micask:", 7))
            fake_microphone_question(!strcmp(argv[i] + 7, "yes"));
    mc_samp_setup(1, argv[3]);
    bool phone = false;
    for (int i = 5; i < argc; i++)
        phone = phone || !strcmp(argv[i], "phone");
    if (mc_malaycity_start)
        mc_malaycity_start(phone ? 1 : 3, 1);
    if (!strcmp(argv[1], "lan"))
        mc_samp_server_lan(atoi(argv[2]), "0.3.7");
    else
        mc_samp_server(argv[1], atoi(argv[2]), "", "0.3.7");
    mc_ui_receive("ready", "[]");  // macam mcui baru dimuat

    bool board_opened = false, use_bot = false, directed = false;
    for (int i = 5; i < argc; i++)
    {
        use_bot = use_bot || !strcmp(argv[i], "bot") || !strcmp(argv[i], "bot_spawn");
        SpawnOnly = SpawnOnly || !strcmp(argv[i], "bot_spawn");
        if (!strncmp(argv[i], "say:", 4) || !strncmp(argv[i], "cmd:", 4))
            ChatPlan.push_back(argv[i] + 4);
        if (!strncmp(argv[i], "wait:", 5))
            ChatPlan.push_back(std::string("\t") + (argv[i] + 5));
        if (!strcmp(argv[i], "walk"))
            fake_walk(true);
        if (!strcmp(argv[i], "stdin"))
        {
            directed = true;
            std::thread(read_orders).detach();
        }
        if (!strncmp(argv[i], "on:", 3))
            add_trigger(argv[i] + 3);
    }
    double connected_at = -1.0;
    bool report_done = false;
    while (seconds() < duration && !Quit)
    {
        if (connected_at < 0.0 && mcsamp::state() == mcsamp::State::Connected)
            connected_at = seconds();
        if (!report_done && connected_at >= 0.0 && seconds() - connected_at > 2.0)
        {
            report_done = true;
            crash_report_selftest();
        }
        if (seconds() < PausedUntil)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }
        mcsamp::process_ui();
        mcsamp::network_process();
        mcsamp::local_player_process();
        mcsamp::textdraws_process();
        mcsamp::objects_process();  // S12a: MoveObject
        mcsamp::object_edit_process();  // S13: editor objek + mod pilih objek
        mcsamp::pickups_process();      // S14a
        mcsamp::map_markers_process();  // S14b + S14c
        mcsamp::world_bounds_process();  // S15c
        debug_labels(mcsamp::labels_visible());  // S15b (telefon: pas 2D GTA)
        mcsamp::camera_follow();         // S16a (telefon: pintu #139, awal CCamera::Process)
        touch_frame();
        mcsamp::GizmoDraw gizmo;
        mcsamp::object_edit_draw(gizmo);  // susun atur pemegang (telefon: pas 2D GTA)
        bot(use_bot);
        bot_chat();
        run_triggers();
        if (!board_opened && mcsamp::state() == mcsamp::State::Connected)
        {
            board_opened = true;
            mc_ui_receive("sb_open", "[]");  // papan skor: minta RPC 155 + senarai pemain ke UI
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    mcsamp::network_close();

    int failed = 0;
    for (int i = 5; i < argc; i++)
    {
        if (!strcmp(argv[i], "bot") || !strcmp(argv[i], "bot_spawn") || !strcmp(argv[i], "walk") || !strcmp(argv[i], "stdin") ||
            !strncmp(argv[i], "say:", 4) || !strncmp(argv[i], "cmd:", 4) || !strncmp(argv[i], "wait:", 5) ||
            !strncmp(argv[i], "on:", 3) || !strncmp(argv[i], "cfg:", 4) || !strncmp(argv[i], "mic:", 4) ||
            !strncmp(argv[i], "micask:", 7) || !strcmp(argv[i], "phone"))
            continue;
        const bool ok = check(argv[i]);
        printf("CHECK %-24s %s\n", argv[i], ok ? "PASS" : "FAIL");
        failed += ok ? 0 : 1;
    }
    printf("%s: %d checks failed\n", argv[3], failed);
    fflush(stdout);
    if (directed)
        std::_Exit(failed ? 1 : 0);  // thread read_orders masih menunggu di stdin: exit() biasa menunggu dia selama-lamanya
    return failed ? 1 : 0;
}
