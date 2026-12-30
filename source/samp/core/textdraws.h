// C++, source/samp/core/textdraws.h, semua platform.
// S11b TextDraw: papar (RPC 134), sorok (135), tukar teks (105). Teras simpan textdraw + kira susun atur skrin (fungsi
// tulen, boleh diuji tanpa game); jambatan (game_mobile/textdraw_gta.cpp) lukis setiap frame dalam pintu 2D #2.
// S11c pilih + klik (RPC 83 dua arah): SelectTextDraw / CancelSelectTextDraw server, sentuhan mcui "td_touch" (lapisan
// telus #tds) uji kotak boleh pilih R5, klik = id textdraw, ESC panel kekunci = 65535 (batal).
// Rujukan: open.mp NetCode textdraw.hpp (format paket), R5 net/textdrawpool.cpp + game/textdraw.cpp (lukis, 2304
// slot, teks 800, kotak boleh pilih) + textdrawselection.cpp (hover, klik, batal), client Android lama
// samp/game/textdraw.cpp + net/textdrawpool.cpp (sentuhan).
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
void textdraws_reset();  // putus sambungan / GameModeRestart: semua textdraw dibuang (R5 pool baru), mod pilih mati

// ---- S11c pilih + klik TextDraw ----
constexpr uint16_t NoTextDraw = 0xFFFF;  // INVALID_TEXT_DRAW: klik ini = batal pilih (ESC / CancelSelectTextDraw)

// Kotak boleh pilih R5 CTextDraw::Draw (piksel skrin, int macam RECT Windows: kiri <= x < kanan, atas <= y < bawah).
// Fon 0-3: kiri = x, kanan = saiz teks x; tengah: lebar = saiz teks y, tinggi = saiz teks x; kanan: x - (saiz x - x)
// .. x; tinggi = saiz teks y; teks kosong = tiada kotak. Fon 4 / 5: (x, y) .. (x + saiz x, y + saiz y). Fon 6+ tiada.
struct TextDrawHitRect
{
    bool valid = false;
    int left = 0, top = 0, right = 0, bottom = 0;
};
TextDrawHitRect textdraw_hit_rect(const TextDraw &t, float screen_w, float screen_h);

bool textdraw_selecting();       // mod pilih hidup (SelectTextDraw)
bool textdraw_hovered(int index);  // jari atas textdraw ni (R5: semua yang mengandungi titik, klik = id terbesar)
uint32_t textdraw_hover_abgr();    // warna hover server (RGBA SelectTextDraw diterbalikkan jadi ABGR macam R5)

// mcui "td_touch" [fasa, x, y]: fasa 0 tekan, 1 gerak, 2 angkat (= klik textdraw di bawah jari), 3 batal; x, y
// pecahan skrin 0..1 (jari pertama sahaja).
void textdraws_ui_touch(const char *args);
void textdraws_leave_select();  // SelectObject / EditObject: mod pilih yang hidup ditutup, 65535 dihantar (SA-MP PC)
void textdraws_cancel();       // mcui "td_cancel": kekunci ESC panel kekunci = batal (65535), macam ESC PC
void textdraws_resend_ui();    // mcui "ready": hantar semula "tds" 1 / 0
void textdraws_process();      // setiap frame: kesan mod pilih dalam game (HUD + kawalan GTA disorok), gambar model S11d

// ---- S11d model preview fon 5 (R5 CTextDraw::Native0B30A0 + CModelPreview::RenderPed / RenderVehicle /
// RenderObject): model dilukis ke tekstur 256 x 256 (latar = warna latar textdraw), dilukis macam sprite fon 4.
enum class PreviewKind : uint8_t
{
    None,     // SA-MP tak lukis apa-apa
    Ped,      // model ped (skin): ped GTA berdiri, animasi berdiri
    Vehicle,  // 400-611: kenderaan GTA, warna 1 / 2 kalau kedua-duanya bukan -1
    Object,   // 321-373 (senjata) atau 615+: objek RW mentah
};
struct PreviewPlan
{
    PreviewKind kind = PreviewKind::None;
    int model = 0;            // model yang dilukis (pemetaan R5: gerabak 569 / 570 = lokomotif 537 / 538, 18631)
    const char *why = "";     // sebab tiada lukisan / pemetaan (log)
};
constexpr int PreviewQuestionMark = 18631;  // objek SA-MP "?" (R5: model objek tiada / model bermasalah)
// Fungsi tulen. ped_model = maklumat model GTA jenis ped; has_info = maklumat model wujud; question_mark = 18631
// wujud (objek SA-MP 0.3.7, S12).
PreviewPlan textdraw_preview_plan(int model, bool ped_model, bool has_info, bool question_mark);
const char *preview_kind_name(PreviewKind k);
}  // namespace mcsamp
