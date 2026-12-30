// C++, source/samp/core/material_text.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC; tiada kod GTA)
// S12e teks bahan objek (SetObjectMaterialText / SetPlayerObjectMaterialText: RPC 84 jenis 2 + bahan dalam
// CreateObject). Teras lukis teks jadi gambar RGBA saiz bahan SA-MP (stb_truetype); jambatan muat gambar jadi tekstur
// bahan (game_mobile/material_gta.cpp, ditukar masa objek dilukis dalam pintu #45 macam bahan S12d).
// Ikut client Android lama: game/materialtextgenerator.cpp (GetMaterialSize: saiz / 10 - 1 dalam jadual 14 saiz,
// latar dulu, jajar kiri = atas kiri, tengah = tengah-tengah, kanan = atas kanan), game/object.cpp ProcessMaterialText
// (saiz fon x 0.75, had 2 tekstur dijana sebingkai), gui/imguirenderer.cpp (kod warna {RRGGBB}, baris baru = turun satu
// saiz fon, tab = ke kanan satu saiz fon). Kod warna ketat macam R5 game/util.cpp GetColorFromEmbedCode ('{' + 6
// heks + '}'). Beza dengan client lama (yang lukis semua teks dengan satu fon UI tanpa tebal): fon ikut nama + tebal,
// dan setiap baris dijajar sendiri (DrawText D3DX PC: DT_CENTER / DT_RIGHT setiap baris).
// Fon: fail fon Windows dalam folder data SAMP/fonts/ dulu (nama fail macam C:\Windows\Fonts, huruf kecil: arial.ttf,
// arialbd.ttf atau arial_bold.ttf, webdings.ttf, gtaweap3.ttf ...: rupa sama macam PC), kalau tiada fon Liberation dalam app (ukuran sama:
// Sans = Arial, Serif = Times New Roman, Mono = Courier New). Fon simbol (Webdings, Wingdings) tanpa fail = latar
// sahaja (glyph tak dilukis).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mcsamp
{
constexpr int MaterialTextMaxChars = 2048;  // SA-MP SetObjectMaterialText (MAX 2048)

struct MaterialTextSpec
{
    uint8_t size = 90;  // OBJECT_MATERIAL_SIZE_* (10 = 32x32 ... 140 = 512x512), lalai 256x128
    std::string font = "Arial";
    uint8_t font_size = 24;
    bool bold = true;
    uint32_t font_argb = 0xFFFFFFFF;
    uint32_t back_argb = 0;  // 0 = telus
    uint8_t align = 0;       // OBJECT_MATERIAL_TEXT_ALIGN_LEFT 0, _CENTER 1, _RIGHT 2
    std::string text;        // cp1252, kod warna {RRGGBB}, '\n', '\t'
};

struct MaterialTextImage
{
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;  // bait R, G, B, A (alfa lurus, bukan pradarab); baris 0 = atas tekstur
    // untuk log
    std::string font_file;     // fail fon dipakai ("" = tiada glyph dilukis)
    bool symbol_missing = false;  // fon simbol tiada di telefon: latar sahaja
    float pixel_size = 0.0f;   // tinggi piksel fon (ascent - descent), = saiz fon x 0.75
    int lines = 0, glyphs = 0;
    int ink_x0 = 0, ink_y0 = 0, ink_x1 = -1, ink_y1 = -1;  // kotak piksel glyph (liputan > 0); x1 < x0 = tiada
};

// OBJECT_MATERIAL_SIZE_* -> piksel (client lama GetMaterialSize). Luar 10..149 diapit ke 32x32 / 512x512.
void material_text_pixels(int size, int &width, int &height);
bool material_text_size_valid(int size);  // 10..149 (client lama tak semak; luar julat = diapit + dilog)

// Kunci gambar (FNV-1a 64-bit semua medan, nama fon tanpa beza huruf besar / kecil): teks sama = tekstur dikongsi.
uint64_t material_text_key(const MaterialTextSpec &spec);

// Lukis. Pulang false kalau tiada fon langsung (fail fon app hilang); fon simbol tanpa fail = true, latar sahaja.
bool material_text_render(const MaterialTextSpec &spec, MaterialTextImage &out);

// "kiri atas" dsb. untuk log + semakan CI: kedudukan kotak glyph dalam gambar ("left|centre|right top|middle|bottom").
std::string material_text_placement(const MaterialTextImage &image);
}  // namespace mcsamp
