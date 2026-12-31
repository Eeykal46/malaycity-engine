// C++, source/samp/core/dialogs.cpp, semua platform.
// S10 dialog SA-MP + ketik pemain dalam senarai pemain. Rujukan:
// - client Android lama samp/net/netrpc.cpp ShowDialog (id -1 = tutup dialog, gaya > 5 = kotak mesej, teks
//   DecodeString 4096, mcui "dlg") + net/netgame.cpp SendDialogResponse (teks maks 128, macam kotak input PC);
// - R5 (sumber dibina semula github dashr9230/sa-mp, baca sahaja) saco/scoreboard.cpp ClickPlayer: u16 id + u8 0,
//   senarai pemain tanpa NPC;
// - open.mp NetCode dialog.hpp: ShowDialog = i16 id, u8 gaya, str8 tajuk, str8 butang 1, str8 butang 2, teks mampat
//   (StringCompressor); OnPlayerDialogResponse = i16 id, u8 butang, i16 item, str8 teks. core.hpp OnPlayerClickPlayer =
//   u16 id, u8 sumber;
// - open.mp docs "Dialog Styles" (jawapan client SA-MP setiap gaya): kotak mesej = item -1 teks kosong; input / kata
//   laluan = item -1, teks ditaip walaupun butang 2; senarai = item dipilih walaupun butang 2, teks item tanpa kod
//   warna; tablist = teks lajur pertama tanpa warna; TABLIST_HEADERS = baris pertama tajuk (item 0 = baris kedua).
//   "Limits": teks 4096, tajuk 64, input 128, 4 lajur.
// UI (mcui index.html #dl): papar, pilih baris, taip, tekan butang. Teras simpan teks asal dialog yang terbuka dan kira
// teks item sendiri (tepat ikut bait cp1252 server), mcui hanya beri nombor baris + teks yang ditaip.
#include "dialogs.h"

#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "text.h"

#include "StringCompressor.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace mcsamp
{
namespace
{
constexpr int NoDialog = -1;
constexpr size_t MaxInfo = 4096;     // teks dialog 0.3.7 (open.mp Limits, client lama)
constexpr size_t MaxInput = 128;     // kotak input / kata laluan 0.3.7 (client lama + PC)
constexpr size_t MaxItemText = 255;  // teks item senarai: panjang u8 dalam RPC 62
constexpr unsigned MaxLogs = 200;    // server awam: dialog kerap (login, menu kedai), log terhad setiap sambungan

enum Style : uint8_t
{
    MsgBox = 0,
    Input = 1,
    List = 2,
    Password = 3,
    TabList = 4,
    TabListHeaders = 5,
};

int OpenId = NoDialog;      // dialog yang menunggu jawapan (-1 tiada)
uint8_t OpenStyle = MsgBox;
std::string OpenInfo;       // teks asal cp1252 dialog terbuka (item senarai + teks item dikira dari sini)
std::string OpenJson;       // mesej mcui "dlg" terakhir: mcui dimuat semula = papar semula
unsigned Logs = 0;

const char *style_name(uint8_t st)
{
    switch (st)
    {
    case MsgBox:
        return "MSGBOX";
    case Input:
        return "INPUT";
    case List:
        return "LIST";
    case Password:
        return "PASSWORD";
    case TabList:
        return "TABLIST";
    case TabListHeaders:
        return "TABLIST_HEADERS";
    default:
        return "?";
    }
}

bool log_ok()
{
    if (Logs < MaxLogs)
    {
        Logs++;
        return true;
    }
    if (Logs == MaxLogs)
    {
        Logs++;
        mc_samp_log("dialogs: more than %u log lines this session, not logged any more (dialogs still work)", MaxLogs);
    }
    return false;
}

bool list_style(uint8_t st)
{
    return st == List || st == TabList || st == TabListHeaders;
}

// str8 (open.mp writeDynStr8): u8 panjang + bait. out sekurang-kurangnya 256 bait.
void read_str8(RakNet::BitStream &bs, char out[256])
{
    uint8_t n = 0;
    out[0] = 0;
    if (!bs.Read(n) || !bs.Read(out, n))
    {
        out[0] = 0;
        return;
    }
    out[n] = 0;
}

bool hex_digit(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

// Teks tanpa kod warna {RRGGBB}: inputtext item senarai SA-MP "without the colors"
std::string strip_colors(const std::string &s)
{
    std::string out;
    for (size_t i = 0; i < s.size(); i++)
    {
        if (s[i] == '{' && i + 7 < s.size() && s[i + 7] == '}')
        {
            bool hex = true;
            for (size_t k = 1; k <= 6 && hex; k++)
                hex = hex_digit(s[i + k]);
            if (hex)
            {
                i += 7;
                continue;
            }
        }
        out += s[i];
    }
    return out;
}

// Baris senarai dialog terbuka, sama cara mcui showDlg pecah teks: ikut \n, baris kosong terakhir dibuang,
// TABLIST_HEADERS: baris pertama tajuk (bukan item). \r dibuang (json_cp1252 pun buang, mcui tak nampak).
std::vector<std::string> list_rows()
{
    std::vector<std::string> rows(1);
    for (char c : OpenInfo)
    {
        if (c == '\n')
            rows.emplace_back();
        else if (c != '\r')
            rows.back() += c;
    }
    if (!rows.empty() && rows.back().empty())
        rows.pop_back();
    if (OpenStyle == TabListHeaders && !rows.empty())
        rows.erase(rows.begin());
    return rows;
}

// Teks jawapan untuk item senarai: LIST = seluruh baris, TABLIST(_HEADERS) = lajur pertama; tanpa kod warna
bool item_text(long item, std::string &out, size_t &rows_count)
{
    const std::vector<std::string> rows = list_rows();
    rows_count = rows.size();
    if (item < 0 || (size_t)item >= rows.size())
        return false;
    std::string row = rows[(size_t)item];
    if (OpenStyle != List)
    {
        const size_t tab = row.find('\t');
        if (tab != std::string::npos)
            row.resize(tab);
    }
    out = strip_colors(row);
    if (out.size() > MaxItemText)
        out.resize(MaxItemText);
    return true;
}

void forget_dialog()
{
    OpenId = NoDialog;
    OpenStyle = MsgBox;
    OpenInfo.clear();
    OpenJson.clear();
}

void rpc_show_dialog(RPCParameters *r)
{
    READ_RPC(r);
    int16_t id = 0;
    uint8_t style = 0;
    char title[256], button1[256], button2[256];
    static char info[MaxInfo + 1];
    info[0] = 0;
    bs.Read(id);
    bs.Read(style);
    read_str8(bs, title);
    read_str8(bs, button1);
    read_str8(bs, button2);
    if (!stringCompressor->DecodeString(info, (int)sizeof(info), &bs))
        info[0] = 0;
    if (!title[0] || !info[0])
    {
        // SA-MP PC (samp.dll 0.3.7-R5, 0x1000fc4b): tajuk atau teks kosong = RPC diabaikan, dialog yang terbuka kekal, termasuk
        // untuk id -1 (open.mp menutup dialog dengan " ")
        if (log_ok())
            mc_samp_log("ShowDialog id %d ignored: empty %s, like SA-MP", (int)id, title[0] ? "text" : "title");
        return;
    }
    if (id < 0)
    {
        // ShowPlayerDialog(playerid, -1, ...) / HidePlayerDialog: tutup dialog (client lama, open.mp)
        if (log_ok())
        {
            if (OpenId != NoDialog)
                mc_samp_log("ShowDialog id %d: dialog %d hidden by the server", (int)id, OpenId);
            else
                mc_samp_log("ShowDialog id %d: hide, no dialog open", (int)id);
        }
        forget_dialog();
        mc_ui_send("dlg_hide", "null");
        return;
    }
    if (style > TabListHeaders)
    {
        if (log_ok())
            mc_samp_log("ShowDialog id %d: unknown style %u, shown as a message box (like the old client)", (int)id,
                        (unsigned)style);
        style = MsgBox;
    }
    if (OpenId != NoDialog && OpenId != id && log_ok())
        mc_samp_log("ShowDialog: dialog %d replaced by dialog %d (no response for %d, like SA-MP)", OpenId, (int)id, OpenId);
    OpenId = id;
    OpenStyle = style;
    OpenInfo = info;
    OpenJson = "{\"id\":" + std::to_string(OpenId) + ",\"st\":" + std::to_string(style) + ",\"t\":" + json_cp1252(title, 255) +
               ",\"m\":" + json_cp1252(info, MaxInfo, true) + ",\"b1\":" + json_cp1252(button1, 255) +
               ",\"b2\":" + json_cp1252(button2, 255) + "}";
    if (log_ok())
    {
        // senarai: bilangan item macam mcui (baris kosong terakhir dibuang, tajuk TABLIST_HEADERS bukan item)
        unsigned count = info[0] ? 1 : 0;
        for (const char *p = info; *p; p++)
            count += *p == '\n' ? 1 : 0;
        if (list_style(style))
            count = (unsigned)list_rows().size();
        mc_samp_log("ShowDialog: id %d, style %u %s, title \"%s\", buttons \"%s\" / \"%s\", text %u chars, %u %s%s",
                    OpenId, (unsigned)style, style_name(style), utf8_cp1252(title, 255).c_str(),
                    utf8_cp1252(button1, 255).c_str(), utf8_cp1252(button2, 255).c_str(), (unsigned)strlen(info), count,
                    list_style(style) ? "items" : "lines", style == TabListHeaders ? " (+ column headers line)" : "");
    }
    mc_ui_send("dlg", OpenJson.c_str());
}
}  // namespace

void register_dialog_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_DialogBox, rpc_show_dialog);
}

bool dialog_is_open()
{
    return OpenId != NoDialog;
}

void dialogs_reset()
{
    if (OpenId != NoDialog)
        mc_samp_log("dialogs: dialog %d forgotten (connection closed or server restarting)", OpenId);
    forget_dialog();
    Logs = 0;
}

void dialogs_resend_ui()
{
    if (OpenId == NoDialog || OpenJson.empty() || state() != State::Connected)
        return;
    mc_samp_log("dialogs: mcui reloaded, dialog %d shown again", OpenId);
    mc_ui_send("dlg", OpenJson.c_str());
}

void dialog_ui_response(const char *args, const std::string &text)
{
    long id = -1, button = 0, item = -1;
    const char *s = args ? strchr(args, '[') : nullptr;
    if (!s || sscanf(s, "[%ld,%ld,%ld", &id, &button, &item) != 3)
    {
        if (log_ok())
            mc_samp_log("DialogResponse ignored: bad mcui arguments %s", args ? args : "(none)");
        return;
    }
    const char *why = nullptr;
    char open[48];
    if (state() != State::Connected)
        why = "not connected";
    else if (OpenId == NoDialog)
        why = "no dialog open (hidden by the server or already answered)";
    else if (id != OpenId)
    {
        snprintf(open, sizeof(open), "dialog %d is open", OpenId);
        why = open;
    }
    if (why)
    {
        if (log_ok())
            mc_samp_log("DialogResponse for dialog %ld ignored: %s", id, why);
        return;
    }
    // jawapan macam client SA-MP (open.mp docs Dialog Styles)
    std::string reply;
    size_t rows = 0;
    if (OpenStyle == Input || OpenStyle == Password)
    {
        reply = cp1252_utf8(text.c_str(), MaxInput);
        item = -1;
    }
    else if (list_style(OpenStyle))
    {
        if (!item_text(item, reply, rows))
        {
            if (log_ok())
                mc_samp_log("DialogResponse: dialog %d item %ld not in the list (%u items): sent as item -1", OpenId, item,
                            (unsigned)rows);
            item = -1;
            reply.clear();
        }
    }
    else
        item = -1;  // kotak mesej: item -1, teks kosong
    const uint8_t pressed = button ? 1 : 0;
    const uint8_t length = (uint8_t)(reply.size() > 255 ? 255 : reply.size());
    RakNet::BitStream bs;
    bs.Write((int16_t)OpenId);
    bs.Write(pressed);
    bs.Write((int16_t)item);
    bs.Write(length);
    bs.Write(reply.data(), length);
    const bool sent = send_rpc(&RPC_DialogResponse, bs, RELIABLE_ORDERED);
    if (log_ok())
    {
        std::string shown;
        if (OpenStyle == Password)
            shown = "text hidden (password, " + std::to_string(length) + " chars)";
        else
            shown = "text \"" + utf8_cp1252(reply.c_str(), 255) + "\" (" + std::to_string(length) + " bytes)";
        mc_samp_log("DialogResponse: dialog %d (%s), button %u, item %ld, %s, RPC 62 %s", OpenId, style_name(OpenStyle),
                    (unsigned)pressed, item, shown.c_str(), sent ? "sent" : "NOT sent");
    }
    forget_dialog();  // mcui tutup dialog sendiri lepas jawapan (macam R5)
}

void scoreboard_ui_click(const char *args)
{
    long id = -1;
    const char *s = args ? strchr(args, '[') : nullptr;
    if (s)
        id = strtol(s + 1, nullptr, 10);
    const char *why = nullptr;
    if (state() != State::Connected)
        why = "not connected";
    else if (id < 0 || id >= MaxPlayers)
        why = "bad player id";
    else if (!player((int)id).present)
        why = "player not connected";
    else if (player((int)id).npc)
        why = "NPC (SA-MP player list shows no NPCs)";
    if (why)
    {
        if (log_ok())
            mc_samp_log("ClickPlayer %ld ignored: %s", id, why);
        return;
    }
    RakNet::BitStream bs;
    bs.Write((uint16_t)id);
    bs.Write((uint8_t)0);  // sumber 0 = papan skor (CLICK_SOURCE_SCOREBOARD)
    const bool sent = send_rpc(&RPC_ClickPlayer, bs, RELIABLE_ORDERED);
    if (log_ok())
        mc_samp_log("ClickPlayer: %s (id %ld)%s tapped in the player list, source 0 (scoreboard), RPC 23 %s",
                    utf8_cp1252(player((int)id).name, 64).c_str(), id, id == settings().my_id ? " (yourself)" : "",
                    sent ? "sent" : "NOT sent");
}
}  // namespace mcsamp
