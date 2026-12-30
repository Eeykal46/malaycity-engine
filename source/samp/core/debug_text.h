// C++, source/samp/core/debug_text.h, semua platform (tiada kod GTA)
// S19b teks bantuan untuk pembuat skrip, macam SA-MP PC 0.3.7:
//   /dl  = maklumat setiap kenderaan dalam 20 m (id, model, nyawa, tempat duduk, kedudukan sekarang + StreamIn)
//   /ctd = id benda yang dipandang kamera + silang paksi, selagi EnablePlayerCameraTarget (RPC 170) hidup
// Dilukis sebagai label 3D biasa (labels.cpp); togol kekal sampai app ditutup.
#pragma once

#include "labels.h"

#include <cstdint>
#include <vector>

namespace mcsamp
{
bool debug_vehicles_toggle();  // /dl; pulang keadaan baru
bool debug_targets_toggle();   // /ctd
// Label frame ni (kedudukan dunia). Sah sampai panggilan seterusnya.
const std::vector<Label3d> &debug_texts();

struct DebugLine
{
    float from[3], to[3];  // dunia
    uint32_t color;        // RGBA
};
const std::vector<DebugLine> &debug_lines();  // silang paksi /ctd, sepadan dengan debug_texts() terakhir
}  // namespace mcsamp
