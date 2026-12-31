// C++, source/samp/core/menus.h, semua platform (tiada kod GTA)
// S18b menu server (CreateMenu, ShowMenuForPlayer): RPC 76 isi menu, 77 papar, 78 sorok; jawapan 132 baris dipilih, 140
// keluar. UI = mcui #mn (index.html), gaya B "bingkai launcher" pilihan user 23 Dis 2026.
#pragma once

class RakClientInterface;

namespace mcsamp
{
constexpr int MenuIds = 128;   // MAX_MENUS
constexpr int MenuRows = 12;   // MAX_ITEMS
void register_menu_rpcs(RakClientInterface *k);
void menus_reset();      // putus / gmx
void menus_resend_ui();  // mcui dimuat semula
void menus_process();    // setiap frame: papan kekunci PC dan gamepad menggerakkan baris, memilih, keluar
void menu_ui_at(const char *args);      // mcui "menu_at" [id menu, baris]: baris ditanda dengan jari / tetikus
void menu_ui_select(const char *args);  // mcui "menu_row" [id menu, baris]
void menu_ui_exit(const char *args);    // mcui "menu_exit" [id menu]
}  // namespace mcsamp
