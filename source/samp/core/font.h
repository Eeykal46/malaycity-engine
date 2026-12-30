// C++, source/samp/core/font.h, semua platform (tiada kod GTA)
// Fon TrueType untuk teks yang SA-MP lukis sendiri (nametag S3; nanti 3D text / textdraw): stb_truetype
// (source/samp/vendor/stb) bina atlas alfa 8-bit cp1252 32..255 pada saiz piksel tepat skrin. Jambatan game muat atlas jadi
// tekstur dan lukis segi empat glyph; alat semak Linux (tools/nametag_check) lukis atlas yang sama tanpa GPU.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace mcsamp
{
struct Glyph
{
    bool present = false;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;  // kotak bitmap (piksel) dari pen: x ke kanan, y ke bawah dari garis dasar
    int ax = 0, ay = 0;                   // kedudukan dalam atlas (piksel, penjuru kiri atas)
    float advance = 0.0f;                 // piksel
};

class Font
{
public:
    // Fail TTF yang dibundle bersama app (mc_samp_platform_load_asset), contoh "mcui/f/LiberationSans-Bold.ttf".
    bool load(const char *asset_path);
    bool loaded() const { return !Data.empty(); }

    // Bentuk tambahan (ikon) dalam atlas yang sama, supaya teks + ikon satu tekstur sahaja: paint isi liputan 0..255
    struct Shape
    {
        int width, height;  // piksel
        void (*paint)(uint8_t *out, int stride, int width, int height);
    };
    // Bina atlas untuk saiz em em_px (macam font-size CSS). outline_px > 0: juga glyph garis luar (6 arah, tebal tu).
    // Tak buat apa-apa kalau saiz sama dah dibina (bentuk mesti sama untuk saiz yang sama).
    bool bake(float em_px, int outline_px = 0, const Shape *shapes = nullptr, int shape_count = 0);
    float size() const { return Size; }

    // Ukuran garis ikut hhea fon (macam Blink: ascent, descent, line gap dibundar ke piksel penuh).
    int ascent() const { return Ascent; }
    int descent() const { return Descent; }
    int line_gap() const { return LineGap; }
    int line_height() const { return Ascent + Descent + LineGap; }

    const Glyph &glyph(unsigned char c) const;
    // Garis luar glyph ni siap digabung dalam atlas: sama rupa macam glyph dilukis 6 kali beralih outline_px piksel
    // ({1,0} {-1,0} {0,1} {0,-1} {1,1} {-1,-1}), tapi satu segi empat sahaja (server besar: ribuan aksara label).
    const Glyph &outline(unsigned char c) const;
    const Glyph &shape(int i) const { return i >= 0 && i < (int)Shapes.size() ? Shapes[(size_t)i] : NoShape; }
    float kern(unsigned char a, unsigned char b) const;  // piksel (negatif = rapat)
    float measure(const char *text) const;               // lebar teks (advance + kern), piksel

    const uint8_t *atlas() const { return Atlas.data(); }
    int atlas_width() const { return AtlasW; }
    int atlas_height() const { return AtlasH; }
    unsigned generation() const { return Generation; }  // naik setiap kali atlas dibina semula

private:
    std::vector<uint8_t> Data;  // fail TTF (stb_truetype baca terus dari sini)
    std::vector<uint8_t> Info;  // stbtt_fontinfo (disimpan legap supaya header stb tak masuk ke semua fail)
    std::vector<uint8_t> Atlas;
    mutable std::vector<int16_t> Kerning;  // unit fon setiap pasangan aksara, dicari dalam TTF sekali sahaja
    Glyph Glyphs[224], Outlines[224];
    Glyph Missing, MissingOutline, NoShape;
    std::vector<Glyph> Shapes;
    int AtlasW = 0, AtlasH = 0;
    int Ascent = 0, Descent = 0, LineGap = 0;
    float Size = 0.0f, Scale = 0.0f;
    int OutlinePx = 0;
    unsigned Generation = 0;
};
}  // namespace mcsamp
