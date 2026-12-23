// C++, mc/samp/core/chat.cpp, semua platform (tiada kod GTA)
// S4 chat (chat.h). Format bitstream 0.3.7 = client Android lama (netrpc.cpp Chat / ClientMessage / ChatBubble,
// netgame.cpp SendChatMessage / SendChatCommand 22 Okt + 29 Nov) dan open.mp NetCode (SendClientMessage 93,
// PlayerChatMessage 101, PlayerCommandMessage 50, SetPlayerChatBubble 59). Teks rangkaian cp1252; UI UTF-8.
#include "chat.h"

#include "chat_log.h"
#include "client_commands.h"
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
constexpr uint8_t IdRconCommand = 201;      // paket ID_RCON_COMMAND (PC R5 cmdRcon)

ChatBubble Bubbles[MaxPlayers];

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
    chat_log_line(nick, text);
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

}  // namespace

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
    if (t[0] == '/' && client_command(t.c_str()))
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
