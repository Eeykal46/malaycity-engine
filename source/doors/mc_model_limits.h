// C/C++, source/doors/mc_model_limits.h, semua platform.
// Pintu data: had stor model GTA. Disertakan oleh satu baris dalam Code/ModelInfo/ModelInfo.cpp
// (source/doors/Code/ModelInfo/ModelInfo.cpp.patch), SELEPAS ModelInfo.h dan sebelum stor statik dibina. Hanya saiz
// tatasusunan stor berubah; logik GTA sama. Aktif untuk SA-MP ON dan OFF (OFF guna slot sama banyak macam GTA asal).
//
// Sebab: data SA-MP melebihi had asal. CStore::GetNextItem tiada semakan had, jadi model selepas had ditulis luar
// tatasusunan dan Init() maya dipanggil atas memori kosong: crash SIGSEGV alamat 0x38 dalam
// CFileLoader::LoadPedObject (SAMP/peds.ide ~311 ped, had 278; log iPhone 9 Dis 2026 14:36). SAMP/SAMP.ide pula
// tambah ~1300 objek atomik atas had 14000. Client Android lama (MALAYCITY_FULL samp/game/Models/ModelInfo.cpp)
// buang had stor yang sama: ped, kenderaan, atomik, senjata, hier (clump), tobj, damage.
//
// Makro ni hanya dipakai dalam ModelInfo.cpp (stor `static`), jadi tukar di sini selamat. NUM_2DEFFECTS tak diubah:
// jenis stornya keluar lewat CModelInfo::Get2dEffectStore() dan mesti sama dalam semua fail.
// Kos memori arm64 lebih kurang 1.3 MB lagi (atomik 72 bait dan kenderaan 1712 bait setiap slot).
#pragma once

#undef NUM_ATOMIC_MODEL_INFOS
#define NUM_ATOMIC_MODEL_INFOS 20000         // asal 14000; sama dengan had ID model (NUM_MODEL_INFOS)
#undef NUM_DAMAGE_ATOMIC_MODEL_INFOS
#define NUM_DAMAGE_ATOMIC_MODEL_INFOS 300    // asal 70
#undef NUM_TIME_MODEL_INFOS
#define NUM_TIME_MODEL_INFOS 500             // asal 169
#undef NUM_WEAPON_MODEL_INFOS
#define NUM_WEAPON_MODEL_INFOS 300           // asal 51
#undef NUM_CLUMP_MODEL_INFOS
#define NUM_CLUMP_MODEL_INFOS 300            // asal 92
#undef NUM_VEHICLE_MODEL_INFOS
#define NUM_VEHICLE_MODEL_INFOS 600          // asal 212
#undef NUM_PED_MODEL_INFOS
#define NUM_PED_MODEL_INFOS 1000             // asal 278
