// C++, tools/client_check/client_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// S19 ikon AFK, arahan client dan chatlog.txt: masa tepat sebelum pemain ditanda AFK, balasan setiap arahan, teks /dl +
// /ctd, isi fail log. Game + sambungan + jam palsu dari ujian fuzz.
//
//   g++ -std=gnu++17 -w -Imc/samp/include -Imc/samp/core -Imc/samp/vendor/raknet -Imc/samp/vendor/compat
//       -o client_check tools/client_check/client_check.cpp
//       <semua .o samp_test kecuali samp_test.o dan RakNetworkFactory.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#include "../fuzz_check/scenario.h"

#include "../../mc/samp/core/client_settings.h"
#include "../../mc/samp/core/debug_text.h"
#include "../../mc/samp/core/game.h"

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
          logged("UI chat_opts {\"ts\":1,\"fs\":0}") == 1 && logged("UI cmsg") == 0);
    chat_send("/fontsize 5");
    chat_send("/fontsize -3");
    check("/fontsize -3 to 5", logged("UI chat_opts {\"ts\":1,\"fs\":5}") == 1 && logged("UI chat_opts {\"ts\":1,\"fs\":-3}") == 1);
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
    check("a page that loads again gets the settings", logged("UI chat_opts {\"ts\":1,\"fs\":-3}") == 1);
    chat_send("/timestamp");
    chat_send("/fontsize 0");
    check("both back to normal", logged("UI chat_opts {\"ts\":0,\"fs\":0}") == 1);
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
    scenario_begin();
    idle_icon();
    commands();
    debug_labels();
    chat_log();
    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
