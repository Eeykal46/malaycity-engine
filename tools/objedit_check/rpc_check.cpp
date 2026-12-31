// C++, tools/objedit_check/rpc_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// Editor objek S13 dipacu dengan RPC yang dibuat di sini + jari palsu, untuk kes yang urutan /s13 tak sentuh: mod pilih
// TextDraw + EditAttachedObject serentak (sentuhan lewat lapisan mcui #tds), mod yang saling menutup macam SA-MP PC
// (respons 0 / 65535 dihantar), objek / slot dibuang masa diseret, paket pendek, gema lawan kedudukan server yang sebenar. Guna game palsu + fungsi platform samp_test.cpp.
//
//   g++ -std=gnu++17 -w -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat
//       -o rpc_check tools/objedit_check/rpc_check.cpp <semua .o samp_test kecuali samp_test.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#include "../net_test/offline_rpc.h"

#include "../../source/samp/core/player_objects.h"

namespace
{
constexpr uint16_t None = 0xFFFF;

void create_object(uint16_t id, std::initializer_list<float> pos, uint16_t on_object = None)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((int32_t)1337);
    write_floats(bs, pos);
    write_floats(bs, {0.0f, 0.0f, 0.0f, 0.0f});  // putaran, jarak lukis
    bs.Write((uint8_t)0);
    bs.Write(None);
    bs.Write(on_object);
    if (on_object != None)
    {
        write_floats(bs, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f});
        bs.Write((uint8_t)1);
    }
    bs.Write((uint8_t)0);
    receive(&RPC_ScrCreateObject, bs);
}

void destroy_object(uint16_t id)
{
    RakNet::BitStream bs;
    bs.Write(id);
    receive(&RPC_ScrDestroyObject, bs);
}

void set_object_position(uint16_t id, std::initializer_list<float> pos)
{
    RakNet::BitStream bs;
    bs.Write(id);
    write_floats(bs, pos);
    receive(&RPC_ScrSetObjectPos, bs);
}

void edit_object(uint16_t id, bool player_object)
{
    RakNet::BitStream bs;
    bs.Write(player_object);
    bs.Write(id);
    receive(&RPC_EditObject, bs);
}

void edit_attached(uint32_t slot)
{
    RakNet::BitStream bs;
    bs.Write(slot);
    receive(&RPC_EditAttachedObject, bs);
}

void set_attached(uint32_t slot, bool create)
{
    RakNet::BitStream bs;
    bs.Write((uint16_t)mcsamp::settings().my_id);
    bs.Write(slot);
    bs.Write(create);
    if (create)
    {
        bs.Write((int32_t)18645);
        bs.Write((uint32_t)2);
        write_floats(bs, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f});
        bs.Write((uint32_t)0);
        bs.Write((uint32_t)0);
    }
    receive(&RPC_ScrSetPlayerAttachedObject, bs);
}

void move_object(uint16_t id, std::initializer_list<float> target)
{
    RakNet::BitStream bs;
    bs.Write(id);
    write_floats(bs, {0.0f, 0.0f, 0.0f});  // kedudukan semasa server
    write_floats(bs, target);
    write_floats(bs, {5.0f, -1000.0f, -1000.0f, -1000.0f});  // laju, tiada putaran
    receive(&RPC_ScrMoveObject, bs);
}

void cancel_edit()
{
    RakNet::BitStream bs;
    receive(&RPC_ScrCancelEdit, bs);
}

void select_object()
{
    RakNet::BitStream bs;
    receive(&RPC_EnterEditObject, bs);
}

void select_textdraw(bool on)
{
    RakNet::BitStream bs;
    bs.Write(on);
    bs.Write((uint32_t)0xFF0000FF);
    receive(&RPC_ClickTextDraw, bs);
}

// lapisan mcui #tds: fasa 0 tekan / 1 gerak / 2 angkat, titik pecahan skrin 1280 x 720
void layer_touch(int phase, float x, float y)
{
    char json[80];
    snprintf(json, sizeof(json), "[%d,%.5f,%.5f]", phase, x / 1280.0f, y / 720.0f);
    mcsamp::textdraws_ui_touch(json);
}

mcsamp::GizmoLayout frame()
{
    mcsamp::objects_process();
    mcsamp::object_edit_process();
    mcsamp::textdraws_process();
    mcsamp::GizmoDraw gizmo;
    mcsamp::object_edit_draw(gizmo);
    return mcsamp::object_edit_layout();
}

mcsamp::ObjectState state(uint16_t id)
{
    mcsamp::ObjectState s = mcsamp::ObjectState();
    mcsamp::object_state(id, s);
    return s;
}
// PC: tetikus dengan penunjuk (mc_samp_pointer). Penunjuk menandakan, butang dilepaskan memilih
bool marked()  // kurungan dilukis
{
    mcsamp::GizmoDraw draw;
    mcsamp::object_edit_process();
    return mcsamp::object_edit_draw(draw);
}

void mouse()
{
    using namespace mcsamp;
    create_object(20, {1.0f, 4.0f, 0.0f});
    create_object(21, {-2.0f, 6.0f, 1.0f});
    frame();
    float a[2] = {}, b[2] = {};
    game::world_to_screen(state(20).pos, a[0], a[1]);
    game::world_to_screen(state(21).pos, b[0], b[1]);
    select_object();
    check("mouse: nothing marked before it moves", !marked());
    object_edit_pointer(a[0], a[1], false);
    check("the object under the pointer is marked", marked());
    object_edit_pointer(-1, -1, false);
    check("SPACE held (camera): no mark", !marked());
    object_edit_pointer(a[0], a[1], true);
    marked();
    object_edit_pointer(b[0], b[1], true);
    const size_t before = count_log("tapped at ("), second = count_log("object 21 (model 1337) tapped");
    object_edit_pointer(b[0], b[1], false);
    check("a click counts where the button is released, like SA-MP PC", count_log("tapped at (") == before + 1 && count_log("object 21 (model 1337) tapped") == second + 1);
    object_edit_pointer(b[0], b[1], true);
    object_edit_pointer(-1, -1, false);
    check("SPACE pressed in the middle of a click: not a choice", count_log("tapped at (") == before + 1);
    object_edit_pointer(a[0], a[1], false);

    edit_object(20, false);
    GizmoLayout l = frame();
    const float *h = l.handle[0], start = state(20).pos[0];
    object_edit_pointer(h[0], h[1], false);
    object_edit_process();
    check("the editor is open: the pointer alone moves nothing", state(20).pos[0] == start && object_editing());
    object_edit_pointer(h[0], h[1], true);
    for (int i = 1; i <= 5; i++)
        object_edit_pointer(h[0] + l.dir[0][0] * i * 12.0f, h[1] + l.dir[0][1] * i * 12.0f, true);
    const float moved = state(20).pos[0];
    object_edit_pointer(h[0] + l.dir[0][0] * 60.0f, h[1] + l.dir[0][1] * 60.0f, false);
    object_edit_pointer(h[0] + l.dir[0][0] * 90.0f, h[1] + l.dir[0][1] * 90.0f, false);
    check("a handle is dragged while the button is down, and stays after it", moved > start && state(20).pos[0] == moved);
    object_edit_reset();
    object_edit_pointer(-1, -1, false);
}
}  // namespace

int main()
{
    using namespace mcsamp;
    RakClientInterface *const k = fake_client();
    register_object_rpcs(k);
    register_player_object_rpcs(k);
    register_textdraw_rpcs(k);
    register_object_edit_rpcs(k);

    // EditAttachedObject (116) tak tutup mod pilih TextDraw: dua-dua hidup, sentuhan masuk ikut lapisan #tds
    set_attached(2, true);
    select_textdraw(true);
    edit_attached(2);
    GizmoLayout l = frame();
    check("attached editor and TextDraw select are on together", object_editing() && textdraw_selecting() && l.valid);
    const PlayerObject *const slot = player_object_slot((uint16_t)settings().my_id, 2);
    layer_touch(0, l.handle[0][0], l.handle[0][1]);
    for (int i = 1; i <= 5; i++)
    {
        layer_touch(1, l.handle[0][0] + l.dir[0][0] * i * 8.0f, l.handle[0][1] + l.dir[0][1] * i * 8.0f);
        frame();
    }
    layer_touch(2, l.handle[0][0], l.handle[0][1]);
    const float moved = slot->offset[0];
    check("a handle dragged through the TextDraw layer moves the attached object", moved > 0.05f);
    layer_touch(0, 30.0f, 700.0f);
    layer_touch(1, 200.0f, 600.0f);
    layer_touch(2, 200.0f, 600.0f);
    frame();
    check("a touch beside the handles moves nothing", slot->offset[0] == moved);
    size_t cancels = count_log("EditAttachedObject: cancel");
    select_textdraw(false);
    check("CancelSelectTextDraw closes the editor, response 0 sent",
          !object_editing() && !textdraw_selecting() && count_log("EditAttachedObject: cancel") == cancels + 1);
    set_attached(2, false);

    // mod yang saling menutup (R5 + catatan PC 0.3.7)
    create_object(7, {1.0f, 4.0f, 0.0f});
    frame();
    select_textdraw(true);
    size_t clicks = count_log("cancel 65535");
    edit_object(7, false);
    check("EditObject closes TextDraw select, 65535 sent",
          object_editing() && !textdraw_selecting() && count_log("cancel 65535") == clicks + 1);
    move_object(7, {50.0f, 4.0f, 0.0f});
    frame();
    check("MoveObject does not move the object that is open in the editor", state(7).pos[0] == 1.0f);
    cancels = count_log("EditObject: cancel");
    select_textdraw(true);
    check("SelectTextDraw closes the editor, response 0 sent",
          !object_editing() && textdraw_selecting() && count_log("EditObject: cancel") == cancels + 1);
    clicks = count_log("cancel 65535");
    select_object();
    check("SelectObject closes TextDraw select, 65535 sent",
          object_selecting() && !textdraw_selecting() && count_log("cancel 65535") == clicks + 1);
    edit_object(7, false);
    select_object();
    check("SelectObject closes the editor, response 0 sent",
          !object_editing() && object_selecting() && count_log("EditObject: cancel") == cancels + 2);
    frame();
    float x = 0.0f, y = 0.0f;
    game::world_to_screen(state(7).pos, x, y);
    const size_t taps = count_log("tapped at (");
    object_edit_touch(0, true, x, y);
    object_edit_touch(0, false, x, y);
    check("a tap selects the object", count_log("tapped at (") == taps + 1);
    edit_object(7, false);
    cancel_edit();
    check("CancelEdit closes the editor, response 0 sent",
          !object_editing() && count_log("EditObject: cancel") == cancels + 3);
    cancel_edit();
    check("CancelEdit again: nothing open, nothing sent", count_log("EditObject: cancel") == cancels + 3);
    select_object();
    edit_object(9, false);
    check("EditObject for a missing object: select mode closed, nothing opens", !object_editing() && !object_selecting());

    create_object(8, {1.5f, 4.0f, 0.5f}, 7);
    frame();
    edit_object(8, true);
    l = frame();
    const float height = state(8).pos[2];
    object_edit_touch(0, true, l.handle[2][0], l.handle[2][1]);
    object_edit_touch(0, true, l.handle[2][0], l.handle[2][1] - 60.0f);
    check("an object attached to another object is not moved by the handles", state(8).pos[2] == height);
    object_edit_touch(0, false, 0.0f, 0.0f);

    edit_object(7, false);
    l = frame();
    object_edit_touch(1, true, l.handle[0][0], l.handle[0][1]);
    destroy_object(7);
    frame();
    check("destroyed while dragging: editor closed, the finger stays ours until it is lifted",
          !object_editing() && object_edit_touch(1, true, 5.0f, 5.0f));
    object_edit_touch(1, false, 5.0f, 5.0f);
    check("the next touch belongs to the game again", !object_edit_touch(1, true, 5.0f, 5.0f));
    object_edit_touch(1, false, 5.0f, 5.0f);

    edit_attached(3);
    edit_attached(99);
    check("EditAttachedObject for an empty or bad slot: nothing opens", !object_editing());
    set_attached(3, true);
    edit_attached(3);
    frame();
    check("EditAttachedObject opens for a used slot", object_editing());
    set_attached(3, false);
    frame();
    check("slot removed while editing: editor closed", !object_editing());
    {
        RakNet::BitStream one_bit, empty;
        one_bit.Write(true);
        receive(&RPC_EditObject, one_bit);
        receive(&RPC_EditAttachedObject, empty);
        check("short packets open nothing", !object_editing());
    }

    create_object(7, {1.0f, 4.0f, 0.0f});
    frame();
    edit_object(7, false);
    l = frame();
    object_edit_touch(0, true, l.handle[0][0], l.handle[0][1]);
    object_edit_touch(0, true, l.handle[0][0] + l.dir[0][0] * 20.0f, l.handle[0][1] + l.dir[0][1] * 20.0f);
    object_edit_process();  // kemas kini pertama dihantar
    const float sent = state(7).pos[0];
    object_edit_touch(0, true, l.handle[0][0] + l.dir[0][0] * 60.0f, l.handle[0][1] + l.dir[0][1] * 60.0f);
    const float newest = state(7).pos[0];
    set_object_position(7, {sent, 4.0f, 0.0f});
    check("the server's echo of our own update does not pull the object back", newest > sent && state(7).pos[0] == newest);
    set_object_position(7, {1.0f, 4.0f, 0.0f});
    check("a position the server chose itself is applied", state(7).pos[0] == 1.0f);
    object_edit_reset();
    check("reset closes everything", !object_editing() && !object_selecting());
    mouse();

    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
