// C/C++, source/controls/pc_options.h, PC. Tetapan yang pemain pilih dalam launcher (Settings > Graphics dan Controls) dan GTA pakai.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

struct McPcOptions
{
    int mouse;             // kelajuan tetikus 1..100, skala GTA sendiri (lalai 40)
    int draw_distance;     // 0..100
    int picture;           // 0..100: gambar dunia bila seluruh skrin, "Resolution" dalam menu GTA (0 = lebar 640 piksel, 100 = penuh)
    int antialiasing;      // 0, 2, 4
    int fly_with_mouse, steer_with_mouse;
};

// Disediakan platform (platform/pc/launcher/pc_main.cpp)
const struct McPcOptions *mc_pc_options(void);
void mc_pc_options_changed(const struct McPcOptions *now);  // pemain menukarnya dalam menu GTA: simpan untuk launcher

#ifdef __cplusplus
}
#endif
