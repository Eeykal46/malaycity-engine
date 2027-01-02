// C/C++, source/malaycity/include/mc_malaycity.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Sistem MALAYCITY di atas client SA-MP: CEF, kemudian cinema, baju, ... Hidup hanya di server yang ada plugin malaycity (server/plugin).
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

enum McPlatform
{
    MC_PLATFORM_ANDROID = 1,
    MC_PLATFORM_IPHONE = 2,
    MC_PLATFORM_PC = 3
};

// Sekali, selepas mc_samp_setup dan sebelum server ditetapkan. Tak dipanggil = SA-MP asal sahaja. build = nombor build app (run CI).
void mc_malaycity_start(int platform, int build);

#ifdef __cplusplus
}
#endif
