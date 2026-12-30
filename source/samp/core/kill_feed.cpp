// source/samp/core/kill_feed.cpp - S9c kill feed (suapan bunuh): RPC 55 SendDeathMessage -> mcui "kill".
// Rujukan: client Android lama samp/malaycity/mc_ui.cpp RPC_DeathMessage (JSON {k,kc,v,vc,r,me} ke mcui, nama + warna
// pemain, mangsa tak dikenali = abaikan, me 1 = kita pembunuh, 2 = kita mangsa) dan R5 net/scriptrpc.cpp
// ScrDeathMessage + deathwindow.cpp (u16 pembunuh, u16 mangsa, u8 sebab; mangsa 0xFFFF = tiada apa-apa; mangsa tak
// bersambung = baris kosong; pembunuh tiada atau tak bersambung = baris tanpa pembunuh; sebab 200 = masuk server,
// 201 = keluar). Format sama open.mp NetCode
// SendDeathMessage (RPC 55): u16 killerID, u16 playerID, u8 reason. SendDeathMessageToPlayer guna RPC yang sama.
// Fon ikon senjata gtaweap3.ttf (fail SA-MP, tak masuk repo): dibaca dari folder data (SAMP/fonts/gtaweap3.ttf, atau
// gtaweap3.ttf di akar macam folder SA-MP PC), kemudian fail bundle mcui/f/ (build sendiri), dihantar ke mcui sebagai
// base64 bila mcui siap dimuat. Tiada fon: mcui tunjuk nama senjata pendek ganti ikon.
#include "kill_feed.h"

#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "text.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace mcsamp
{
namespace
{
constexpr uint16_t NoPlayer = 0xFFFF;     // INVALID_PLAYER_ID
constexpr unsigned MaxDeathLogs = 100;    // server awam besar hantar banyak: log terhad setiap sambungan
constexpr size_t MinFontBytes = 1024;     // gtaweap3.ttf asli 103552 bait
constexpr size_t MaxFontBytes = 4 << 20;

unsigned DeathLogs = 0;

bool FontTried = false;     // fail fon dicari sekali sahaja (mcui boleh dimuat semula, base64 disimpan)
std::string FontBase64;     // kosong = tiada fon
std::string FontFrom;       // dari mana (log)
size_t FontBytes = 0;

void log_name(uint16_t id, char *out, size_t size)
{
    ascii_gta(player(id).name, out, size);
    if (!out[0] && size > 1)
        snprintf(out, size, "?");
}

// Nama + warna RRGGBB pemain yang bersambung, termasuk diri sendiri (macam client lama NameAndColor)
bool name_color(uint16_t id, const char *&name, char color[8])
{
    if (id >= MaxPlayers)
        return false;
    const Player &p = player(id);
    if (!p.present || !p.name[0])
        return false;
    name = p.name;
    snprintf(color, 8, "%06X", (unsigned)(player_color(id) >> 8));
    return true;
}

// satu baris ke mcui; killer NULL = tiada pembunuh; me: 1 = kita pembunuh, 2 = kita mangsa
void send_line(const char *killer, const char *killer_color, const char *victim, const char *victim_color, int reason, int me)
{
    const std::string j = "{\"k\":" + json_cp1252(killer ? killer : "", MaxPlayerName) + ",\"kc\":\"" + killer_color +
                          "\",\"v\":" + json_cp1252(victim, MaxPlayerName) + ",\"vc\":\"" + victim_color +
                          "\",\"r\":" + std::to_string(reason) + ",\"me\":" + std::to_string(me) + "}";
    mc_ui_send("kill", j.c_str());
}

bool death_log_ok()
{
    if (DeathLogs < MaxDeathLogs)
    {
        DeathLogs++;
        return true;
    }
    if (DeathLogs == MaxDeathLogs)
    {
        DeathLogs++;
        mc_samp_log("DeathMessage: more than %u this session, not logged any more (kill feed still shown)", MaxDeathLogs);
    }
    return false;
}

const char *reason_note(uint8_t reason)
{
    switch (reason)
    {
    case 200:
        return " (join icon)";
    case 201:
        return " (leave icon)";
    case 53:
        return " (drowned)";
    case 54:
        return " (splat)";
    default:
        return "";
    }
}

void rpc_death_message(RPCParameters *r)  // 55: u16 pembunuh, u16 mangsa, u8 sebab
{
    READ_RPC(r);
    uint16_t killer = NoPlayer, victim = NoPlayer;
    uint8_t reason = 0;
    if (!bs.Read(killer) || !bs.Read(victim) || !bs.Read(reason))
    {
        if (death_log_ok())
            mc_samp_log("DeathMessage: short RPC (%u bits), ignored", (unsigned)r->numberOfBitsOfData);
        return;
    }
    if (victim == NoPlayer)
    {
        // R5 ScrDeathMessage: mangsa 0xFFFF = keluar awal, tiada baris
        if (death_log_ok())
            mc_samp_log("DeathMessage: victim is INVALID_PLAYER_ID, ignored like SA-MP (killer %u, reason %u)",
                        (unsigned)killer, (unsigned)reason);
        return;
    }
    const char *kname = nullptr, *vname = nullptr;
    char kcolor[8] = "FFFFFF", vcolor[8] = "FFFFFF";
    if (!name_color(victim, vname, vcolor))
    {
        // R5 CDeathWindow: mangsa tak bersambung = baris kosong (tak dilukis) yang tolak baris lama keluar. open.mp
        // SendDeathMessage(x, INVALID_PLAYER_ID, ...) hantar mangsa 1000 untuk ini (cara server kosongkan senarai).
        // Client Android lama abaikan terus (beza: senarai tak dikosongkan).
        mc_ui_send("kill", "{\"e\":1}");
        if (death_log_ok())
            mc_samp_log("DeathMessage: victim id %u not connected: empty line, pushes the oldest line out like SA-MP "
                        "(killer %u, reason %u)",
                        (unsigned)victim, (unsigned)killer, (unsigned)reason);
        return;
    }
    const bool has_killer = name_color(killer, kname, kcolor);
    const uint16_t me = settings().my_id;
    const int me_flag = (has_killer && killer == me) ? 1 : (victim == me ? 2 : 0);
    send_line(kname, kcolor, vname, vcolor, reason, me_flag);
    if (!death_log_ok())
        return;
    char vn[64], kn[64];
    log_name(victim, vn, sizeof(vn));
    const bool icon = reason == 200 || reason == 201;  // ikon masuk / keluar server, bukan kematian
    const char *mine = me_flag == 1 ? ", you killed" : me_flag == 2 ? (icon ? ", about you" : ", you died") : "";
    if (has_killer)
    {
        log_name(killer, kn, sizeof(kn));
        mc_samp_log("DeathMessage: %s (id %u) killed %s (id %u), reason %u%s%s -> kill feed", kn, (unsigned)killer, vn,
                    (unsigned)victim, (unsigned)reason, reason_note(reason), mine);
    }
    else
        mc_samp_log("DeathMessage: %s (id %u), reason %u%s, no killer%s%s -> kill feed", vn, (unsigned)victim,
                    (unsigned)reason, reason_note(reason),
                    killer == NoPlayer ? "" : " (killer id not connected)", mine);
}

std::string base64(const unsigned char *data, size_t size)
{
    static const char Table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((size + 2) / 3 * 4);
    size_t i = 0;
    for (; i + 2 < size; i += 3)
    {
        const uint32_t v = ((uint32_t)data[i] << 16) | ((uint32_t)data[i + 1] << 8) | data[i + 2];
        out += Table[(v >> 18) & 63];
        out += Table[(v >> 12) & 63];
        out += Table[(v >> 6) & 63];
        out += Table[v & 63];
    }
    if (i < size)
    {
        uint32_t v = (uint32_t)data[i] << 16;
        if (i + 1 < size)
            v |= (uint32_t)data[i + 1] << 8;
        out += Table[(v >> 18) & 63];
        out += Table[(v >> 12) & 63];
        out += i + 1 < size ? Table[(v >> 6) & 63] : '=';
        out += '=';
    }
    return out;
}

// TrueType / OpenType: 00 01 00 00, "true", "OTTO" atau koleksi "ttcf"
bool font_magic(const unsigned char *d, size_t size)
{
    if (size < 4)
        return false;
    return (d[0] == 0 && d[1] == 1 && d[2] == 0 && d[3] == 0) || !memcmp(d, "true", 4) || !memcmp(d, "OTTO", 4) ||
           !memcmp(d, "ttcf", 4);
}

// Fail dari folder data. Pulang penimbal malloc (pemanggil free) atau NULL. *found = fail wujud (walau rosak).
unsigned char *read_data_file(const char *relative, size_t *size, bool *found)
{
    *size = 0;
    *found = false;
    char path[1024];
    if (!mc_samp_platform_data_path(relative, path, sizeof(path)))
        return nullptr;
    FILE *f = fopen(path, "rb");
    if (!f)
        return nullptr;
    *found = true;
    unsigned char *data = nullptr;
    if (fseek(f, 0, SEEK_END) == 0)
    {
        const long n = ftell(f);
        if (n > 0 && (size_t)n <= MaxFontBytes && fseek(f, 0, SEEK_SET) == 0)
        {
            data = (unsigned char *)malloc((size_t)n);
            if (data && fread(data, 1, (size_t)n, f) == (size_t)n)
                *size = (size_t)n;
            else
            {
                free(data);
                data = nullptr;
            }
        }
        else if (n > 0)
            *size = (size_t)n;  // terlalu besar: saiz untuk log sahaja
    }
    fclose(f);
    return data;
}

bool take_font(unsigned char *data, size_t size, const char *from)
{
    if (!data)
        return false;
    const bool ok = size >= MinFontBytes && size <= MaxFontBytes && font_magic(data, size);
    if (ok)
    {
        FontBase64 = base64(data, size);
        FontFrom = from;
        FontBytes = size;
    }
    else
        mc_samp_log("kill feed: %s (%zu bytes) is not a TrueType font, ignored", from, size);
    free(data);
    return ok;
}

void load_font()
{
    FontTried = true;
    static const char *const DataFiles[] = {"SAMP/fonts/gtaweap3.ttf", "gtaweap3.ttf"};
    for (const char *relative : DataFiles)
    {
        size_t size = 0;
        bool found = false;
        unsigned char *data = read_data_file(relative, &size, &found);
        if (!found)
            continue;
        if (!data)
        {
            mc_samp_log("kill feed: %s cannot be read (%zu bytes), ignored", relative, size);
            continue;
        }
        if (take_font(data, size, relative))
            return;
    }
    size_t size = 0;
    unsigned char *data = (unsigned char *)mc_samp_platform_load_asset("mcui/f/gtaweap3.ttf", &size);
    if (data && take_font(data, size, "app asset mcui/f/gtaweap3.ttf"))
        return;
    mc_samp_log("kill feed: weapon font gtaweap3.ttf not found (data SAMP/fonts/gtaweap3.ttf or gtaweap3.ttf), the kill "
                "feed shows short weapon names instead of SA-MP icons");
}
}  // namespace

void register_kill_feed_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrDeathMessage, rpc_death_message);
}

void kill_feed_reset()
{
    DeathLogs = 0;
}

void kill_feed_test()
{
    static const char White[] = "FFFFFF";
    static const struct
    {
        const char *killer, *victim;
        int reason;
    } Lines[] = {{"Player_One", "Player_Two", 1}, {"Player_One", "Player_Two", 5}, {"Player_One", "Player_Two", 15},
                 {"Player_One", "Player_Two", 14}, {"Player_One", "Player_Two", 2}, {nullptr, "Player_With_Long_Name_3", 5},
                 {nullptr, "Player_Two", 255},     {"Player_One", "Player_With_Long_Name_3", 0}};  // sebab ikut PC
    for (const auto &l : Lines)
        send_line(l.killer, White, l.victim, White, l.reason, 0);
    mc_samp_log("/testdw: 8 example lines -> kill feed");
}

void kill_feed_resend_ui()
{
    if (!FontTried)
        load_font();
    if (FontBase64.empty())
        return;
    std::string j;
    j.reserve(FontBase64.size() + 2);
    j += '"';
    j += FontBase64;
    j += '"';
    mc_ui_send("wfont", j.c_str());
    mc_samp_log("kill feed: weapon font %s (%zu bytes) sent to mcui", FontFrom.c_str(), FontBytes);
}

void kill_feed_ui_event(const std::string &ev, const std::string &args)
{
    std::string a = args.substr(0, 120);
    for (char &c : a)
        if (c == '\r' || c == '\n' || (unsigned char)c < 32)
            c = ' ';
    if (ev == "wfont_ok")
        mc_samp_log("mcui: weapon font loaded %s, the kill feed shows SA-MP weapon icons", a.c_str());
    else
        mc_samp_log("mcui: weapon font failed %s, the kill feed shows short weapon names", a.c_str());
}
}  // namespace mcsamp
