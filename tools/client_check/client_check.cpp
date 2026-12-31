// C++, tools/client_check/client_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// S19 ikon AFK, arahan client dan chatlog.txt: masa tepat sebelum pemain ditanda AFK, balasan setiap arahan, teks /dl +
// /ctd, isi fail log. S20 sa-mp.cfg (baca, tulis, fail PC, fail rosak), had FPS (jadual frame), kekunci F4. Game + sambungan +
// jam palsu dari ujian fuzz.
//
//   g++ -std=gnu++17 -w -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat
//       -o client_check tools/client_check/client_check.cpp
//       <semua .o samp_test kecuali samp_test.o dan RakNetworkFactory.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#include "../fuzz_check/scenario.h"

#include "../../source/samp/core/client_settings.h"
#include "../../source/samp/core/config_file.h"
#include "../../source/samp/core/debug_text.h"
#include "../../source/samp/core/frame_limit.h"
#include "../../source/samp/core/game.h"

namespace
{
constexpr uint16_t Other = 1;  // Remote_A

void on_foot_sync(uint16_t id, float speed)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write(false);
    bs.Write(false);
    bs.Write((uint16_t)0);
    for (float v : {1960.0f, 1350.0f, 15.0f})
        bs.Write(v);
    bs.WriteNormQuat(1.0f, 0.0f, 0.0f, 0.0f);
    for (uint8_t v : {0xF0, 0, 0})  // nyawa 100, senjata, aksi
        bs.Write(v);
    bs.WriteVector(speed, 0.0f, 0.0f);
    bs.Write(false);
    bs.Write(false);
    packet(207, bs.GetData(), (size_t)bs.GetNumberOfBytesUsed());
}

void passenger_sync(uint16_t id, uint16_t vehicle)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write(vehicle);
    for (uint8_t v : {1, 0, 100, 0})  // kerusi, senjata, nyawa, perisai
        bs.Write(v);
    for (int i = 0; i < 3; i++)
        bs.Write((uint16_t)0);
    for (float v : {1960.0f, 1350.0f, 15.0f})
        bs.Write(v);
    packet(211, bs.GetData(), (size_t)bs.GetNumberOfBytesUsed());
}

bool icon(uint16_t id)
{
    mcsamp::Nametag tag;
    return mcsamp::nametag_of(id, tag) && tag.idle;
}

// diam tepat ms milisaat (paket terakhir baru dibaca), kemudian tengok ikon
bool icon_after(unsigned ms)
{
    frame(1);
    FakeNow += (int64_t)(ms - 1) * 1000000;
    frame(1);
    return icon(Other);
}

void spawned()
{
    start();
    frames(5);
    clear();
}

void idle_icon()
{
    printf("---- idle icon\n");
    spawned();
    bool ever = false;
    for (int i = 0; i < 125; i++)  // 5 s bersync biasa
    {
        on_foot_sync(Other, 0.0f);
        frame(40);
        ever = ever || icon(Other);
    }
    check("a player who sends sync has no icon", !ever && !mcsamp::remote_idle(Other));
    on_foot_sync(Other, 0.0f);
    check("standing still: no icon after 3.0 s", !icon_after(3000));
    on_foot_sync(Other, 0.0f);
    check("standing still: icon after 3.0 s and a little more", icon_after(3002));
    check("one log line", logged("Remote_A (id 1) is idle: no sync for 3.0 s") == 1);
    on_foot_sync(Other, 0.0f);
    frame(1);
    check("the next sync takes the icon away", !icon(Other) && logged("Remote_A (id 1) is not idle any more") == 1);
    on_foot_sync(Other, 0.1f);
    check("running: no icon after 1.5 s", !icon_after(1500));
    on_foot_sync(Other, 0.1f);
    check("running: icon after 1.5 s and a little more", icon_after(1502));

    vehicle_in(3, 1960.0f, 1350.0f, 15.0f);
    passenger_sync(Other, 3);
    check("passenger: no icon after 3.0 s", !icon_after(3000));
    passenger_sync(Other, 3);
    check("passenger: icon after 3.0 s and a little more", icon_after(3002));

    mcsamp::chat_send("/nametagstatus");
    check("/nametagstatus hides the icon, the name stays",
          !icon(Other) && mcsamp::remote_idle(Other) && logged("NameTag Player Status: OFF") == 2);  // log + mcui
    mcsamp::chat_send("/NAMETAGSTATUS");
    check("/nametagstatus again shows it", icon(Other) && logged("NameTag Player Status: ON") == 2);

    call(166, Other);
    frame(16);
    check("a dead player has no icon", !mcsamp::remote_idle(Other));
    remote_in(Other, 1960.0f, 1350.0f, 15.0f);
    check("streamed in while he is paused: icon 3 s later", !icon_after(2990) && (frames(2), icon(Other)));

    // jadual glyph + lukisan: ikon = dua segi empat atlas tambahan di kiri nama
    mcsamp::Font *font = mcsamp::nametag_font(1170.0f);
    mcsamp::Nametag tag;
    snprintf(tag.text, sizeof(tag.text), "Remote_A (1)");
    mcsamp::TagDraw plain, idle;
    mcsamp::nametag_layout(*font, 3.0f, 900.0f, 500.0f, tag, plain);
    tag.idle = true;
    mcsamp::nametag_layout(*font, 3.0f, 900.0f, 500.0f, tag, idle);
    bool left = idle.glyphs.size() == plain.glyphs.size() + 2 && idle.rects.size() == plain.rects.size();
    float name_left = 1e9f;
    for (const mcsamp::TagGlyph &g : plain.glyphs)
        name_left = std::min(name_left, g.x0);
    for (int i = 0; left && i < 2; i++)
        left = idle.glyphs[(size_t)i].x1 - idle.glyphs[(size_t)i].x0 == 54.0f && idle.glyphs[(size_t)i].x1 < name_left;
    check("the icon is 18 x 18 px, left of the name", left);
}

size_t server_commands()
{
    return sent(1050);
}

void commands()
{
    printf("---- client commands\n");
    using mcsamp::chat_send;
    spawned();
    chat_send("/timestamp");
    check("/timestamp: time stamps on, no chat line",
          logged("UI chat_opts {\"ts\":1,\"fs\":0,") == 1 && logged("UI cmsg") == 0);
    chat_send("/fontsize 5");
    chat_send("/fontsize -3");
    check("/fontsize -3 to 5", logged("UI chat_opts {\"ts\":1,\"fs\":5,") == 1 && logged("UI chat_opts {\"ts\":1,\"fs\":-3,") == 1);
    clear();
    chat_send("/fontsize");
    chat_send("/fontsize 6");
    chat_send("/fontsize -4");
    check("/fontsize without a usable number: help line, nothing changes",
          logged("UI cmsg {\"c\":\"BEBEBE\",\"t\":\"Valid fontsize: -3 to 5\"}") == 3 && logged("UI chat_opts") == 0 &&
              mcsamp::client_settings().font_size == -3);
    clear();
    mc_ui_receive("ready", "[]");
    frame(16);
    check("a page that loads again gets the settings", logged("UI chat_opts {\"ts\":1,\"fs\":-3,") == 1);
    chat_send("/timestamp");
    chat_send("/fontsize 0");
    check("both back to normal", logged("UI chat_opts {\"ts\":0,\"fs\":0,") == 1);
    chat_send("/audiomsg");
    const bool off = !mcsamp::client_settings().audio_messages;
    chat_send("/audiomsg");
    check("/audiomsg", off && mcsamp::client_settings().audio_messages && logged("\"t\":\"Audio messages: Off\"}") == 1 &&
                           logged("\"t\":\"Audio messages: On\"}") == 1);
    chat_send("/mem");
    check("/mem", logged("\"t\":\"Memory: 536870912\"}") == 1);
    clear();
    chat_send("/testdw");
    check("/testdw: 8 kill feed lines", logged("UI kill ") == 8);
    chat_send("/hudscalefix");
    check("/hudscalefix: accepted, no chat line", logged("/hudscalefix: nothing to change") == 1 && logged("UI cmsg") == 0);
    check("no client command reaches the server", server_commands() == 0);
    chat_send("/timestamps");
    chat_send("/dlx");
    check("other commands still go to the server", server_commands() == 2);
}

std::string labels()
{
    std::string all;
    for (const mcsamp::LabelSpot &s : mcsamp::labels_visible())
        all += s.label->text + ";";
    return all;
}

void debug_labels()
{
    printf("---- /dl and /ctd\n");
    spawned();
    vehicle_in(3, 1958.0f, 1353.0f, 15.8f);  // 10 m di depan
    vehicle_in(4, 1958.0f, 1373.0f, 15.8f);  // 30 m
    frame(16);
    check("no labels before /dl", labels().empty());
    mcsamp::chat_send("/dl");
    float me[3] = {};
    mcsamp::game::ped_position(me);
    const float dx = 1958.0f - me[0], dy = 1353.0f - me[1], dz = 15.8f - me[2];
    char want[320];
    snprintf(want, sizeof(want),
             "[id: 3, type: 411 subtype: 1 Health: 1000.0 preloaded: 0]\nDistance: %.2fm\nPassengerSeats: 3\n"
             "cPos: 1958.000,1353.000,15.800\nsPos: 1958.000,1353.000,15.800;",
             std::sqrt(dx * dx + dy * dy + dz * dz));
    check("/dl: the vehicle within 20 m, text of the PC client", labels() == want);
    uint8_t *used = const_cast<uint8_t *>(mcsamp::settings().vehicle_models);
    used[411 - 400] = 2;
    const bool top = labels().find("preloaded: 1") != std::string::npos;
    std::vector<uint8_t> saved(used, used + 212);
    for (int i = 100; i < 180; i++)
        used[i] = 3;  // 80 model lain lebih banyak dipakai
    const bool pushed_out = labels().find("preloaded: 0") != std::string::npos;
    memset(used, 0, 212);
    check("/dl: preloaded = the 80 models the server uses most", top && pushed_out);
    call(159, (uint16_t)3, 1960.0f, 1353.0f, 15.8f);
    frame(16);
    check("/dl: current position moves, the stream in position stays",
          labels().find("cPos: 1960.000,1353.000,15.800\nsPos: 1958.000,1353.000,15.800;") != std::string::npos);
    mcsamp::chat_send("/dl");
    check("/dl again removes them", labels().empty());

    mcsamp::chat_send("/ctd");
    frames(20);
    check("/ctd without EnablePlayerCameraTarget: nothing", labels().empty() && mcsamp::debug_lines().empty());
    object_in(7, 1337, 1958.0f, 1346.0f, 16.0f);
    RakNet::BitStream on;
    on.Write(true);
    rpc(170, on);
    frames(20);
    const std::string seen = labels();
    check("/ctd: the object the camera looks at", seen.find("CAMERA_TARGET_TYPE_OBJECT: ID(7);") != std::string::npos);
    const std::vector<mcsamp::DebugLine> &lines = mcsamp::debug_lines();
    check("/ctd: axis cross, 1 m to each side",
          lines.size() >= 3 && lines[0].from[0] == 1957.0f && lines[0].to[0] == 1959.0f && lines[2].to[2] == 17.0f);
    RakNet::BitStream off;
    off.Write(false);
    rpc(170, off);
    frames(20);
    check("/ctd: gone when the server switches the target off", labels().empty() && mcsamp::debug_lines().empty());
    mcsamp::chat_send("/ctd");
}

void line_from(uint16_t id, const char *text)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint8_t)strlen(text));
    bs.Write(text, (int)strlen(text));
    rpc(101, bs);
}

void client_message(uint32_t color, const char *text)
{
    RakNet::BitStream bs;
    bs.Write(color);
    bs.Write((uint32_t)strlen(text));
    bs.Write(text, (int)strlen(text));
    rpc(93, bs);
}

void chat_log()
{
    printf("---- chatlog.txt\n");
    spawned();
    line_from(Other, "hello \xE9t\xE9");
    client_message(0xFFFFFFFF, "{FF0000}[ADMIN]{FFFFFF} two\nlines");
    mcsamp::chat_send("/interior");
    FILE *f = fopen("/tmp/mc_fuzz_data/SAMP/chatlog.txt", "rb");
    std::string all;
    char buf[4096];
    for (size_t n; f && (n = fread(buf, 1, sizeof(buf), f)) > 0;)
        all.append(buf, n);
    if (f)
        fclose(f);
    check("the old file is replaced when the app starts", all.find("LINE OF AN OLDER RUN") == std::string::npos);
    std::vector<std::string> lines;
    for (size_t at = 0, end; (end = all.find("\r\n", at)) != std::string::npos; at = end + 2)
        lines.push_back(all.substr(at, end - at));
    const size_t n = lines.size();
    bool stamped = n >= 3;
    for (const std::string &l : lines)
        stamped = stamped && l.size() > 11 && l[0] == '[' && l[3] == ':' && l[6] == ':' && l[9] == ']' && l[10] == ' ';
    check("every line starts with [HH:MM:SS]", stamped);
    check("player chat: <name> text, UTF-8", n >= 3 && lines[n - 3].substr(11) == "<Remote_A> hello \xC3\xA9t\xC3\xA9");
    check("server line: colour codes stay, one line", n >= 3 && lines[n - 2].substr(11) == "{FF0000}[ADMIN]{FFFFFF} two lines");
    check("client line", n >= 3 && lines[n - 1].substr(11) == "Current Interior: 0");
    check("connection lines", all.find("] Connected to {B9C9BF}") != std::string::npos);
}

constexpr char CfgPath[] = "/tmp/mc_fuzz_data/SAMP/sa-mp.cfg";

std::string cfg_text()
{
    std::string all;
    char buf[4096];
    if (FILE *f = fopen(CfgPath, "rb"))
    {
        for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;)
            all.append(buf, n);
        fclose(f);
    }
    return all;
}

void cfg_write(const std::string &text)
{
    if (FILE *f = fopen(CfgPath, "wb"))
    {
        fwrite(text.data(), 1, text.size(), f);
        fclose(f);
    }
    mcsamp::client_settings_load();
}

void settings_file()
{
    printf("---- sa-mp.cfg\n");
    using mcsamp::chat_send;
    const mcsamp::ClientSettings &s = mcsamp::client_settings();
    remove(CfgPath);
    clear();
    mcsamp::client_settings_load();
    check("no file: created with the frame limit, phone defaults",
          cfg_text() == "fpslimit=60\r\n" && s.fps_limit == 60 && s.page_size == 9 && logged("sa-mp.cfg created") == 1);

    // fail dari PC: komen, bahagian, ruang, huruf besar, kunci yang telefon tak guna
    cfg_write("; my settings\r\n[samp]\r\n  PageSize = 15 \r\nfpslimit=48\r\nmulticore=1\r\naudioproxyoff=0\r\n"
              "fontface=\"Courier New\"\r\nfontweight=1\r\ntimestamp=1\r\nnonametagstatus=1\r\naudiomsgoff=1\r\ndisableheadmove=1\r\n"
              "fontsize=-2\r\nmyfloat=1.500000\r\nbroken line\r\n=5\r\ndirectmode=0");
    check("a file from a PC is read", s.page_size == 15 && s.fps_limit == 48 && s.timestamp && !s.nametag_status && !s.audio_messages &&
                                          !s.head_move && s.font_size == -2 && s.font_normal && s.font_face == "Courier New");
    clear();
    spawned();
    mc_ui_receive("ready", "[]");
    frame(16);
    check("the page gets the look of the chat", logged("UI chat_opts {\"ts\":1,\"fs\":-2,\"ps\":15,\"fw\":400,\"ff\":\"Courier New\"}") == 1);
    clear();
    chat_send("/fpslimit 30");
    check("a change writes the whole file again, unknown keys and their values stay",
          cfg_text() == "pagesize=15\r\nfpslimit=30\r\nmulticore=1\r\naudioproxyoff=0\r\nfontface=\"Courier New\"\r\nfontweight=1\r\n"
                        "timestamp=1\r\nnonametagstatus=1\r\naudiomsgoff=1\r\ndisableheadmove=1\r\nfontsize=-2\r\nmyfloat=1.500000\r\n"
                        "directmode=0\r\n" && logged("\"t\":\"-> Frame Limiter: 30\"}") == 1);
    chat_send("/headmove");
    chat_send("/nametagstatus");
    chat_send("/audiomsg");
    chat_send("/timestamp");
    chat_send("/fontsize 4");
    chat_send("/pagesize 20");
    mcsamp::client_settings_load();  // app dibuka semula
    check("every command is kept after the app closes", s.fps_limit == 30 && s.page_size == 20 && s.font_size == 4 && s.head_move &&
                                                            s.nametag_status && s.audio_messages && !s.timestamp);
    clear();
    for (const char *line : {"/fpslimit", "/fpslimit 19", "/fpslimit 121", "/fpslimit 4294967336", "/fpslimit abc"})
        chat_send(line);
    check("/fpslimit outside 20-120", logged("\"t\":\"-> Frame Limiter: valid amounts are 20-120\"}") == 5 && s.fps_limit == 30);
    for (const char *line : {"/pagesize", "/pagesize 4", "/pagesize 21"})
        chat_send(line);
    check("/pagesize outside 5-20", logged("\"t\":\"pagesize [5-20] (lines)\"}") == 3 && s.page_size == 20);

    cfg_write("fpslimit=900\r\npagesize=0\r\nfontsize=99\r\nfontface=\"a\";}body{x\"\r\ntimestamp=7\r\n");
    check("values outside the limits are not used", s.fps_limit == 60 && s.page_size == 9 && s.font_size == 0 && s.timestamp);
    check("a font name cannot leave its place in the page", s.font_face == "abodyx");
    check("voice chat: on, both volumes 100 %, until the player chooses otherwise", s.voice_chat && s.voices_volume == 100 && s.microphone_volume == 100);
    cfg_write("voicechat=0\r\nvoicevolume=101\r\nmicvolume=150\r\n");
    check("voice settings are read, a value outside its limits is not", !s.voice_chat && s.voices_volume == 100 && s.microphone_volume == 150);
    cfg_write(std::string(200000, 'x') + "\r\npagesize=12\r\n" + std::string("\0\0=\0\r\n", 6));
    check("a broken file does not matter", s.page_size == 9 && s.fps_limit == 60);
    check("launcher: the Voice tab", mc_samp_config_set(CfgPath, "voicechat", 0) == 1 && mc_samp_config_set(CfgPath, "voicevolume", 80) == 1 &&
                                         mc_samp_config_set(CfgPath, "micvolume", 200) == 1 && mc_samp_config_set(CfgPath, "micvolume", 201) == 0 &&
                                         mc_samp_config_get(CfgPath, "micvolume", 100) == 200 && mc_samp_config_get(CfgPath, "voicechat", 1) == 0);
    check("launcher: read and write by path", mc_samp_config_set(CfgPath, "fpslimit", 120) == 1 && mc_samp_config_get(CfgPath, "fpslimit", 5) == 120 &&
                                                  mc_samp_config_get(CfgPath, "nothing", 5) == 5 && mc_samp_config_get("/no/such/file", "fpslimit", 7) == 7 &&
                                                  mc_samp_config_set(CfgPath, "other", 1) == 0);
    remove(CfgPath);
    mcsamp::client_settings_load();
}

void frame_clock()
{
    printf("---- frame limit\n");
    // frame 12 +- 3 ms kerja, tidur terlebih 0 sampai 1.2 ms: kadar purata tepat, tiada frame lebih awal dari jadual
    for (const int limit : {30, 48, 60, 90, 120})
    {
        mcsamp::FrameClock clock;
        int64_t now = 5000000000ll, first = 0, last = 0, longest = 0;
        unsigned seed = 7;
        const int frames_count = limit * 20;
        for (int i = 0; i < frames_count; i++)
        {
            while (const int64_t left = clock.wait(now, limit))
                now += left + (int64_t)((seed = seed * 1103515245u + 12345u) >> 16) % 1200;
            if (i == 0)
                first = now;
            else
                longest = std::max(longest, now - last);
            last = now;
            now += 3000 + (int64_t)((seed = seed * 1103515245u + 12345u) >> 16) % 3000;
        }
        const double rate = (frames_count - 1) * 1e6 / (double)(last - first);
        char what[96];
        snprintf(what, sizeof(what), "limit %d: %.2f frames a second, longest frame %.1f ms", limit, rate, (double)longest / 1000.0);
        check(what, std::fabs(rate - limit) < limit * 0.002 && longest < 1000000 / limit + 1300);
    }
    mcsamp::FrameClock clock;
    check("the first frame starts at once", clock.wait(1000000, 60) == 0);
    check("a pause of 10 s is not caught up", clock.wait(11000000, 60) == 0 && clock.wait(11000000, 60) > 16000);
    check("a higher limit starts at once", clock.wait(11016667, 20) == 0 && clock.wait(11016700, 20) > 40000 && clock.wait(11016700, 120) == 0);
    int64_t slow = 20000000;
    int waits = 0;
    clock.wait(slow, 60);
    for (int i = 0; i < 100; i++)
        waits += clock.wait(slow += 20000, 60) != 0;  // telefon tak sampai 60: tiada tidur
    check("a phone that is too slow never waits", waits == 0);
}

void class_after_death()
{
    printf("---- /f4\n");
    spawned();
    mcsamp::chat_send("/f4");
    mcsamp::chat_send("/f4");
    check("once: one notice with the text of the PC client, no chat line, nothing to the server",
          logged("Returning to class selection after next death") == 1 && logged("UI cmsg") == 0 && server_commands() == 0);
    clear();
    call(14, 0.0f);  // SetPlayerHealth 0
    for (int i = 0; i < 1200 && !sent(1128); i++)
        frame(16);
    check("death: class selection (128) in place of the respawn (52)", sent(1053) >= 1 && sent(1128) == 1 && sent(1052) == 0);
    clear();
    mcsamp::chat_send("/f4");
    check("in the class selection it does nothing", logged("Returning to class selection") == 0);
    RakNet::BitStream info, yes;
    info.Write((uint8_t)1);
    spawn_info(info);
    rpc(128, info);
    frames(5);
    yes.Write((uint8_t)1);
    mc_ui_receive("sp_spawn", "[]");
    frames(5);
    rpc(129, yes);
    frames(200);
    clear();
    call(14, 0.0f);
    for (int i = 0; i < 1200 && !sent(1052) && !sent(1128); i++)
        frame(16);
    check("the death after that: respawn as usual", sent(1052) == 1 && sent(1128) == 0);
}
}  // namespace

int main()
{
    mkdir("/tmp/mc_fuzz_data", 0755);
    mkdir("/tmp/mc_fuzz_data/SAMP", 0755);
    if (FILE *f = fopen("/tmp/mc_fuzz_data/SAMP/chatlog.txt", "w"))
    {
        fputs("LINE OF AN OLDER RUN\r\n", f);
        fclose(f);
    }
    remove(CfgPath);
    scenario_begin();
    idle_icon();
    commands();
    debug_labels();
    chat_log();
    settings_file();
    frame_clock();
    class_after_death();
    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
