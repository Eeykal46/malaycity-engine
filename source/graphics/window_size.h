// C++, source/graphics/window_size.h, PC. Dimasukkan oleh source/doors/mc_doors.h; pintu dalam Code/Core/Main.cpp.
#pragma once

#ifdef MC_PC_CONTROLS
void mc_pc_follow_window(void);  // Idle dan FrontendIdle, baris pertama (thread game)
void mc_pc_fit_widget(const char *position, float *place);  // CTouchInterface::LoadFromFile: tempat satu widget, x y lebar tinggi atas 640 x 448
extern "C" int mc_pc_window_now(int *width, int *height);  // platform/pc/cpp/SDL_pc.cpp: saiz tetingkap sekarang; pulang 1 = seluruh skrin
#else
static inline void mc_pc_follow_window(void) {}
static inline void mc_pc_fit_widget(const char *, float *) {}
#endif
