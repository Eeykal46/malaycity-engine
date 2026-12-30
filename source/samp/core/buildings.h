// C++, source/samp/core/buildings.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC; tiada kod GTA)
// S12f RemoveBuildingForPlayer (RPC 43: u32 model, -1 = semua model; vec3 kedudukan; float jejari; open.mp NetCode
// core.hpp RemoveBuildingForPlayer). Senarai macam client Android lama game/util.cpp RemoveBuilding (MALAYCITY 22 Okt):
// jejari NaN / negatif atau kedudukan bukan nombor = abai, entri sama (model + kedudukan + jejari) tak ditambah, had
// 1000 (wiki SA-MP: "limit of around 1000"). Kerja GTA lewat game::building_remove (game_mobile/building_gta.cpp):
// bangunan / dummy / objek peta dalam jejari tak dilukis + tiada perlanggaran (termasuk yang distream kemudian),
// occluder dalam 500 m dibuang (client lama UJI35). Kekal bila gmx (SA-MP PC tak pulihkan, server hantar semula masa
// OnPlayerConnect: entri sama diabai); putus sambungan = semua dipulihkan (app boleh masuk server lain tanpa ditutup).
#pragma once

#include <cstddef>

class RakClientInterface;

namespace mcsamp
{
void register_building_rpcs(RakClientInterface *k);
// gmx: true = senarai kekal (macam SA-MP PC). Putus / sambungan hilang: false = bangunan dipulihkan, senarai kosong.
void buildings_disconnected(bool game_mode_restart);
size_t buildings_removed();  // bilangan entri RemoveBuilding sekarang
}  // namespace mcsamp
