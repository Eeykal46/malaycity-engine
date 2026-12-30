// C/C++, platform/pc/include/mc_pc_random.h, Windows (PC). Dipaksa masuk (-include) ke setiap unit GTA, OS wrapper dan jambatan SA-MP.
// rand() Windows pulangkan 0 - 32767 sahaja. GTA mudah alih bahagi rand() dengan 2147483648 (CGeneral::GetRandomNumberInRange), jadi di
// Windows setiap nombor rawak jadi nilai paling rendah: peluru lari ke satu arah, warna dan masa rawak sentiasa sama. Di sini: 31 bit,
// macam Android dan iOS.
#pragma once

#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif
int mc_pc_rand(void);  // 0 - 2147483647 (platform/pc/cpp/mc_pc_system.c)
void mc_pc_srand(unsigned int seed);
#ifdef __cplusplus
}
#endif

#undef RAND_MAX
#define RAND_MAX 0x7fffffff
#define rand mc_pc_rand
#define srand mc_pc_srand
