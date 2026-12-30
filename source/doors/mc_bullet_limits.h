// C++, source/doors/mc_bullet_limits.h, semua platform.
// Pintu data: had dunia peluru sniper CBulletInfo (peluru melepasi had x / y dibuang). GTA asal 3000 m = tepi peta;
// server SA-MP ada peta luar (pulau, arena jauh), SA-MP PC longgarkan had yang sama.
#pragma once

#undef BULLET_WORLD_LIMIT
#define BULLET_WORLD_LIMIT 20000.0f  // had koordinat SA-MP
