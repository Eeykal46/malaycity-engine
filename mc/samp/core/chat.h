// C++, mc/samp/core/chat.h, semua platform (tiada kod GTA)
// S4 chat. Masuk: RPC 93 ClientMessage, 101 Chat (pemain), 59 ChatBubble. Keluar: 101 chat, 50 arahan (ServerCommand),
// paket 201 /rcon. Arahan client tempatan macam PC 0.3.7 / client Android lama (netgame.cpp 29 Nov): /q /quit,
// /save /savepos, /rs, /interior, /headmove. Baris chat ke mcui (event "cmsg", log chat dilukis mcui bila gaya dipilih);
// gelembung chat disimpan untuk lukisan native atas nametag.
#pragma once

#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
void register_chat_rpcs(RakClientInterface *k);

// Putus / gmx: gelembung chat dibuang (log chat mcui kekal macam PC).
void chat_reset();

// Dari bar chat mcui (event chat_send, UTF-8): arahan tempatan, arahan server ('/'), atau chat.
void chat_send(const char *utf8);

// Baris chat dari client sendiri (contoh "Current Interior: 0"), teks cp1252.
void chat_local(uint32_t rgba, const char *text);

// /headmove (SA-MP PC): kepala pemain ikut arah kamera. Lalai hidup, togol sampai app ditutup.
bool head_move_enabled();

struct ChatBubble
{
    char text[145] = {};  // cp1252, had SA-MP 144
    uint32_t rgba = 0;
    float distance = 0.0f;
    uint32_t expire_ms = 0;  // masa tamat (jam monotonik ms)
};

// Gelembung chat aktif pemain lain id (belum tamat). false = tiada.
bool chat_bubble(uint16_t id, ChatBubble &out);
void chat_bubble_clear(uint16_t id);
}  // namespace mcsamp
