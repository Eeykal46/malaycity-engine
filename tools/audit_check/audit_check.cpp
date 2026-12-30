// C++, tools/audit_check/audit_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// Peraturan SA-MP PC yang dibetulkan masa audit S0-S14 (docs/AUDIT_S0_S14.md) dan urutan ujian penuh tak sentuh: baris
// chat, gelembung chat, nametag bot server (NPC), bahan model 0 (telus), teks bahan, HUD masa mabuk, kekunci cangkung,
// nombor pelik dari skrip server.
//
//   g++ -std=gnu++17 -w -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat
//       -o audit_check tools/audit_check/audit_check.cpp <semua .o samp_test kecuali samp_test.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#include "../net_test/offline_rpc.h"

#include "../../source/samp/core/chat.h"
#include "../../source/samp/core/client_settings.h"
#include "../../source/samp/core/keys.h"
#include "../../source/samp/core/gta_text.h"
#include "../../source/samp/core/material_text.h"
#include "../../source/samp/core/nametags.h"
#include "../../source/samp/core/numbers.h"
#include "../../source/samp/core/player_state.h"
#include "../../source/samp/core/remote_players.h"

#include <set>

namespace
{
void player_joins(uint16_t id, const char *name, bool npc)
{
    mcsamp::Player &p = const_cast<mcsamp::Player &>(mcsamp::player(id));
    p.present = true;
    p.npc = npc;
    snprintf(p.name, sizeof(p.name), "%s", name);
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint8_t)255);
    bs.Write((uint32_t)7);
    write_floats(bs, {1.0f, 2.0f, 3.0f, 0.0f});
    bs.Write((uint32_t)0xFF8800FF);
    bs.Write((uint8_t)4);
    for (int i = 0; i < 11; i++)
        bs.Write((uint16_t)999);
    receive(&RPC_WorldPlayerAdd, bs);
}

void chat_bubble(uint16_t id, uint32_t color, const char *text)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write(color);
    bs.Write(50.0f);
    bs.Write((uint32_t)60000);
    bs.Write((uint8_t)strlen(text));
    bs.Write(text, (int)strlen(text));
    receive(&RPC_ChatBubble, bs);
}

// bilangan baris + warna glyph sebenar gelembung (garis tepi hitam tak dikira)
size_t bubble_lines(const mcsamp::ChatBubble &b, std::set<uint32_t> &colors)
{
    mcsamp::Font *font = mcsamp::nametag_font(1080.0f);
    mcsamp::TagDraw draw;
    mcsamp::bubble_layout(*font, mcsamp::nametag_scale(1080.0f), 900.0f, 500.0f, b.text, b.rgba, draw);
    std::set<int> rows;
    for (const mcsamp::TagGlyph &g : draw.glyphs)
        if (g.rgba >> 8)
        {
            colors.insert(g.rgba);
            rows.insert((int)(g.y1 / 25.0f));  // satu baris ~30 px pada skrin ni
        }
    return rows.size();
}

void player_health(float h)
{
    RakNet::BitStream bs;
    bs.Write(h);
    receive(&RPC_ScrSetPlayerHealth, bs);
}

void drunk(int32_t level)
{
    RakNet::BitStream bs;
    bs.Write(level);
    receive(&RPC_ScrSetPlayerDrunkLevel, bs);
    mcsamp::player_state_process();
}

void material(uint16_t id, uint16_t model, const char *texture)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint8_t)1);  // bahan
    bs.Write((uint8_t)0);  // indeks
    bs.Write(model);
    for (const char *s : {"none", texture})
    {
        bs.Write((uint8_t)strlen(s));
        bs.Write(s, (int)strlen(s));
    }
    bs.Write((uint32_t)0);
    receive(&RPC_ScrSetObjectMaterial, bs);
}

void create_object(uint16_t id, float angle, uint16_t on_object, uint8_t sync_rotation)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((int32_t)1337);
    write_floats(bs, {1.0f, 2.0f, 3.0f, 0.0f, 0.0f, angle, 0.0f});
    bs.Write((uint8_t)0);
    bs.Write((uint16_t)0xFFFF);
    bs.Write(on_object);
    if (on_object != 0xFFFF)
    {
        write_floats(bs, {0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f});
        bs.Write(sync_rotation);
    }
    bs.Write((uint8_t)0);
    receive(&RPC_ScrCreateObject, bs);
}

mcsamp::MaterialTextImage text_image(uint32_t font_argb, uint32_t back_argb, const char *text)
{
    mcsamp::MaterialTextSpec s;
    s.size = 90;  // 256 x 128
    s.font = "Arial";
    s.font_size = 24;
    s.bold = true;
    s.font_argb = font_argb;
    s.back_argb = back_argb;
    s.align = 1;
    s.text = text;
    mcsamp::MaterialTextImage image;
    mcsamp::material_text_render(s, image);
    return image;
}
}  // namespace

int main()
{
    using namespace mcsamp;
    RakClientInterface *const k = fake_client();
    register_remote_rpcs(k);
    register_chat_rpcs(k);
    register_state_rpcs(k);
    register_object_rpcs(k);
    register_player_rpcs(k);

    check("chat line: new lines and tabs become spaces", chat_line_text("one\ntwo\tthree") == "one two three");
    check("chat line: ~k~~CONTROL~ becomes a label", chat_line_text("Press ~k~~PED_JUMPING~ now").find("~k~") ==
                                                         std::string::npos);

    player_joins(5, "MC_Walker", false);
    player_joins(6, "BotDriver", true);
    Nametag tag;
    check("a player in range has a name tag", nametag_of(5, tag));
    check("a server bot (NPC) has no name tag", !nametag_of(6, tag));

    ChatBubble b;
    std::set<uint32_t> colors;
    chat_bubble(5, 0xC2A2DA00, "one\ntwo");
    check("chat bubble: the server's alpha is ignored", chat_bubble(5, b) && b.rgba == 0xC2A2DAFF);
    check("chat bubble: new line starts a second line", bubble_lines(b, colors) == 2);
    check("chat bubble: one text colour, not transparent", colors.size() == 1 && *colors.begin() == 0xC2A2DAFF);
    Font *font = nametag_font(1080.0f);
    check("font: accents have their own letters (cp1252)", font && font->glyph(0xE7).present && font->glyph(0x80).present &&
                                                               font->glyph(0xE7).advance != font->glyph('?').advance);

    create_object(7, 0.0f, 0xFFFF, 0);
    create_object(8, 90.0f, 7, 0);
    create_object(9, 90.0f, 7, 1);
    check("AttachObjectToObject: SyncRotation 0 keeps the object's own rotation",
          count_log("FAKE object_own_rotation id 8: forward (-1.00, ") == 1);
    check("AttachObjectToObject: SyncRotation 1 turns with the other object", count_log("FAKE object_own_rotation id 9") == 0);
    material(7, 0, "none");
    check("material model 0 = invisible", count_log("index 0: blank texture (invisible)") == 1);
    material(7, 0xFFFF, "some_texture");
    check("material model -1 = colour only, texture kept", count_log("index 0: texture kept") == 1);

    MaterialTextImage image = text_image(0xFFFFFFFF, 0, "A");
    check("material text: background 0 is transparent", image.rgba[3] == 0);
    image = text_image(0xFFFFFFFF, 0x00FF0000, "A");
    check("material text: any other background is solid", image.rgba[3] == 255 && image.rgba[0] == 255);
    image = text_image(0, 0, "{00FF00}A");
    check("material text: letters after a colour code are always visible", image.glyphs == 1);
    check("material text: letter cell as tall as the font size", image.pixel_size == 24.0f);

    drunk(5000);
    check("drunk level 5000: HUD stays", count_log("GTA HUD and radar hidden") == 0);
    drunk(5002);
    check("drunk level above 5000: HUD hidden", count_log("GTA HUD and radar hidden") == 1);
    player_state_process();
    player_state_process();
    check("HUD back when the level is 5000 again", count_log("drunk level 5000: GTA HUD and radar back") == 1);

    OnFoot foot;
    foot.ducking = true;
    keys_fill_onfoot(foot);
    const bool down = foot.keys == 2;
    usleep(250000);
    foot = OnFoot();
    foot.ducking = true;
    keys_fill_onfoot(foot);
    const bool released = foot.keys == 0;
    foot = OnFoot();
    keys_fill_onfoot(foot);
    check("crouch: KEY_CROUCH for a moment when the player ducks and when he stands up", down && released && foot.keys == 2);
    usleep(250000);
    foot = OnFoot();
    foot.ducking = true;
    keys_fill_onfoot(foot);
    usleep(250000);
    foot = OnFoot();
    foot.entering = true;
    keys_fill_onfoot(foot);
    check("crouch: no key when getting into a vehicle ends it", foot.keys == 0);

    // nombor pelik dari skrip server: "kebal" (infiniti / 1000000) diterima, NaN tidak, tempat terlalu jauh dihadkan
    player_health(INFINITY);
    check("SetPlayerHealth with infinity = god mode like PC", game::ped_health() > 1.0e29f);
    player_health(1000000.0f);
    check("SetPlayerHealth 1000000 is accepted", game::ped_health() == 1000000.0f);
    player_health(50.0f);
    player_health(NAN);
    check("SetPlayerHealth with a broken number is ignored", game::ped_health() == 50.0f);
    float far_away[3] = {1.0e30f, -1.0e30f, 5.0f}, broken[3] = {0.0f, NAN, 0.0f};
    check("positions very far away are limited, broken ones refused",
          world_position(far_away) && far_away[0] == WorldFar && far_away[1] == -WorldFar && far_away[2] == 5.0f &&
              !world_position(broken));

    chat_send("/headmove");
    const bool off = !client_settings().head_move;
    chat_send("/HeadMove");
    check("/headmove turns the head movement off and on again", off && client_settings().head_move);

    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
