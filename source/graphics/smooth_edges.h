// C++, source/graphics/smooth_edges.h, PC. Dimasukkan oleh source/doors/mc_doors.h; pintu dalam RWMBR/SDK/rq/es2/RQES2Texture.cpp, thread lukisan.
#pragma once

#ifdef MC_PC_CONTROLS
// Gambar dalaman GTA (frame = framebuffer) dibuat, dipilih untuk dilukis (0 = tetingkap; panggil selepas GTA mengikatnya), dibuang.
// parent = gambar yang berkongsi kedalaman (bayang), atau 0; depth = renderbuffer kedalamannya
void mc_target_made(unsigned frame, unsigned parent, unsigned depth, int width, int height, bool alpha);
void mc_target_selected(unsigned frame);
void mc_target_gone(unsigned frame);
#else
static inline void mc_target_made(unsigned, unsigned, unsigned, int, int, bool) {}
static inline void mc_target_selected(unsigned) {}
static inline void mc_target_gone(unsigned) {}
#endif
