// C++, source/doors/mc_alpha_limits.h, semua platform.
// Pintu data #70: had senarai lukis lut sinar CVisibilityPlugins. Disertakan oleh satu baris dalam
// Code/RwStuff/VisibilityPlugins.cpp selepas #define asal. Bila senarai penuh GTA terus tak lukis entiti tu (kaca,
// pagar, objek jauh yang memudar hilang), jadi server dengan banyak objek lut sinar nampak berlubang. Hanya saiz
// senarai berubah (satu CLink setiap entri).
#pragma once

#undef NUM_ALPHA_ENTITY_LIST_ENTRIES
#define NUM_ALPHA_ENTITY_LIST_ENTRIES 1000     // asal 200
#undef NUM_ALPHA_UNDERWATER_LIST_ENTRIES
#define NUM_ALPHA_UNDERWATER_LIST_ENTRIES 500  // asal 100
#undef NUM_ALPHA_DRAW_LAST_LIST_ENTRIES
#define NUM_ALPHA_DRAW_LAST_LIST_ENTRIES 300   // asal 50
#undef NUM_WEAPON_PEDS_LIST_ENTRIES
#define NUM_WEAPON_PEDS_LIST_ENTRIES 240       // asal 100 (pool ped SA-MP 240)
