// C++, source/samp/core/client_commands.h, semua platform (tiada kod GTA)
// Arahan client tempatan macam SA-MP PC 0.3.7: berfungsi walaupun belum bersambung, tak dihantar ke server.
//   S4:   /q /quit, /save /savepos [catatan], /rs [catatan], /interior; S14d: /headmove
//   S19b: /timestamp, /fontsize -3..5, /nametagstatus, /audiomsg, /mem, /dl, /ctd, /testdw, /hudscalefix
//   S20:  /pagesize 5..20, /fpslimit 20..120, /f4 (kekunci F4 PC: pilih kelas selepas mati); tetapan disimpan dalam sa-mp.cfg
//         (client_settings.cpp)
// /rcon = paket 201, dalam chat.cpp.
#pragma once

namespace mcsamp
{
// "/nama" atau "/nama hujah" (huruf besar / kecil sama). args = hujah tanpa ruang depan.
bool command_is(const char *line, const char *name, const char **args);
bool client_command(const char *line);  // cp1252, bermula "/"; false = bukan arahan client (hantar ke server)
}  // namespace mcsamp
