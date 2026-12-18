// C++, mc/samp/core/textdraws.cpp, semua platform.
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
#include "textdraws.h"

#include "game.h"
#include "gta_text.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "text.h"

#include <array>
#include <cstdio>
#include <vector>

namespace mcsamp
{
namespace
{
constexpr unsigned MaxLogs = 60;  // setiap jenis: server boleh tukar teks kerap (meter laju, jam, wang)

std::array<TextDraw, MaxTextDraws> Pool;
std::array<bool, MaxTextDraws> Shown{};
unsigned ShowLogs, HideLogs, TextLogs;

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
        snprintf(extra, sizeof(extra), ", model %u preview (S11c, not drawn yet)", (unsigned)t.model);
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
    Pool[id] = TextDraw();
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
    game::textdraw_changed(id);
    if (log_ok(TextLogs, "TextDraw set string"))
        mc_samp_log("TextDraw set string: %s: \"%s\"%s", name, utf8_cp1252(t.text.c_str(), 255).c_str(),
                    length >= (unsigned)TextDrawTextMax ? " (800 chars or more: empty like SA-MP)"
                    : (t.style <= 3 && t.text != raw) ? " (cleaned like the old client)"
                                                      : "");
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
}

void textdraws_reset()
{
    unsigned count = 0;
    for (int i = 0; i < MaxTextDraws; ++i)
    {
        if (!Shown[(size_t)i])
            continue;
        Shown[(size_t)i] = false;
        Pool[(size_t)i] = TextDraw();
        game::textdraw_changed((uint16_t)i);
        count++;
    }
    if (count)
        mc_samp_log("TextDraw: %u removed (disconnected or server restarting)", count);
    ShowLogs = HideLogs = TextLogs = 0;
}
}  // namespace mcsamp
