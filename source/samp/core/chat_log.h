// C++, source/samp/core/chat_log.h, semua platform (tiada kod GTA)
// SAMP/chatlog.txt dalam folder data user (S19, macam SA-MP PC): semua baris chat sejak app dibuka, fail lama ditimpa.
// "[HH:MM:SS] <Nama> teks" untuk chat pemain, "[HH:MM:SS] teks" untuk baris lain; kod warna {RRGGBB} kekal macam PC.
// UTF-8 (PC: ANSI).
#pragma once

namespace mcsamp
{
void chat_log_line(const char *name, const char *text);  // cp1252; name NULL = bukan chat pemain
}
