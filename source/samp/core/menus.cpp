// C++, source/samp/core/menus.cpp, semua platform (tiada kod GTA)
// S18b menu server (menus.h). Rujukan (baca sahaja): open.mp NetCode menu.hpp (format; teks 32 bait tetap, bait selepas
// penamat = sampah), client SA-MP PC saco/net/menupool.cpp + game/menu.cpp (dashr9230/sa-mp), client Android lama
// malaycity/mc_ui.cpp. Peraturan PC yang dikekalkan: papar menu lain = yang lama hilang tanpa jawapan; sorok = menu
// semasa, walau id lain; menu tutup sendiri lepas pilih / keluar tanpa tunggu server; menu yang dimatikan (DisableMenu)
// boleh keluar sahaja; baris paling bawah = baris berisi terakhir lajur 1.
#include "menus.h"

#include "game.h"
#include "gta_text.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "text.h"

#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>

namespace mcsamp
{
namespace
{
constexpr int NoMenu = -1;
constexpr int TextLength = 32;  // MAX_MENU_TEXT_SIZE
constexpr unsigned MaxLogs = 100;

struct Menu
{
    bool two_columns = false, enabled = false;
    bool row_enabled[MenuRows] = {};
    char title[TextLength + 1] = {}, header[2][TextLength + 1] = {}, item[2][MenuRows][TextLength + 1] = {};

    int rows() const
    {
        int n = 0;
        for (int i = 0; i < MenuRows; ++i)
            if (item[0][i][0])
                n = i + 1;
        return n;
    }
    bool can_pick(int row) const
    {
        return enabled && row >= 0 && row < MenuRows && row_enabled[row] && item[0][row][0];
    }
    int next(int row, int step) const  // baris boleh pilih seterusnya, berpusing di hujung; tiada yang lain = row
    {
        for (int i = 1; i <= MenuRows; ++i)
        {
            const int r = ((row + step * i) % MenuRows + MenuRows) % MenuRows;
            if (can_pick(r))
                return r;
        }
        return row;
    }
};
std::unique_ptr<Menu> Menus[MenuIds];
int Shown = NoMenu;
int Row = -1;  // baris bertanda, -1 = tiada yang boleh dipilih
unsigned Logs;

int RpcInit = 76, RpcShow = 77, RpcHide = 78, RpcSelected = 132, RpcExited = 140;  // tiada nama dalam SAMPRPC.h vendor

bool log_ok()
{
    if (Logs < MaxLogs)
    {
        ++Logs;
        return true;
    }
    if (Logs == MaxLogs)
    {
        ++Logs;
        mc_samp_log("menus: more than %u messages this session, not logged any more (menus still work)", MaxLogs);
    }
    return false;
}

bool read_text(RakNet::BitStream &bs, char out[TextLength + 1])
{
    if (!bs.Read(out, TextLength))
        return false;
    out[TextLength] = 0;
    return true;
}

// lebih 12 baris: PC abaikan semua baris (dan lajur 2) menu tu
bool read_column(RakNet::BitStream &bs, Menu &m, int column)
{
    uint8_t count = 0;
    if (!read_text(bs, m.header[column]) || !bs.Read(count) || count > MenuRows)
        return false;
    for (int i = 0; i < count; ++i)
        if (!read_text(bs, m.item[column][i]))
            return false;
    return true;
}

std::string json(const char *text)
{
    return json_cp1252(gta_screen_text(text, TextLength).c_str());
}

void show_ui(int id)
{
    const Menu &m = *Menus[id];
    std::string j = "{\"id\":" + std::to_string(id) + ",\"t\":" + json(m.title) + ",\"two\":" + (m.two_columns ? "1" : "0") +
                    ",\"on\":" + (m.enabled ? "1" : "0") + ",\"h\":[" + json(m.header[0]) + "," + json(m.header[1]) + "],\"r\":[";
    for (int i = 0; i < m.rows(); ++i)
        j += std::string(i ? "," : "") + "[" + json(m.item[0][i]) + "," + json(m.item[1][i]) + "," +
             (m.row_enabled[i] && m.item[0][i][0] ? "1" : "0") + "]";
    mc_ui_send("menu", (j + "]}").c_str());
    if (!m.can_pick(Row))
        Row = m.next(-1, 1);
    mc_ui_send("menu_sel", std::to_string(Row).c_str());
}

void hide()
{
    if (Shown == NoMenu)
        return;
    Shown = NoMenu;
    Row = -1;
    mc_ui_send("menu_hide", "1");
}

// 76: u8 id, u32 dua lajur, 32 bait tajuk, f32 x, f32 y, f32 lebar 1, [f32 lebar 2], u32 boleh pilih, 12 x u32 baris hidup,
// lajur 1 (32 bait kepala, u8 bilangan, baris), [lajur 2]. Kedudukan + lebar tak dipakai (panel mcui ada tempat sendiri)
void rpc_init(RPCParameters *r)
{
    READ_RPC(r);
    uint8_t id = 0xFF;
    uint32_t flag = 0;
    float number = 0.0f;
    std::unique_ptr<Menu> m(new Menu);
    if (!bs.Read(id) || !bs.Read(flag) || !read_text(bs, m->title) || !bs.Read(number) || !bs.Read(number) || !bs.Read(number))
        return;
    m->two_columns = flag != 0;
    if ((m->two_columns && !bs.Read(number)) || !bs.Read(flag))
        return;
    m->enabled = flag != 0;
    for (bool &on : m->row_enabled)
    {
        if (!bs.Read(flag))
            return;
        on = flag != 0;
    }
    if (id >= MenuIds)
    {
        if (log_ok())
            mc_samp_log("InitMenu ignored: menu %u, ids are 0-127", (unsigned)id);
        return;
    }
    if (read_column(bs, *m, 0) && m->two_columns)
        read_column(bs, *m, 1);
    if (log_ok())
        mc_samp_log("InitMenu: menu %u \"%s\", %d column%s, %d rows%s", (unsigned)id, utf8_cp1252(m->title).c_str(),
                    m->two_columns ? 2 : 1, m->two_columns ? "s" : "", m->rows(), m->enabled ? "" : ", nothing can be picked");
    Menus[id] = std::move(m);
    if (Shown == id)
        show_ui(id);  // PC baca teks menu yang sedang nampak setiap frame
}

void rpc_show(RPCParameters *r)  // 77: u8
{
    READ_RPC(r);
    uint8_t id = 0xFF;
    if (!bs.Read(id))
        return;
    const bool known = id < MenuIds && Menus[id];
    if (log_ok())
        mc_samp_log("ShowMenu: menu %u%s", (unsigned)id, known ? "" : ", unknown, ignored");
    if (!known)
        return;
    Shown = id;
    Row = -1;
    show_ui(id);
}

void rpc_hide(RPCParameters *r)  // 78: u8
{
    READ_RPC(r);
    uint8_t id = 0xFF;
    if (!bs.Read(id) || id >= MenuIds || !Menus[id] || Shown == NoMenu)
        return;
    if (log_ok())
        mc_samp_log("HideMenu: menu %u, menu %d hidden", (unsigned)id, Shown);
    hide();
}

void pick(int row, const char *how)
{
    RakNet::BitStream bs;
    bs.Write((uint8_t)row);
    send_rpc(&RpcSelected, bs, RELIABLE);
    if (log_ok())
        mc_samp_log("menu %d: row %d \"%s\" picked%s, RPC 132 sent", Shown, row, utf8_cp1252(Menus[Shown]->item[0][row]).c_str(), how);
    game::menu_sound(game::MenuSound::Pick);
    hide();
}

void leave(const char *how)
{
    RakNet::BitStream bs;
    send_rpc(&RpcExited, bs, RELIABLE);
    if (log_ok())
        mc_samp_log("menu %d: exit%s, RPC 140 sent", Shown, how);
    game::menu_sound(game::MenuSound::Exit);
    hide();
}
}  // namespace

void register_menu_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RpcInit, rpc_init);
    k->RegisterAsRemoteProcedureCall(&RpcShow, rpc_show);
    k->RegisterAsRemoteProcedureCall(&RpcHide, rpc_hide);
}

void menus_reset()
{
    hide();
    for (std::unique_ptr<Menu> &m : Menus)
        m.reset();
    Logs = 0;
}

void menus_resend_ui()
{
    if (Shown != NoMenu)
        show_ui(Shown);
}

void menu_ui_select(const char *args)
{
    int id = NoMenu, row = -1;
    if (args)
        sscanf(args, "[%d,%d", &id, &row);
    // id: server boleh tukar menu semasa jari menekan baris menu lama
    if (state() != State::Connected || Shown == NoMenu || id != Shown || !Menus[Shown]->can_pick(row))
    {
        if (log_ok())
            mc_samp_log("menu %d row %d ignored: %s", id, row,
                        Shown == NoMenu ? "no menu is open" : id != Shown ? "another menu is open" : "it cannot be picked");
        return;
    }
    pick(row, "");
}

void menu_ui_at(const char *args)
{
    int id = NoMenu, row = -1;
    if (args)
        sscanf(args, "[%d,%d", &id, &row);
    if (Shown == NoMenu || id != Shown || !Menus[Shown]->can_pick(row) || row == Row)
        return;
    Row = row;
    game::menu_sound(game::MenuSound::Move);
}

void menus_process()
{
    if (Shown == NoMenu || state() != State::Connected)
        return;
    game::MenuKeys k;
    game::menu_keys(k);
    const int row = k.move ? Menus[Shown]->next(Row, k.move) : Row;
    if (row != Row)
    {
        Row = row;
        mc_ui_send("menu_sel", std::to_string(Row).c_str());
        game::menu_sound(game::MenuSound::Move);
    }
    if (k.pick && Menus[Shown]->can_pick(Row))
        pick(Row, " with the keyboard or gamepad");
    else if (k.exit)
        leave(" with the keyboard or gamepad");
}

void menu_ui_exit(const char *args)
{
    int id = NoMenu;
    if (args)
        sscanf(args, "[%d", &id);
    if (state() != State::Connected || Shown == NoMenu || id != Shown)
        return;
    leave("");
}
}  // namespace mcsamp
