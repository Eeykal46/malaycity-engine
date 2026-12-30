// C++, source/doors/mc_renderer_limits.h, semua platform.
// Pintu data #69: senarai entiti nampak + LOD CRenderer. Disertakan oleh satu baris dalam Code/Core/Renderer.cpp selepas
// takrif tatasusunan asal. CRenderer::AddEntityToRenderList tulis ke senarai tanpa semak had (1000 entiti, 1000 LOD);
// peta server dengan ribuan objek lebih had tu dan memori selepas tatasusunan rosak (crash rawak). Client Android lama
// ganti kedua-dua senarai dengan yang lebih besar juga. Hanya saiz berubah; Renderer.cpp satu-satunya fail yang guna.
// Kos memori 320 KB.
#pragma once

static u_native McVisibleEntityPtrs[20000] __attribute__((aligned(64)));
static u_native McVisibleLodPtrs[20000] __attribute__((aligned(64)));
#define ms_aVisibleEntityPtrs McVisibleEntityPtrs
#define ms_aVisibleLodPtrs McVisibleLodPtrs
