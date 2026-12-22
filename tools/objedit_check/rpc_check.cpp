// C++, tools/objedit_check/rpc_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// Editor objek S13 dipacu dengan RPC yang dibuat di sini + jari palsu, untuk kes yang urutan /s13 tak sentuh: mod pilih
// TextDraw dan editor serentak (sentuhan lewat lapisan mcui #tds), objek / slot dibuang masa diseret, paket pendek, gema
// lawan kedudukan server yang sebenar. Guna game palsu + fungsi platform samp_test.cpp.
//
//   g++ -std=gnu++17 -w -Imc/samp/include -Imc/samp/core -Imc/samp/vendor/raknet -Imc/samp/vendor/compat
//       -o rpc_check tools/objedit_check/rpc_check.cpp <semua .o samp_test kecuali samp_test.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#define main samp_test_main
#include "../net_test/samp_test.cpp"
#undef main

#include "../../mc/samp/core/network_internal.h"
#include "../../mc/samp/core/player_objects.h"

#include <map>

namespace
{
constexpr uint16_t None = 0xFFFF;

// RakClient palsu: setiap fungsi maya ke register_rpc, jadi RegisterAsRemoteProcedureCall simpan pengendali di sini
std::map<int *, void (*)(RPCParameters *)> Handlers;

void register_rpc(void *, int *id, void (*handler)(RPCParameters *))
{
    Handlers[id] = handler;
}

void *VirtualTable[256];
void *FakeClient[1] = {VirtualTable};

void receive(int *id, RakNet::BitStream &bs)
{
    RPCParameters p = RPCParameters();
    p.input = bs.GetData();
    p.numberOfBitsOfData = bs.GetNumberOfBitsUsed();
    Handlers.at(id)(&p);
}

void write_floats(RakNet::BitStream &bs, std::initializer_list<float> values)
{
    for (float v : values)
        bs.Write(v);
}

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

size_t count_log(const char *part)
{
    std::lock_guard<std::mutex> k(Lock);
    size_t n = 0;
    for (const std::string &line : Log)
        n += line.find(part) != std::string::npos;
    return n;
}

int Failed;

void check(const char *what, bool ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += !ok;
}
}  // namespace

int main()
{
    using namespace mcsamp;
    for (void *&f : VirtualTable)
        f = (void *)&register_rpc;
    RakClientInterface *const k = (RakClientInterface *)FakeClient;
    register_object_rpcs(k);
    register_player_object_rpcs(k);
    register_textdraw_rpcs(k);
    register_object_edit_rpcs(k);

    create_object(7, {1.0f, 4.0f, 0.0f});
    frame();
    edit_object(7, false);
    select_textdraw(true);
    GizmoLayout l = frame();
    check("editor and TextDraw select are on together", object_editing() && textdraw_selecting() && l.valid);
    layer_touch(0, l.handle[0][0], l.handle[0][1]);
    for (int i = 1; i <= 5; i++)
    {
        layer_touch(1, l.handle[0][0] + l.dir[0][0] * i * 8.0f, l.handle[0][1] + l.dir[0][1] * i * 8.0f);
        frame();
    }
    const float moved = state(7).pos[0];
    check("a handle dragged through the TextDraw layer moves the object", moved > 1.2f);
    select_textdraw(false);
    layer_touch(1, 900.0f, 400.0f);
    layer_touch(2, 900.0f, 400.0f);
    frame();
    check("select mode off while holding: the drag ends, the object stays", state(7).pos[0] == moved && object_editing());
    select_textdraw(true);
    frame();
    layer_touch(0, 30.0f, 700.0f);
    layer_touch(1, 200.0f, 600.0f);
    layer_touch(2, 200.0f, 600.0f);
    frame();
    check("a touch beside the handles moves nothing", state(7).pos[0] == moved);
    select_textdraw(false);

    select_object();
    select_textdraw(true);
    frame();
    check("SelectObject closes the editor", !object_editing() && object_selecting());
    float x = 0.0f, y = 0.0f;
    game::world_to_screen(state(7).pos, x, y);
    const size_t taps = count_log("tapped at (");
    layer_touch(0, x, y);
    layer_touch(2, x, y);
    check("a tap through the TextDraw layer selects the object", count_log("tapped at (") == taps + 1);
    select_textdraw(false);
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

    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
