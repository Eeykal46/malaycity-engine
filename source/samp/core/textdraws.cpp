// C++, source/samp/core/textdraws.cpp, semua platform.
// S11b TextDraw (lihat textdraws.h). Rujukan:
// - open.mp NetCode textdraw.hpp: PlayerShowTextDraw 134 = u16 id (pemain = id + 2048), u8 bendera (bit0 kotak, bit1
//   kiri, bit2 kanan, bit3 tengah, bit4 proporsional), vec2 saiz huruf, u32 warna ABGR, vec2 saiz teks, u32 kotak ABGR,
//   u8 bayang, u8 garis, u32 latar ABGR, u8 fon, u8 boleh pilih, vec2 kedudukan, u16 model, vec3 putaran, f32 zum,
//   i16 warna 1, i16 warna 2, dynstr16 teks; PlayerHideTextDraw 135 = u16 id; PlayerTextDrawSetString 105 = u16 id +
//   dynstr16 teks;
// - R5 (sumber dibina semula github dashr9230/sa-mp, baca sahaja) net/textdrawpool.cpp (2304 slot, papar id sama =
//   ganti, sorok = buang, papan skor dibuka = tiada lukisan), game/textdraw.cpp (CTextDraw::SetText teks >= 800 =
//   kosong, CTextDraw::Draw skala + kedudukan 640 x 448, LoadTexture "txd:tekstur");
// - client Android lama samp/net/scriptrpc.cpp ScrShowTextDraw / ScrHideTextDraw / ScrTextDrawSetString (id disemak,
//   panjang disemak) + game/textdraw.cpp SetText (ruang hujung dibuang, ~k~ jadi label, tilde ganjil dibaiki: sama
//   dengan gta_screen_text S11a).
// S11c pilih + klik (RPC 83):
// - open.mp NetCode PlayerBeginTextDrawSelect 83 server -> client = bit hidup + u32 warna RGBA; OnPlayerSelectTextDraw
//   83 client -> server = u16 id (65535 = batal: server panggil OnPlayerClickTextDraw INVALID_TEXT_DRAW; id >= 2048 =
//   textdraw pemain, OnPlayerClickPlayerTextDraw id - 2048);
// - R5 textdrawselection.cpp: Enable(warna) = warna RGBA diterbalikkan bait jadi ABGR, pilihan 65535; UpdateHovered =
//   SEMUA textdraw boleh pilih + ada kotak yang mengandungi kursor dapat warna hover, pilihan = id terbesar; butang
//   kiri dilepas = hantar pilihan kalau bukan 65535; ESC atau RPC 83 mati = Disable: hantar 65535 (walaupun mod pilih
//   memang mati: CancelSelectTextDraw sentiasa jadi OnPlayerClickTextDraw INVALID_TEXT_DRAW di server) + hover dibuang;
//   Process setiap frame = HUD GTA disorok. RPC 83 HIGH_PRIORITY RELIABLE_ORDERED saluran 0;
// - R5 game/textdraw.cpp kotak boleh pilih (textdraw_hit_rect); client lama onTouchEvent: tekan / gerak = hover, lepas
//   = klik. Pembetulan: client lama tak buang hover textdraw lain (hover basi), butang ESC dia hantar 65535 walaupun
//   mod pilih mati (OnPlayerClickTextDraw palsu): di sini ESC hanya masa mod pilih.
#include "textdraws.h"

#include "game.h"
#include "gta_text.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "object_edit.h"
#include "text.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace mcsamp
{
namespace
{
constexpr unsigned MaxLogs = 60;  // setiap jenis: server boleh tukar teks kerap (meter laju, jam, wang)

std::array<TextDraw, MaxTextDraws> Pool;
std::array<bool, MaxTextDraws> Shown{};
unsigned ShowLogs, HideLogs, TextLogs;

// S11c mod pilih
bool Selecting;
uint32_t HoverAbgr;
std::array<bool, MaxTextDraws> Hovered{};
bool AnyHovered;
int TouchTop = -1;  // textdraw atas (id terbesar) di bawah jari sekarang, -1 = tiada (log gerak bila bertukar)
bool EditorTouch;   // S13: sentuhan ni diserahkan kepada editor objek (tiada textdraw di bawah jari)
bool BoxesOld;      // senarai kotak mcui (send_boxes) perlu dikira semula
std::string SentBoxes;
unsigned SelectLogs, TouchLogs;

bool log_ok(unsigned &count, const char *what)
{
    if (count < MaxLogs)
    {
        count++;
        return true;
    }
    if (count == MaxLogs)
    {
        count++;
        mc_samp_log("%s: more than %u messages this session, not logged any more", what, MaxLogs);
    }
    return false;
}

uint32_t rgba(uint32_t abgr)  // log: 0xRRGGBBAA macam PAWN
{
    return ((abgr & 0xFFu) << 24) | (((abgr >> 8) & 0xFFu) << 16) | (((abgr >> 16) & 0xFFu) << 8) | (abgr >> 24);
}

void name_of(uint16_t index, char *out, size_t size)
{
    if (index < GlobalTextDraws)
        snprintf(out, size, "global textdraw %u", (unsigned)index);
    else
        snprintf(out, size, "player textdraw %u (id %u)", (unsigned)(index - GlobalTextDraws), (unsigned)index);
}

// teks dynstr16 (u16 panjang + bait); R5: 800 aksara atau lebih = teks kosong
bool read_text(RakNet::BitStream &bs, std::string &out, unsigned &length)
{
    uint16_t n = 0;
    if (!bs.Read(n))
        return false;
    length = n;
    std::vector<char> raw(n + 1u, 0);
    if (n && !bs.Read(raw.data(), n))
        return false;
    out = n < TextDrawTextMax ? std::string(raw.data(), n) : std::string();
    return true;
}

// teks yang dilukis: fon 0-3 dibersihkan macam GameText S11a (client lama), fon 4 / 5 mentah (nama sprite / tiada)
std::string shown_text(const TextDraw &t, const std::string &raw)
{
    if (t.style <= 3)
        return gta_screen_text(raw.c_str(), TextDrawTextMax - 1);
    return raw.substr(0, TextDrawTextMax - 1);
}

void rpc_show(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0;
    TextDraw t;
    uint8_t selectable = 0;
    std::string raw;
    unsigned length = 0;
    const bool ok = bs.Read(id) && bs.Read(t.flags) && bs.Read(t.letter_w) && bs.Read(t.letter_h) &&
                    bs.Read(t.letter_abgr) && bs.Read(t.text_w) && bs.Read(t.text_h) && bs.Read(t.box_abgr) &&
                    bs.Read(t.shadow) && bs.Read(t.outline) && bs.Read(t.background_abgr) && bs.Read(t.style) &&
                    bs.Read(selectable) && bs.Read(t.x) && bs.Read(t.y) && bs.Read(t.model) && bs.Read(t.rx) &&
                    bs.Read(t.ry) && bs.Read(t.rz) && bs.Read(t.zoom) && bs.Read(t.color1) && bs.Read(t.color2) &&
                    read_text(bs, raw, length);
    if (!ok)
    {
        if (log_ok(ShowLogs, "TextDraw show"))
            mc_samp_log("TextDraw show ignored: packet too short (%u bits)", (unsigned)r->numberOfBitsOfData);
        return;
    }
    if (id >= MaxTextDraws)
    {
        if (log_ok(ShowLogs, "TextDraw show"))
            mc_samp_log("TextDraw show ignored: id %u (textdraws are 0-%d)", (unsigned)id, MaxTextDraws - 1);
        return;
    }
    t.selectable = selectable != 0;
    t.text = shown_text(t, raw);
    Pool[id] = t;
    Shown[id] = true;
    BoxesOld = true;
    Hovered[id] = false;  // R5: papar semula = CTextDraw baru (hover dikira semula bila jari bergerak)
    game::textdraw_changed(id);
    if (!log_ok(ShowLogs, "TextDraw show"))
        return;
    char name[48];
    name_of(id, name, sizeof(name));
    char extra[200] = "";
    if (length >= (unsigned)TextDrawTextMax)
        snprintf(extra, sizeof(extra), " (text %u chars: %d or more, shown empty like SA-MP)", length, TextDrawTextMax);
    else if (t.style <= 3 && t.text != raw)
        snprintf(extra, sizeof(extra), " (cleaned like the old client)");
    else if (t.style == 4)
    {
        std::string txd, texture;
        if (textdraw_sprite_name(t.text, txd, texture))
            snprintf(extra, sizeof(extra), ", sprite txd \"%s\" texture \"%s\"", txd.c_str(), texture.c_str());
        else
            snprintf(extra, sizeof(extra), " (sprite name not valid: SA-MP needs txd:texture, under 64 chars, no "
                                           "slashes)");
    }
    else if (t.style == 5)
        snprintf(extra, sizeof(extra), ", model %d preview: rotation (%.1f, %.1f, %.1f), zoom %.2f, vehicle colours %d / %d",
                 (int)(int16_t)t.model, t.rx, t.ry, t.rz, t.zoom, (int)t.color1, (int)t.color2);
    else if (t.style > 5)
        snprintf(extra, sizeof(extra), " (font %u: SA-MP draws fonts 0-5 only)", (unsigned)t.style);
    mc_samp_log("TextDraw show: %s, font %u at (%.1f, %.1f), letter %.3f x %.3f, text size %.1f x %.1f, align %s, box %s "
                "(%08X), shadow %u, outline %u, proportional %d, selectable %d, color %08X, background %08X, text "
                "\"%s\"%s",
                name, (unsigned)t.style, t.x, t.y, t.letter_w, t.letter_h, t.text_w, t.text_h,
                t.right() ? "right" : t.centre() ? "centre" : "left", t.box() ? "on" : "off", rgba(t.box_abgr),
                (unsigned)t.shadow, (unsigned)t.outline, t.proportional() ? 1 : 0, t.selectable ? 1 : 0,
                rgba(t.letter_abgr), rgba(t.background_abgr), utf8_cp1252(t.text.c_str(), 255).c_str(), extra);
}

void rpc_hide(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    bs.Read(id);
    if (id >= MaxTextDraws)
    {
        if (log_ok(HideLogs, "TextDraw hide"))
            mc_samp_log("TextDraw hide ignored: id %u (textdraws are 0-%d)", (unsigned)id, MaxTextDraws - 1);
        return;
    }
    const bool was = Shown[id];
    Shown[id] = false;
    BoxesOld = true;
    Pool[id] = TextDraw();
    Hovered[id] = false;
    if (was)
        game::textdraw_changed(id);
    if (log_ok(HideLogs, "TextDraw hide"))
    {
        char name[48];
        name_of(id, name, sizeof(name));
        mc_samp_log("TextDraw hide: %s%s", name, was ? "" : " (was not shown)");
    }
}

void rpc_set_string(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    std::string raw;
    unsigned length = 0;
    if (!bs.Read(id) || !read_text(bs, raw, length))
    {
        if (log_ok(TextLogs, "TextDraw set string"))
            mc_samp_log("TextDraw set string ignored: packet too short");
        return;
    }
    char name[48];
    name_of(id < MaxTextDraws ? id : 0, name, sizeof(name));
    if (id >= MaxTextDraws || !Shown[id])
    {
        // R5 / client lama: hanya textdraw yang wujud (dipapar) ditukar
        if (log_ok(TextLogs, "TextDraw set string"))
            mc_samp_log("TextDraw set string ignored: id %u is not shown", (unsigned)id);
        return;
    }
    TextDraw &t = Pool[id];
    t.text = shown_text(t, raw);
    BoxesOld = BoxesOld || t.selectable;
    // R5 CTextDraw::SetText: hanya fon 4 muat semula tekstur; fon 5 kekal gambar model yang sama (teks tak dilukis)
    if (t.style != 5)
        game::textdraw_changed(id);
    if (log_ok(TextLogs, "TextDraw set string"))
        mc_samp_log("TextDraw set string: %s: \"%s\"%s", name, utf8_cp1252(t.text.c_str(), 255).c_str(),
                    length >= (unsigned)TextDrawTextMax ? " (800 chars or more: empty like SA-MP)"
                    : (t.style <= 3 && t.text != raw) ? " (cleaned like the old client)"
                                                      : "");
}

// ---- S11c pilih + klik

void clear_hover()
{
    if (AnyHovered)
        Hovered.fill(false);
    AnyHovered = false;
    TouchTop = -1;
}

// R5 UpdateHovered pada titik (px, py) piksel skrin: semua textdraw boleh pilih yang mengandungi titik dapat warna hover,
// pulang id terbesar (yang diklik), -1 kalau tiada.
int hover_at(int px, int py)
{
    float sw = 0.0f, sh = 0.0f;
    game::screen_size(sw, sh);
    clear_hover();
    int top = -1;
    for (int i = 0; i < MaxTextDraws; ++i)
    {
        if (!Shown[(size_t)i] || !Pool[(size_t)i].selectable)
            continue;
        const TextDrawHitRect r = textdraw_hit_rect(Pool[(size_t)i], sw, sh);
        if (!r.valid || px < r.left || px >= r.right || py < r.top || py >= r.bottom)
            continue;
        Hovered[(size_t)i] = true;
        AnyHovered = true;
        top = i;
    }
    TouchTop = top;
    return top;
}

// mcui "td_boxes": tempat setiap textdraw boleh pilih, [[kiri, atas, kanan, bawah], ...] pecahan skrin. Di telefon baris chat pun tempat mengetik
// (buka bar chat), dan butang server di belakangnya mesti menang
void send_boxes()
{
    static float width, height;
    float sw = 0.0f, sh = 0.0f;
    game::screen_size(sw, sh);
    if ((!BoxesOld && sw == width && sh == height) || sw < 1.0f || sh < 1.0f)
        return;
    BoxesOld = false;
    width = sw;
    height = sh;
    std::string json = "[";
    for (int i = 0; i < MaxTextDraws; ++i)
    {
        if (!Shown[(size_t)i] || !Pool[(size_t)i].selectable)
            continue;
        const TextDrawHitRect r = textdraw_hit_rect(Pool[(size_t)i], sw, sh);
        if (!r.valid || r.right <= r.left || r.bottom <= r.top)
            continue;
        char one[96];
        snprintf(one, sizeof(one), "%s[%.4f,%.4f,%.4f,%.4f]", json.size() > 1 ? "," : "", (float)r.left / sw, (float)r.top / sh,
                 (float)r.right / sw, (float)r.bottom / sh);
        json += one;
    }
    json += ']';
    if (json == SentBoxes)
        return;
    SentBoxes = json;
    mc_ui_send("td_boxes", json.c_str());
}

// RPC 83 client -> server: u16 id (65535 = batal), macam R5 SendNotification
bool send_click(uint16_t id)
{
    RakNet::BitStream bs;
    bs.Write(id);
    return send_rpc(&RPC_ClickTextDraw, bs, RELIABLE_ORDERED);
}

const char *callback_of(uint16_t id)
{
    if (id == NoTextDraw)
        return "server OnPlayerClickTextDraw with INVALID_TEXT_DRAW";
    return id < GlobalTextDraws ? "server OnPlayerClickTextDraw" : "server OnPlayerClickPlayerTextDraw";
}

// mod pilih mati di client (mcui + kesan game); 65535 dihantar oleh pemanggil kalau perlu
void stop_select()
{
    const bool was = Selecting;
    Selecting = false;
    clear_hover();
    if (EditorTouch)
        object_edit_touch(EditFingers - 1, false, 0.0f, 0.0f);  // lapisan #tds hilang: tiada fasa angkat lagi
    EditorTouch = false;
    if (was)
        mc_ui_send("tds", "0");
}

void rpc_select(RPCParameters *r)  // 83 PlayerBeginTextDrawSelect (SelectTextDraw / CancelSelectTextDraw)
{
    READ_RPC(r);
    bool enable = false;
    uint32_t rgba = 0;
    if (!bs.Read(enable) || !bs.Read(rgba))
    {
        if (log_ok(SelectLogs, "TextDraw select"))
            mc_samp_log("TextDraw select ignored: packet too short (%u bits)", (unsigned)r->numberOfBitsOfData);
        return;
    }
    object_edit_leave();  // R5: mod pilih objek + editor objek ditutup dulu (hidup atau mati)
    if (enable)
    {
        const bool was = Selecting;
        Selecting = true;
        // R5 Enable: ((c & 0xff) << 24) | ((c & 0xff00) << 8) | ((c & 0xff0000) >> 8) | (c >> 24)
        HoverAbgr = ((rgba & 0xFFu) << 24) | ((rgba & 0xFF00u) << 8) | ((rgba & 0xFF0000u) >> 8) | (rgba >> 24);
        clear_hover();
        if (!was)
            mc_ui_send("tds", "1");
        if (log_ok(SelectLogs, "TextDraw select"))
            mc_samp_log("TextDraw select: on (server SelectTextDraw), hover colour %08X%s: tap a selectable textdraw, ESC "
                        "in the key panel cancels",
                        rgba, was ? " (was already on: colour changed)" : "");
        return;
    }
    // R5 Disable: 65535 sentiasa dihantar (CancelSelectTextDraw = OnPlayerClickTextDraw INVALID_TEXT_DRAW di server)
    const bool was = Selecting;
    stop_select();
    const bool sent = send_click(NoTextDraw);
    if (log_ok(SelectLogs, "TextDraw select"))
        mc_samp_log("TextDraw select: off (server CancelSelectTextDraw)%s: cancel 65535 %s like SA-MP (RPC 83, %s)",
                    was ? "" : " while select mode was off", sent ? "sent" : "NOT sent", callback_of(NoTextDraw));
}

// "[fasa, x, y]" mcui
bool parse_touch(const char *args, int &phase, float &x, float &y)
{
    const char *s = args ? strchr(args, '[') : nullptr;
    if (!s)
        return false;
    char *end = nullptr;
    phase = (int)strtol(s + 1, &end, 10);
    if (!end || *end != ',')
        return false;
    x = strtof(end + 1, &end);
    if (!end || *end != ',')
        return false;
    y = strtof(end + 1, &end);
    return end && (*end == ']' || *end == ' ');
}
}  // namespace

TextDrawLayout textdraw_layout(const TextDraw &t, float screen_w, float screen_h)
{
    // R5 CTextDraw::Draw: hudX = 1 / 640, hudY = 1 / 448 (pemalar GTA 0x859520 / 0x859524)
    const float hud_x = 1.0f / 640.0f, hud_y = 1.0f / 448.0f;
    TextDrawLayout l;
    l.scale_y = screen_h * t.letter_h * hud_y * 0.5f;
    l.scale_x = screen_w * t.letter_w * hud_x;
    l.wrap_x = screen_w * t.text_w * hud_x;
    l.centre_size = screen_w * t.text_h * hud_x;  // R5 guna lebar skrin untuk kedua-dua saiz teks
    l.orientation = t.right() ? 2 : t.centre() ? 0 : 1;
    l.y = screen_h - (448.0f - t.y) * (screen_h * hud_y);
    l.x = screen_w - (640.0f - t.x) * (screen_w * hud_x);
    l.left = t.x * (screen_w * hud_x);
    l.top = t.y * (screen_h * hud_y);
    l.right = (t.x + t.text_w) * (screen_w * hud_x);
    l.bottom = (t.y + t.text_h) * (screen_h * hud_y);
    return l;
}

bool textdraw_sprite_name(const std::string &text, std::string &txd, std::string &texture)
{
    const size_t colon = text.find(':');
    if (colon == std::string::npos || text.size() >= 64 || text.find('\\') != std::string::npos ||
        text.find('/') != std::string::npos)
        return false;
    txd = text.substr(0, colon);
    texture = text.substr(colon + 1);
    return !txd.empty() && !texture.empty();
}

const TextDraw *textdraw(int index)
{
    if (index < 0 || index >= MaxTextDraws || !Shown[(size_t)index])
        return nullptr;
    return &Pool[(size_t)index];
}

bool textdraws_hidden()
{
    return scoreboard_open();
}

void register_textdraw_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrShowTextDraw, rpc_show);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrHideTextDraw, rpc_hide);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrTextDrawSetString, rpc_set_string);
    k->RegisterAsRemoteProcedureCall(&RPC_ClickTextDraw, rpc_select);  // 83 server -> client: SelectTextDraw (S11c)
}

void textdraws_reset()
{
    if (Selecting)
    {
        // R5 tak matikan mod pilih bila putus / gmx (kursor kekal sampai ESC); di sini dimatikan supaya HUD + kawalan
        // GTA pulih terus. Tiada 65535: sambungan / skrip lama sudah tiada.
        stop_select();
        mc_samp_log("TextDraw select: off (disconnected or server restarting), nothing sent");
    }
    unsigned count = 0;
    for (int i = 0; i < MaxTextDraws; ++i)
    {
        if (!Shown[(size_t)i])
            continue;
        Shown[(size_t)i] = false;
        BoxesOld = true;
        Pool[(size_t)i] = TextDraw();
        game::textdraw_changed((uint16_t)i);
        count++;
    }
    if (count)
        mc_samp_log("TextDraw: %u removed (disconnected or server restarting)", count);
    ShowLogs = HideLogs = TextLogs = SelectLogs = TouchLogs = 0;
}

// ---- S11c

// Piksel int macam PC. Koordinat mengarut dari server (NaN, 1e30) = tepi jauh, bukan tingkah laku tak tentu.
static int pixel(float v)
{
    return v > -1.0e6f ? v < 1.0e6f ? (int)v : 1000000 : -1000000;
}

TextDrawHitRect textdraw_hit_rect(const TextDraw &t, float screen_w, float screen_h)
{
    TextDrawHitRect r;
    if (t.style == 4 || t.style == 5)
    {
        // R5 CTextDraw::Native0B2C90 (sprite / model): kiri, atas dipotong ke int dulu, lebar / tinggi ditambah selepas
        const float scale_x = screen_w * (1.0f / 640.0f), scale_y = screen_h * (1.0f / 448.0f);
        r.left = pixel(t.x * scale_x);
        r.top = pixel(t.y * scale_y);
        r.right = pixel(scale_x * t.text_w + (float)r.left);
        r.bottom = pixel(scale_y * t.text_h + (float)r.top);
        r.valid = true;
        return r;
    }
    if (t.style > 3 || t.text.empty())
        return r;  // R5 Native0B2DA0: teks kosong keluar sebelum kotak dikira; fon 6+ tiada dalam SA-MP
    // R5 Native0B2DA0: posX / posY = kedudukan PrintString, wrapX = saiz teks x, wrapY = saiz teks y (kedua-dua x lebar
    // skrin / 640)
    const TextDrawLayout l = textdraw_layout(t, screen_w, screen_h);
    const float pos_x = l.x, pos_y = l.y, wrap_x = l.wrap_x, wrap_y = l.centre_size;
    if (t.right())
    {
        r.left = pixel(pos_x - (wrap_x - pos_x));
        r.right = pixel(pos_x);
    }
    else if (t.centre())
    {
        r.left = pixel(pos_x - wrap_y * 0.5f);
        r.right = pixel(wrap_y) + r.left;
    }
    else
    {
        r.left = pixel(pos_x);
        r.right = pixel(wrap_x - pos_x + pos_x);
    }
    r.top = pixel(pos_y);
    // tengah (bukan kanan): tinggi = saiz teks x (saiz bertukar macam SA-MP), lain: saiz teks y
    r.bottom = (!t.right() && t.centre()) ? pixel(pos_y + wrap_x) : pixel(pos_y + wrap_y);
    r.valid = true;
    return r;
}

bool textdraw_selecting()
{
    return Selecting;
}

bool textdraw_hovered(int index)
{
    return Selecting && index >= 0 && index < MaxTextDraws && Hovered[(size_t)index];
}

uint32_t textdraw_hover_abgr()
{
    return HoverAbgr;
}

void textdraws_ui_touch(const char *args)
{
    int phase = -1;
    float x = 0.0f, y = 0.0f;
    if (!parse_touch(args, phase, x, y) || phase < 0 || phase > 3)
    {
        if (log_ok(TouchLogs, "TextDraw touch"))
            mc_samp_log("TextDraw touch ignored: bad mcui data %s", args ? args : "(none)");
        return;
    }
    if (!Selecting)
    {
        // mcui belum tahu mod pilih mati (mesej bersilang): tiada klik
        if (phase == 2 && log_ok(TouchLogs, "TextDraw touch"))
            mc_samp_log("TextDraw tap ignored: select mode is off");
        return;
    }
    float sw = 0.0f, sh = 0.0f;
    game::screen_size(sw, sh);
    const int px = (int)(x * sw), py = (int)(y * sh);
    if (EditorTouch)
    {
        object_edit_touch(EditFingers - 1, phase < 2, x * sw, y * sh);
        EditorTouch = phase < 2;
        return;
    }
    char name[48] = "no selectable textdraw";
    if (phase == 3)
    {
        clear_hover();
        return;
    }
    const int before = TouchTop;
    const int top = hover_at(px, py);
    if (phase == 0 && top < 0 && object_edit_wants_touch())
    {
        // S13: EditAttachedObject semasa mod pilih ni hidup (SA-MP tak tutup): sentuhan di luar textdraw = pemegang
        EditorTouch = true;
        object_edit_touch(EditFingers - 1, true, x * sw, y * sh);
        return;
    }
    if (top >= 0)
        name_of((uint16_t)top, name, sizeof(name));
    if (phase == 0 || (phase == 1 && top != before))
    {
        if (log_ok(TouchLogs, "TextDraw touch"))
            mc_samp_log("TextDraw touch %s at (%d, %d) on %dx%d: %s%s", phase == 0 ? "down" : "moved", px, py, (int)sw,
                        (int)sh, name, top >= 0 ? " (hover colour)" : "");
        return;
    }
    if (phase == 1)
        return;
    // angkat jari = butang kiri dilepas R5: klik id terbesar di bawah jari, hover dibuang (tiada kursor lagi)
    clear_hover();
    if (top < 0)
    {
        if (log_ok(TouchLogs, "TextDraw touch"))
            mc_samp_log("TextDraw tap at (%d, %d): no selectable textdraw there, nothing sent", px, py);
        return;
    }
    const bool sent = send_click((uint16_t)top);
    if (log_ok(TouchLogs, "TextDraw touch"))
        mc_samp_log("TextDraw click: %s tapped at (%d, %d), RPC 83 %s (%s)", name, px, py, sent ? "sent" : "NOT sent",
                    callback_of((uint16_t)top));
}

void textdraws_leave_select()
{
    if (!Selecting)
        return;
    stop_select();
    const bool sent = send_click(NoTextDraw);
    if (log_ok(SelectLogs, "TextDraw select"))
        mc_samp_log("TextDraw select: closed by the object editor / object select: cancel 65535 %s (RPC 83, %s)",
                    sent ? "sent" : "NOT sent", callback_of(NoTextDraw));
}

void textdraws_cancel()
{
    if (!Selecting)
    {
        // client lama hantar 65535 di sini juga (OnPlayerClickTextDraw palsu): tidak di sini
        mc_samp_log("TextDraw select: ESC ignored (select mode is off), nothing sent");
        mc_ui_send("tds", "0");
        return;
    }
    stop_select();
    const bool sent = send_click(NoTextDraw);
    mc_samp_log("TextDraw select: cancelled with ESC (key panel): cancel 65535 %s (RPC 83, %s)", sent ? "sent" : "NOT sent",
                callback_of(NoTextDraw));
}

void textdraws_resend_ui()
{
    mc_ui_send("tds", Selecting ? "1" : "0");
    SentBoxes.clear();
    BoxesOld = true;
}

void textdraws_process()
{
    game::textdraw_select_frame(Selecting);
    if (Selecting)
        send_boxes();
    game::textdraw_render_previews();  // S11d: luar kemas kini kamera utama (pintu #1, awal CGame::Process)
}

// ---- S11d

const char *preview_kind_name(PreviewKind k)
{
    switch (k)
    {
    case PreviewKind::Ped:
        return "ped";
    case PreviewKind::Vehicle:
        return "vehicle";
    case PreviewKind::Object:
        return "object";
    default:
        return "none";
    }
}

PreviewPlan textdraw_preview_plan(int model, bool ped_model, bool has_info, bool question_mark)
{
    PreviewPlan p;
    p.model = model;
    if (ped_model)
    {
        p.kind = PreviewKind::Ped;  // R5 GameIsPedModel: maklumat model jenis ped
        return p;
    }
    if (model >= 400 && model <= 611)
    {
        if (!has_info)
        {
            p.why = "no vehicle model with this id";
            return p;
        }
        // R5 RenderVehicle: gerabak keretapi dilukis sebagai lokomotif
        if (model == 570)
        {
            p.model = 538;
            p.why = "train carriage 570 drawn as engine 538 like SA-MP";
        }
        else if (model == 569)
        {
            p.model = 537;
            p.why = "train carriage 569 drawn as engine 537 like SA-MP";
        }
        p.kind = PreviewKind::Vehicle;
        return p;
    }
    if ((model > 320 && model <= 373) || model >= 615)
    {
        // R5 Native0B30A0: tiada maklumat model = 18631; RenderObject: 1373, 3118, 3552, 3553 = 18631
        if (!has_info)
        {
            p.model = PreviewQuestionMark;
            p.why = "no model with this id: SA-MP draws object 18631 (question mark)";
        }
        else if (model == 1373 || model == 3118 || model == 3552 || model == 3553)
        {
            p.model = PreviewQuestionMark;
            p.why = "SA-MP draws object 18631 (question mark) for this model";
        }
        if (p.model == PreviewQuestionMark && !question_mark)
        {
            p.why = "object 18631 (SA-MP question mark) has no model info (SAMP.ide): nothing drawn";
            return p;
        }
        p.kind = PreviewKind::Object;
        return p;
    }
    // R5: model 0-320 bukan ped, 374-399, 612-614 dan negatif (model kustom 0.3.DL) = tiada tekstur
    p.why = model < 0 ? "custom model (SA-MP 0.3.DL): not in 0.3.7, nothing drawn"
                      : "SA-MP draws no preview for this model id";
    return p;
}
}  // namespace mcsamp
