// C++, source/samp/core/nametags.h, semua platform (tiada kod GTA)
// S3 nametag pemain lain gaya B (SA-MP asal), pilihan user 13 Dis 2026 dari demo tools/demo/demo_nametag.html ?v=B:
// "Nama (id)" tebal (Liberation Sans Bold 9.5 px) warna pemain dengan garis hitam 1 px (6 arah); bawahnya bar 40 x 5 px
// berbingkai hitam: perisai (kelabu, kalau ada) atas nyawa (merah). Ukuran demo dalam px CSS skrin 390 px tinggi
// (iPhone 13 Pro landskap), didarab skala skrin sebenar. Fail ni susun atur sahaja: jambatan game (game_mobile/
// nametags_gta.cpp) lukis senarai segi empat + glyph, alat semak Linux (tools/nametag_check) lukis senarai yang sama.
#pragma once

#include "font.h"

#include <cstdint>
#include <vector>

namespace mcsamp
{
struct TagRect
{
    float x0, y0, x1, y1;  // piksel skrin, y ke bawah
    uint32_t rgba;
};

struct TagGlyph
{
    float x0, y0, x1, y1;  // piksel skrin (penuh, 1 texel = 1 piksel)
    float u0, v0, u1, v1;  // atlas Font
    uint32_t rgba;
};

struct TagDraw
{
    std::vector<TagRect> rects;    // dilukis dulu, ikut urutan
    std::vector<TagGlyph> glyphs;  // lepas tu, ikut urutan: garis hitam setiap baris, teks warna di atasnya
    void clear()
    {
        rects.clear();
        glyphs.clear();
    }
};

struct Nametag
{
    char text[48] = {};  // "Nama (id)"
    uint32_t rgba = 0xFFFFFFFF;
    float health = 100.0f;
    float armour = 0.0f;
    bool idle = false;  // S19a: berhenti hantar sync (jeda / AFK): ikon di kiri nama
};

// Pemain lain id dalam strim dan nametag dia patut ditunjuk (InitGame ShowNameTags + RPC 80): isi tag, pulang true.
// Jarak lukis + garis pandang (InitGame) disemak jambatan game. Ditakrif dalam remote_players.cpp (data pemain lain),
// supaya fail ni (susun atur + fon) boleh dicompile sendiri oleh alat semak.
bool nametag_of(uint16_t id, Nametag &tag);

// Skala px demo -> piksel skrin (tinggi skrin / 390).
float nametag_scale(float screen_height);

// Fon nametag, dimuat sekali dari bundle app, atlas ikut tinggi skrin. NULL kalau fon tiada (log sekali).
Font *nametag_font(float screen_height);

// Susun atur satu nametag. (ax, ay) = titik sauh skrin: tengah mendatar, atas kotak nama (atas kepala + jarak SA-MP).
void nametag_layout(const Font &font, float scale, float ax, float ay, const Nametag &tag, TagDraw &out);

// S4 gelembung chat (RPC 59) gaya SA-MP atas nametag, sama demo tools/demo/demo_chat.html (.bub): teks tebal 9.5 px
// bergaris hitam 6 arah, dibalut ikut perkataan dalam lebar 120 px, setiap baris di tengah, tinggi baris 11 px, bawah
// gelembung 3 px atas titik sauh nametag. Kod warna {RRGGBB} dalam teks. text cp1252 (ASCII dilukis; lain '?').
// Ditambah ke out (tak dikosongkan dulu).
void bubble_layout(const Font &font, float scale, float ax, float ay, const char *text, uint32_t rgba, TagDraw &out);

// S15b label 3D (RPC 36) gaya SA-MP PC dengan fon nametag: titik sauh (0, 0) = tengah atas teks, setiap baris ("\n") di
// tengah, tiada balutan, tinggi baris 11 px. Kod {RRGGBB} tukar warna aksara seterusnya dengan alfa penuh; garis hitam
// hanya bila alfa warna label FF. Pemanggil alihkan hasil ke titik skrin (piksel penuh).
void label_layout(const Font &font, float scale, const char *text, uint32_t rgba, TagDraw &out);
}  // namespace mcsamp
