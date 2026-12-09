// C++, mc/samp/game_mobile/skrip.h, semua platform.
// ScriptCommand: jalankan satu opcode SCM GTA dari C++ lewat CRunningScript::ProcessOneCommand (source GTA, panggil
// ikut nama). Sama cara client SA-MP lama (scripting.cpp) tapi tanpa alamat libGTASA. Thread game sahaja.
#pragma once

#include <cstdint>

struct McSkrip
{
    uint16_t opcode;
    // Satu huruf setiap argumen: i = int32, f = float, v = pembolehubah (int32* atau float*, masuk + keluar),
    // s = teks (const char*, maks 255), z = penamat senarai argumen (opcode panjang ubah).
    const char *param;
    const char *nama;  // untuk log
};

// Opcode yang sudah dipakai (tambah ikut fasa; nombor = commands.h source GTA).
extern const McSkrip mc_skrip_get_char_coordinates;  // 00A0: char -> x y z

// Jalankan satu opcode (penunjuk, bukan rujukan: va_start). Pulang CmpFlag (keputusan opcode bersyarat); false juga bila parameter tak sah.
bool mc_samp_skrip(const McSkrip *arahan, ...);
