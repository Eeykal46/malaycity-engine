// C/C++, source/doors/mc_gravity.h, semua platform.
// Pintu data #25 + #26: graviti GTA. Disertakan oleh satu baris di hujung #include Code/Core/Physical.cpp dan
// Code/Core/World.cpp (source/doors/Code/Core/*.cpp.patch), SELEPAS Physical.h. GTA asal: `#define GRAVITY 0.008f`
// (pemalar dalam kod); di sini GRAVITY baca pembolehubah mc_door_gravity (lalai 0.008, jadi SA-MP OFF sama macam GTA
// asal). SA-MP ON: InitGame + SetPlayerGravity (RPC 146) tukar nilainya, macam SA-MP PC tulis global GRAVITY GTA
// PC (CPhysical::ApplyGravity dan lain-lain). Client Android lama tampal pemalar dalam libGTASA (v7a: 5 kolam literal,
// arm64: satu pemalar), di sini tanpa alamat.
//
// Makro GRAVITY hanya dipakai dalam Physical.cpp dan World.cpp (semak: grep "GRAVITY" src), jadi dua fail ni sahaja.
#pragma once

#ifdef __cplusplus
extern "C" float mc_door_gravity;
#else
extern float mc_door_gravity;
#endif

#undef GRAVITY
#define GRAVITY mc_door_gravity
