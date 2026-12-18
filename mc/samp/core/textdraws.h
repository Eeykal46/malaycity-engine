// C++, mc/samp/core/textdraws.h, semua platform.
// S11b TextDraw: papar (RPC 134), sorok (135), tukar teks (105). Teras simpan textdraw + kira susun atur skrin (fungsi
// tulen, boleh diuji tanpa game); jambatan (game_mobile/textdraw_gta.cpp) lukis setiap frame dalam pintu 2D #2.
// Rujukan: open.mp NetCode textdraw.hpp (format paket), R5 net/textdrawpool.cpp + game/textdraw.cpp (lukis, 2304
// slot, teks 800), client Android lama samp/game/textdraw.cpp.
#pragma once

#include <cstdint>
#include <string>

class RakClientInterface;

namespace mcsamp
{
constexpr int GlobalTextDraws = 2048;  // id 0..2047 = TextDrawCreate
constexpr int PlayerTextDraws = 256;   // id 2048..2303 = CreatePlayerTextDraw (id + 2048, open.mp + SA-MP 0.3.7)
constexpr int MaxTextDraws = GlobalTextDraws + PlayerTextDraws;
constexpr int TextDrawTextMax = 800;   // R5 CTextDraw::SetText: teks 800 aksara atau lebih = kosong

struct TextDraw
{
    uint8_t flags = 0;  // bit0 kotak, bit1 kiri, bit2 kanan, bit3 tengah, bit4 proporsional (open.mp NetCode)
    float letter_w = 0.0f, letter_h = 0.0f;  // TextDrawLetterSize
    uint32_t letter_abgr = 0;  // warna (ABGR: bait memori R, G, B, A = CRGBA GTA)
    float text_w = 0.0f, text_h = 0.0f;  // TextDrawTextSize
    uint32_t box_abgr = 0;
    uint8_t shadow = 0, outline = 0;
    uint32_t background_abgr = 0;  // warna bayang / garis (CFont::SetDropColor), latar model fon 5
    uint8_t style = 0;             // fon 0-3 teks CFont, 4 sprite "txd:tekstur", 5 model (S11c)
    bool selectable = false;
    float x = 0.0f, y = 0.0f;  // skrin maya 640 x 448
    uint16_t model = 0;
    float rx = 0.0f, ry = 0.0f, rz = 0.0f, zoom = 1.0f;
    int16_t color1 = -1, color2 = -1;
    std::string text;  // fon 0-3: dibersihkan (gta_screen_text); fon 4 / 5: mentah

    bool box() const { return (flags & 1) != 0; }
    bool right() const { return (flags & 4) != 0; }
    bool centre() const { return (flags & 8) != 0; }
    bool proportional() const { return (flags & 16) != 0; }
};

// Susun atur R5 CTextDraw::Draw (asas skrin maya 640 x 448), piksel skrin sebenar.
struct TextDrawLayout
{
    float scale_x = 0.0f, scale_y = 0.0f;  // CFont: lebar w x 640 x huruf_w, tinggi h / 448 x huruf_h x 0.5
    float x = 0.0f, y = 0.0f;              // CFont::PrintString
    float wrap_x = 0.0f;                   // CFont::SetWrapx (TextDrawTextSize x, kiri / kotak kiri)
    float centre_size = 0.0f;              // CFont::SetCentreSize (TextDrawTextSize y, tengah)
    int orientation = 1;                   // CFont::SetOrientation: 0 tengah, 1 kiri, 2 kanan (R5: kanan > tengah > kiri)
    float left = 0.0f, top = 0.0f, right = 0.0f, bottom = 0.0f;  // sprite fon 4: (x, y) .. (x + size x, y + size y)
};
TextDrawLayout textdraw_layout(const TextDraw &t, float screen_w, float screen_h);

// Nama sprite fon 4 ikut R5 CTextDraw::LoadTexture: "txd:tekstur", kurang 64 aksara, tiada '\\' atau '/'.
bool textdraw_sprite_name(const std::string &text, std::string &txd, std::string &texture);

// Textdraw yang dipapar pada indeks (0..2303), NULL kalau tiada.
const TextDraw *textdraw(int index);
// R5 CTextDrawPool::Draw: tiada textdraw dilukis bila papan skor (senarai pemain) dibuka.
bool textdraws_hidden();

void register_textdraw_rpcs(RakClientInterface *k);
void textdraws_reset();  // putus sambungan / GameModeRestart: semua textdraw dibuang (R5 pool baru)
}  // namespace mcsamp
