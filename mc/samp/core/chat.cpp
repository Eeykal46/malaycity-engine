// C++, mc/samp/core/chat.cpp, semua platform (tiada kod GTA)
// S4 chat (chat.h). Format bitstream 0.3.7 = client Android lama (netrpc.cpp Chat / ClientMessage / ChatBubble,
// netgame.cpp SendChatMessage / SendChatCommand 22 Okt + 29 Nov) dan open.mp NetCode (SendClientMessage 93,
// PlayerChatMessage 101, PlayerCommandMessage 50, SetPlayerChatBubble 59). Teks rangkaian cp1252; UI UTF-8.
#include "chat.h"

#include "game.h"
#include "gta_text.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "samp_core.h"
#include "text.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace mcsamp
{
namespace
{
constexpr size_t MaxInput = 128;            // kotak chat PC; server SA-MP buang arahan / chat > 128 senyap
constexpr uint32_t LocalColor = 0xBEBEBEFF;  // mesej client sendiri (client lama addDebugMessage)
constexpr uint8_t IdRconCommand = 201;      // paket ID_RCON_COMMAND (PC R5 cmdRcon)

ChatBubble Bubbles[MaxPlayers];
bool HeadMove = true;  // /headmove

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

std::string rgb(uint32_t rgba)
{
    char b[8];
    snprintf(b, sizeof(b), "%06X", (unsigned)(rgba >> 8));
    return b;
}

// satu baris ke log chat mcui: {"n":nama,"nc":warna nama,"c":warna teks,"t":teks} (nama hanya untuk chat pemain)
void show(const char *nick, uint32_t nick_rgba, const char *text, uint32_t text_rgba)
{
    std::string j = "{";
    if (nick)
        j += "\"n\":" + json_cp1252(nick, 64) + ",\"nc\":\"" + rgb(nick_rgba) + "\",";
    j += "\"c\":\"" + rgb(text_rgba) + "\",\"t\":" + json_cp1252(text, 512) + "}";
    mc_ui_send("cmsg", j.c_str());
    if (nick)
        mc_samp_log("chat: %s: %s", utf8_cp1252(nick, 64).c_str(), utf8_cp1252(text, 512).c_str());
    else
        mc_samp_log("chat: [%s] %s", rgb(text_rgba).c_str(), utf8_cp1252(text, 512).c_str());
}

void rpc_client_message(RPCParameters *r)  // 93: u32 warna, u32 panjang + teks
{
    READ_RPC(r);
    uint32_t color = 0, length = 0;
    if (!bs.Read(color) || !bs.Read(length))
        return;
    if (length > 255)
        length = 255;  // client lama 22 Okt: open.mp boleh hantar lebih 144, dipotong (dulu dibuang)
    char text[256] = {};
    if (length && !bs.Read(text, length))
        return;
    text[length] = 0;
    show(nullptr, 0, chat_line_text(text).c_str(), color);
}

void rpc_chat(RPCParameters *r)  // 101: u16 id, u8 panjang + teks ("Nama: teks", nama warna pemain)
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t length = 0;
    if (!bs.Read(id) || !bs.Read(length))
        return;
    char text[256] = {};
    if (length && !bs.Read(text, length))
        return;
    text[length] = 0;
    if (state() != State::Connected || id >= MaxPlayers)
        return;
    const bool me = id == settings().my_id;
    show(me ? player_name() : player(id).name, player_color(id), chat_line_text(text).c_str(), 0xFFFFFFFF);
}

void rpc_chat_bubble(RPCParameters *r)  // 59: u16 id, u32 warna, f32 jarak, u32 tempoh ms, u8 panjang + teks
{
    READ_RPC(r);
    uint16_t id = 0;
    uint32_t color = 0, duration = 0;
    float distance = 0.0f;
    uint8_t length = 0;
    if (!bs.Read(id) || !bs.Read(color) || !bs.Read(distance) || !bs.Read(duration) || !bs.Read(length))
        return;
    if (id >= MaxPlayers || id == settings().my_id || length >= sizeof(Bubbles[0].text))
        return;  // client lama 19 Nov (R5 CChatBubble::Add): teks >= 145 diabaikan; gelembung sendiri tak dilukis
    ChatBubble &b = Bubbles[id];
    char text[sizeof(b.text)] = {};
    if (length && !bs.Read(text, length))
        return;
    text[length] = 0;
    if (!std::isfinite(distance) || distance < 0.0f)
        distance = 0.0f;
    memcpy(b.text, text, sizeof(b.text));
    b.rgba = color | 0xFF;  // SA-MP PC: sentiasa legap (warna skrip biasa ada alfa AA / 00)
    b.distance = distance;
    b.expire_ms = now_ms() + duration;
    mc_samp_log("SetPlayerChatBubble: %s (id %u) \"%s\" color %08X, %.0f m, %u ms",
                utf8_cp1252(player(id).name, 64).c_str(), (unsigned)id, utf8_cp1252(text).c_str(), (unsigned)color,
                distance, (unsigned)duration);
}

// "/nama" atau "/nama hujah" (huruf besar/kecil sama). args = hujah tanpa ruang depan.
bool command_is(const char *s, const char *name, const char **args)
{
    const size_t n = strlen(name);
    if (s[0] != '/' || strncasecmp(s + 1, name, n) != 0)
        return false;
    const char c = s[1 + n];
    if (c != '\0' && c != ' ')
        return false;
    const char *a = s + 1 + n;
    while (*a == ' ')
        ++a;
    if (args)
        *args = a;
    return true;
}

// /save, /rs (client lama MC_SavePos, format PC): savedpositions.txt (AddPlayerClass / AddStaticVehicle),
// rawpositions.txt / rawvehicles.txt dalam folder data SAMP/
void save_position(bool raw, const char *comment)
{
    game::Place p;
    if (!game::local_place(p))
    {
        chat_local(LocalColor, "Cannot save position: player actor is unavailable.");
        return;
    }
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
    {
        chat_local(LocalColor, "Cannot save position: invalid player state.");
        return;
    }
    float heading = std::isfinite(p.heading) ? p.heading : 0.0f;
    if (heading < 0.0f)
        heading += 360.0f;
    char cm[160];
    snprintf(cm, sizeof(cm), "%s", comment ? comment : "");
    for (char *c = cm; *c; ++c)
        if (*c == '\r' || *c == '\n')
            *c = ' ';
    const char *file = raw ? (p.vehicle ? "rawvehicles.txt" : "rawpositions.txt") : "savedpositions.txt";
    char relative[64], path[1024];
    snprintf(relative, sizeof(relative), "SAMP/%s", file);
    FILE *f = mc_samp_platform_data_path(relative, path, sizeof(path)) ? fopen(path, "a") : nullptr;
    if (!f)
    {
        char t[96];
        snprintf(t, sizeof(t), "I can't open the %s file for append.", file);
        chat_local(LocalColor, t);
        mc_samp_log("/%s: cannot open %s", raw ? "rs" : "save", relative);
        return;
    }
    int w;
    if (!raw && p.vehicle)
        w = fprintf(f, "AddStaticVehicle(%d,%.4f,%.4f,%.4f,%.4f,%d,%d); // %s\n", (int)p.model, p.x, p.y, p.z, heading,
                    (int)p.color1, (int)p.color2, cm);
    else if (!raw)
        w = fprintf(f, "AddPlayerClass(%d,%.4f,%.4f,%.4f,%.4f,0,0,0,0,0,0); // %s\n", (int)p.model, p.x, p.y, p.z,
                    heading, cm);
    else if (p.vehicle)
        w = fprintf(f, "%d,%.4f,%.4f,%.4f,%.4f,%d,%d ; %s\n", (int)p.model, p.x, p.y, p.z, heading, (int)p.color1,
                    (int)p.color2, cm);
    else
        w = fprintf(f, "%.4f,%.4f,%.4f,%.4f ; %s\n", p.x, p.y, p.z, heading, cm);
    const int closed = fclose(f);
    if (w < 0 || closed != 0)
    {
        chat_local(LocalColor, raw ? "Cannot write raw position file." : "Cannot write savedpositions.txt.");
        return;
    }
    chat_local(LocalColor, p.vehicle ? "-> InCar position saved" : "-> OnFoot position saved");
    mc_samp_log("/%s %s model %d pos %.2f %.2f %.2f heading %.1f -> %s", raw ? "rs" : "save",
                p.vehicle ? "vehicle" : "on foot", (int)p.model, p.x, p.y, p.z, heading, relative);
}

// arahan client tempatan (berfungsi walaupun belum bersambung, macam client lama)
bool local_command(const char *s)
{
    const char *a = nullptr;
    if (command_is(s, "q", &a) || command_is(s, "quit", &a))
    {
        mc_samp_log("/quit: leaving the server and closing the app");
        quit_server();
        mc_samp_platform_quit();
        return true;
    }
    if (command_is(s, "save", &a) || command_is(s, "savepos", &a))
    {
        save_position(false, a);
        return true;
    }
    if (command_is(s, "rs", &a))
    {
        save_position(true, a);
        return true;
    }
    if (command_is(s, "interior", &a))
    {
        char t[48];
        snprintf(t, sizeof(t), "Current Interior: %u", (unsigned)game::interior());
        chat_local(LocalColor, t);
        return true;
    }
    if (command_is(s, "headmove", &a))
    {
        HeadMove = !HeadMove;
        chat_local(LocalColor, HeadMove ? "-> Head movements enabled" : "-> Head movements disabled");
        return true;
    }
    return false;
}
}  // namespace

bool head_move_enabled()
{
    return HeadMove;
}

void register_chat_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ClientMessage, rpc_client_message);
    k->RegisterAsRemoteProcedureCall(&RPC_Chat, rpc_chat);
    k->RegisterAsRemoteProcedureCall(&RPC_ChatBubble, rpc_chat_bubble);
}

void chat_reset()
{
    for (ChatBubble &b : Bubbles)
        b = ChatBubble();
}

void chat_local(uint32_t rgba, const char *text)
{
    show(nullptr, 0, text, rgba);
}

void chat_send(const char *utf8)
{
    std::string t = cp1252_utf8(utf8, MaxInput);
    while (!t.empty() && t.back() == ' ')
        t.pop_back();
    size_t start = 0;
    while (start < t.size() && t[start] == ' ')
        ++start;
    t.erase(0, start);
    if (t.empty())
        return;
    if (t[0] == '/' && local_command(t.c_str()))
        return;
    if (state() != State::Connected)
    {
        mc_samp_log("chat not sent (not connected): %s", utf8_cp1252(t.c_str()).c_str());
        return;
    }
    RakNet::BitStream bs;
    if (t[0] == '/')
    {
        if (command_is(t.c_str(), "rcon", nullptr))
        {
            // /rcon macam PC: paket 201, u32 panjang + teks selepas "/rcon " (kandungan tak dilog: kata laluan)
            const char *args = t.size() > 6 ? t.c_str() + 6 : "";
            const uint32_t length = (uint32_t)strlen(args);
            bs.Write(IdRconCommand);
            bs.Write(length);
            if (length)
                bs.Write(args, length);
            if (client())
                client()->Send(&bs, HIGH_PRIORITY, RELIABLE, 0);
            mc_samp_log("/rcon sent (%u bytes)", (unsigned)length);
            return;
        }
        const int32_t length = (int32_t)t.size();
        bs.Write(length);
        bs.Write(t.c_str(), length);
        send_rpc(&RPC_ServerCommand, bs, RELIABLE);
        mc_samp_log("command sent: %s", utf8_cp1252(t.c_str()).c_str());
        return;
    }
    const uint8_t length = (uint8_t)t.size();
    bs.Write(length);
    bs.Write(t.c_str(), length);
    send_rpc(&RPC_Chat, bs, RELIABLE);
    mc_samp_log("chat sent: %s", utf8_cp1252(t.c_str()).c_str());
}

bool chat_bubble(uint16_t id, ChatBubble &out)
{
    if (id >= MaxPlayers || !Bubbles[id].text[0])
        return false;
    if ((int32_t)(Bubbles[id].expire_ms - now_ms()) <= 0)
    {
        Bubbles[id] = ChatBubble();
        return false;
    }
    out = Bubbles[id];
    return true;
}

void chat_bubble_clear(uint16_t id)
{
    if (id < MaxPlayers)
        Bubbles[id] = ChatBubble();
}
}  // namespace mcsamp
