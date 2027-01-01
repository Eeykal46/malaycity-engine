// C++, source/samp/core/voice.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Voice chat (M4): client SampVoice. Server perlu plugin SampVoice 3.1 atau SampVoice Plus; server tanpa plugin tu tak terjejas.
// Protokol, kodek, jarak dan arah = SampVoice Plus tak diubah (source/samp/vendor/sampvoice, C API svplus_mobile.h); di sini cuma
// sambungan ke client kita: 16 bait di hujung ClientJoin, paket 222, kedudukan pemain, siapa sedang bercakap (pulau mcui). Suara datang
// lewat UDP sendiri (port server voice), bunyi lewat voice_sound.cpp. Kajian + pelan: docs/KAJIAN_VOICE.md.
// M4a: dengar pemain lain. M4b: mikrofon + butang TALK mcui (#tk). Thread game sahaja.
#pragma once

#include <cstddef>
#include <cstdint>

namespace RakNet
{
class BitStream;
}

namespace mcsamp
{
constexpr uint8_t VoicePacket = 222;  // paket RakNet kawalan SampVoice (server <-> client)

// Sebelum ClientJoin dihantar: tambah tanda SampVoice di hujungnya. address = IPv4 server (susunan rangkaian).
void voice_join(RakNet::BitStream &join, uint32_t address, uint16_t port);
void voice_disconnected();  // sambungan server tamat (apa sebab pun)
void voice_packet(const uint8_t *data, size_t size);  // paket 222 penuh, bait pertama = ID
void voice_process(uint32_t now);  // setiap frame, bersambung atau tidak
// Kekunci bercakap yang server daftar (SvAddKey, contoh 0x42 = B): down = sedang ditekan. Mikrofon hidup selama ada kekunci ditekan.
void voice_key(uint8_t key, bool down);
void voice_keyboard_key(uint8_t key, bool down);  // papan kekunci PC: yang server tak daftar diabaikan
// Jari pada butang TALK (talk_button.h): tekan kekunci B, atau kekunci pertama yang server daftar kalau B tiada. ago = berapa ms dulu jari itu
// bergerak: dalam telefon perlahan satu frame (mikrofon dibuka) lebih lama daripada satu ketikan, dan ketikan dua kali hilang
void voice_talk(bool down, uint32_t ago);
void voice_resend_ui();            // mcui baru sedia
}  // namespace mcsamp
