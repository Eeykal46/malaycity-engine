// C++, source/samp/core/labels.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC; tiada kod GTA)
// S15b label 3D: Create3DTextLabel / Update3DTextLabelText (RPC 36: u16 id 0-2047 (label pemain = 1024 + id), warna RGBA,
// vec3, float jarak lukis, u8 LOS, u16 pemain, u16 kenderaan (0xFFFF = tiada), teks mampat), Delete (58: u16 id). Teras
// simpan label, kira titik setiap frame (dunia, kepala pemain, kenderaan) dan pilih yang patut dilukis; susun atur teks
// = nametags.h label_layout; jambatan game_mobile/nametags_gta.cpp lukis dalam pintu 2D #2, bawah nametag.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class RakClientInterface;

namespace mcsamp
{
struct Label3d
{
    std::string text;           // cp1252 dengan kod {RRGGBB} dan \n
    uint32_t color = 0;         // RGBA; alfa bukan FF = tiada garis hitam (SA-MP PC)
    float pos[3] = {};          // dunia, atau offset bila dilekat
    float distance = 0.0f;      // jarak lukis dari kamera (m)
    bool los = false;           // tak nampak di belakang bangunan / objek
    uint16_t player = 0xFFFF, vehicle = 0xFFFF;
};

void register_label_rpcs(RakClientInterface *k);
void labels_reset();  // putus / gmx
size_t labels_count();

struct LabelSpot
{
    uint16_t id;  // 0xFFFF = teks bantuan /dl atau /ctd (debug_text.h)
    const Label3d *label;
    float distance;  // m dari kamera
    float x, y;      // piksel skrin: tengah atas teks
};
// Setiap frame masa melukis: label yang nampak sekarang, paling jauh dulu. Sah sampai panggilan / RPC seterusnya.
const std::vector<LabelSpot> &labels_visible();
}  // namespace mcsamp
