// C++, source/samp/core/object_edit.h, semua platform.
// S13 pilih + edit objek: SelectObject (27 dua arah), EditObject / EditPlayerObject (117 dua arah), EditAttachedObject
// (116 dua arah), CancelEdit (28). UI gaya A (pilihan user 22 Dis 2026): pemegang X / Y / Z atas objek (gizmo.cpp, dilukis
// dalam pas 2D GTA) + bar bawah mcui #oe [CANCEL] [MOVE] [ROTATE] ([SCALE] objek dilekat) [SAVE] + nilai semasa seret.
// Mod pilih: ketik objek = OnPlayerSelectObject, kurungan merah keliling objek yang disentuh, ESC dalam panel kekunci
// (tiada notis, sama macam pilih TextDraw S11c). Seret tempat kosong = kamera GTA, kayu bedik kekal.
#pragma once

#include "gizmo.h"

#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
void register_object_edit_rpcs(RakClientInterface *k);
void object_edit_process();    // setiap frame selepas objects_process: sasaran hilang, kemas kini berkala, kawalan GTA
void object_edit_reset();      // putus / gmx: editor + mod pilih ditutup, tiada apa dihantar
void object_edit_resend_ui();  // mcui "ready"

bool object_editing();   // editor dibuka (bar bawah nampak)
bool object_selecting();  // mod pilih objek hidup
bool object_edit_has(uint16_t id);  // objek ni dalam editor: MoveObject server diabaikan (SA-MP PC)
void object_edit_leave();           // RPC 83: editor tamat dengan respons 0 dihantar, mod pilih objek ditutup (SA-MP PC)

// Pintu sentuhan #49, setiap frame setiap jari (0..): x, y piksel skrin. true = jari ni milik editor (GTA tak nampak
// sentuhan sampai jari diangkat). Jari yang sudah ditekan sebelum editor dibuka kekal milik GTA.
constexpr int EditFingers = 4;  // 0..2 jari GTA, 3 = lapisan mcui #tds (EditAttachedObject semasa mod pilih TextDraw)
bool object_edit_touch(int finger, bool down, float x, float y);
// Tetikus PC (mc_samp_pointer): penunjuk di atas pemegang atau objek menandakannya, klik memilih objek bila butang dilepaskan (macam SA-MP
// PC), seret pemegang = sama dengan jari. x < 0 = penunjuk tiada di situ (atas halaman, atau SPACE ditahan untuk memusing kamera).
void object_edit_pointer(float x, float y, bool held);
// Mod pilih TextDraw (S11c) ambil semua sentuhan skrin: sentuhan yang tak kena textdraw dihantar ke sini.
bool object_edit_wants_touch();

// Pas 2D GTA: susun atur frame ni + senarai lukisan (ditambah ke out). false = tiada apa untuk dilukis.
bool object_edit_draw(GizmoDraw &out);
const GizmoAtlas &object_edit_atlas();
const GizmoLayout &object_edit_layout();  // susun atur lukisan terakhir (sentuhan + ujian)

// mcui: butang bar bawah "oe_btn" [n]: 0 batal, 1 alih, 2 putar, 3 skala, 4 simpan; "so_cancel" = ESC mod pilih objek
void object_edit_ui_button(const char *args);
void object_select_ui_cancel();

// Server yang segerakkan objek dalam OnPlayerEditObject (SetObjectPos / Rot, contoh wiki SA-MP) hantar balik kedudukan
// lama kita semasa jari masih menyeret: gema tu diabaikan (true) supaya objek tak melompat ke belakang. Dipanggil
// objects.cpp untuk RPC 45 / 46.
bool object_edit_echo_position(uint16_t id, const float pos[3]);
bool object_edit_echo_rotation(uint16_t id, const float rot[3]);

// Fungsi tulen: matriks tulang x offset, dan arah putaran sebenar setiap paksi (right, up, at) selepas X / Y / Z
// PRECONCAT macam jambatan objek tulang (player_object_gta.cpp place). mode Move = paksi tulang, Rotate = paksi putaran
// X / Y / Z, Scale = paksi objek.
void attached_axes(const float bone[3][3], const float rot[3], EditMode mode, float out[3][3]);
// Objek dunia: Move = paksi dunia, Rotate = paksi putaran sebenar (Rz x X, hadapan objek, Z dunia).
void world_axes(const float rot[3], EditMode mode, float out[3][3]);
}  // namespace mcsamp
