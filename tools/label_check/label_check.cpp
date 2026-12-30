// C++, tools/label_check/label_check.cpp, Linux (tanpa GTA, tanpa server; CI samp_test.yml langkah "Offline checks").
// S15 zon geng, label 3D dan sempadan dunia dipacu dengan RPC yang dibuat di sini, untuk kes yang urutan /s15 tak sentuh:
// id / nombor / paket salah, zon terbalik, pemotongan zon pada radar yang berpusing, label dilekat, jarak, garis pandang,
// kod warna, turutan lukis, peraturan tolakan sempadan.
//
//   g++ -std=gnu++17 -w -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat
//       -o label_check tools/label_check/label_check.cpp <semua .o samp_test kecuali samp_test.o> -lpthread
//
// Keluar 1 kalau ada yang gagal.
#include "../net_test/offline_rpc.h"

#include "../../source/samp/core/gang_zones.h"
#include "../../source/samp/core/gta_text.h"
#include "../../source/samp/core/nametags.h"

#include "StringCompressor.h"

#include <cmath>
#include <random>
#include <set>

namespace
{
constexpr uint16_t None = 0xFFFF;

// ---- zon geng

void show_zone(uint16_t id, std::initializer_list<float> area, std::initializer_list<uint8_t> color)
{
    RakNet::BitStream bs;
    bs.Write(id);
    write_floats(bs, area);
    for (uint8_t c : color)
        bs.Write(c);
    receive(&RPC_ScrAddGangZone, bs);
}

void flash_zone(uint16_t id, uint32_t abgr)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write(abgr);
    receive(&RPC_ScrFlashGangZone, bs);
}

void zone_id(int *rpc, uint16_t id)
{
    RakNet::BitStream bs;
    bs.Write(id);
    receive(rpc, bs);
}

bool zone_is(uint16_t id, float x0, float y0, float x1, float y1, uint32_t color, uint32_t flash)
{
    const auto it = mcsamp::gang_zones().find(id);
    return it != mcsamp::gang_zones().end() && it->second.x0 == x0 && it->second.y0 == y0 && it->second.x1 == x1 &&
           it->second.y1 == y1 && it->second.color == color && it->second.flash == flash;
}

double polygon_area(const float (*p)[2], int n)
{
    double a = 0.0;
    for (int i = 0; i < n; i++)
    {
        const float *q = p[(i + 1) % n];
        a += (double)p[i][0] * q[1] - (double)q[0] * p[i][1];
    }
    return a / 2.0;
}

// Luas segi empat berpusing di dalam kotak -1..1, dikira baris demi baris (cara lain daripada clip_to_radar)
double area_by_rows(const float (*c)[2])
{
    constexpr int Rows = 4000;
    double area = 0.0;
    for (int r = 0; r < Rows; r++)
    {
        const double y = -1.0 + (r + 0.5) * 2.0 / Rows;
        double lo = 1e9, hi = -1e9;
        for (int i = 0; i < 4; i++)
        {
            const float *p = c[i], *q = c[(i + 1) % 4];
            if ((p[1] <= y) == (q[1] <= y))
                continue;
            const double x = p[0] + (y - p[1]) / ((double)q[1] - p[1]) * ((double)q[0] - p[0]);
            lo = std::min(lo, x);
            hi = std::max(hi, x);
        }
        area += std::max(0.0, std::min(hi, 1.0) - std::max(lo, -1.0)) * 2.0 / Rows;
    }
    return area;
}

void rotated_rect(float x0, float y0, float x1, float y1, float angle, float out[4][2])
{
    const float at[4][2] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}, c = std::cos(angle), s = std::sin(angle);
    for (int i = 0; i < 4; i++)
    {
        out[i][0] = c * at[i][0] + s * at[i][1];
        out[i][1] = -s * at[i][0] + c * at[i][1];
    }
}

void zones()
{
    using namespace mcsamp;
    show_zone(5, {100.0f, -200.0f, 300.0f, 50.0f}, {0x11, 0x22, 0x33, 0x80});
    check("zone shown, colour bytes R G B A", gang_zones().size() == 1 && zone_is(5, 100, -200, 300, 50, 0x11223380, 0x11223380));
    show_zone(1024, {0, 0, 1, 1}, {1, 2, 3, 4});
    show_zone(None, {0, 0, 1, 1}, {1, 2, 3, 4});
    show_zone(6, {NAN, 0, 1, 1}, {1, 2, 3, 4});
    show_zone(6, {0, 0, INFINITY, 1}, {1, 2, 3, 4});
    show_zone(6, {0, 0, 1}, {1, 2, 3, 4});
    show_zone(6, {0, 0, 1, 1}, {1, 2, 3});
    check("bad ids, numbers and short packets show nothing", gang_zones().size() == 1);
    show_zone(1023, {30.0f, 40.0f, 10.0f, 20.0f}, {9, 8, 7, 6});
    check("the last id, corners given the wrong way round", zone_is(1023, 10, 20, 30, 40, 0x09080706, 0x09080706));
    flash_zone(5, 0x80FF0000);  // ABGR: biru
    flash_zone(7, 0x80FF0000);
    check("flash keeps the zone colour, an unknown zone is ignored", zone_is(5, 100, -200, 300, 50, 0x11223380, 0x0000FF80) &&
          gang_zones().size() == 2);
    zone_id(&RPC_ScrStopFlashGangZone, 5);
    zone_id(&RPC_ScrStopFlashGangZone, 7);
    check("stop flash", zone_is(5, 100, -200, 300, 50, 0x11223380, 0x11223380));
    flash_zone(5, 0x80FF0000);
    show_zone(5, {0, 0, 1, 1}, {1, 1, 1, 1});
    check("shown again: replaced, not flashing", zone_is(5, 0, 0, 1, 1, 0x01010101, 0x01010101));
    zone_id(&RPC_ScrRemoveGangZone, 5);
    zone_id(&RPC_ScrRemoveGangZone, 5);
    zone_id(&RPC_ScrRemoveGangZone, None);
    {
        RakNet::BitStream empty;
        receive(&RPC_ScrRemoveGangZone, empty);
        receive(&RPC_ScrFlashGangZone, empty);
        receive(&RPC_ScrStopFlashGangZone, empty);
    }
    check("hidden, unknown ids ignored", gang_zones().size() == 1 && gang_zones().count(1023) == 1);
    gang_zones_reset();
    check("disconnect removes all", gang_zones().empty());
    check("all zones change colour every 500 ms", !gang_zones_flash_on(0) && !gang_zones_flash_on(499) && gang_zones_flash_on(500) &&
          gang_zones_flash_on(999) && !gang_zones_flash_on(1000));

    float c[4][2], out[8][2];
    rotated_rect(-0.5f, -0.25f, 0.5f, 0.75f, 0.0f, c);
    check("zone inside the radar keeps its corners", clip_to_radar(c, out) == 4 && polygon_area(out, 4) == 1.0);
    rotated_rect(-50.0f, -50.0f, 50.0f, 50.0f, 0.3f, c);
    int n = clip_to_radar(c, out);
    check("zone around the whole radar fills it", n >= 4 && std::fabs(polygon_area(out, n) - 4.0) < 1e-5);
    rotated_rect(1.5f, -1.0f, 3.0f, 1.0f, 0.0f, c);
    check("zone beside the radar is not drawn", clip_to_radar(c, out) == 0);
    rotated_rect(-1.2f, -1.2f, 1.2f, 1.2f, 0.78539816f, c);
    n = clip_to_radar(c, out);
    check("turned radar: eight corners", n == 8);
    std::mt19937 rng(15);
    auto random = [&rng](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };
    int bad = 0, most = 0;
    for (int i = 0; i < 20000; i++)
    {
        const float x = random(-2.5f, 2.5f), y = random(-2.5f, 2.5f);
        const float largest[3] = {1.0f, 4.0f, 500.0f}, w = random(0.0f, largest[i % 3]), h = random(0.0f, largest[i / 3 % 3]);
        rotated_rect(x, y, x + w, y + h, random(0.0f, 6.2831853f), c);
        n = clip_to_radar(c, out);
        most = std::max(most, n);
        double inside = 0.0;
        for (int k = 0; k < n; k++)
            inside = std::max(inside, (double)std::max(std::fabs(out[k][0]), std::fabs(out[k][1])));
        const double area = n ? polygon_area(out, n) : 0.0;
        const double rows = i < 2000 ? area_by_rows(c) : area;
        if (n > 8 || inside > 1.0 + 1e-6 || std::fabs(area - rows) > 4e-3 || area < -1e-4)
        {
            bad++;
            printf("zone %d: %d corners, largest coordinate %.9f, area %.6f, by rows %.6f\n", i, n, inside, area, rows);
        }
    }
    check("20000 random zones: inside the radar, at most 8 corners, same area as counted row by row", bad == 0 && most == 8);
}

// ---- label 3D. Kamera palsu: (0, -4, 1.6), pandang utara, menunduk 0.2 rad

void show_label(uint16_t id, uint32_t color, std::initializer_list<float> pos_distance, uint8_t los, uint16_t player,
                uint16_t vehicle, const char *text)
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write(color);
    write_floats(bs, pos_distance);
    bs.Write(los);
    bs.Write(player);
    bs.Write(vehicle);
    if (text)
        stringCompressor->EncodeString(text, 4096, &bs);
    receive(&RPC_ScrCreate3DTextLabel, bs);
}

const mcsamp::LabelSpot *visible(uint16_t id)
{
    for (const mcsamp::LabelSpot &s : mcsamp::labels_visible())
        if (s.id == id)
            return &s;
    return nullptr;
}

bool drawn_at(uint16_t id, float x, float y, float z)
{
    const float at[3] = {x, y, z};
    float sx = 0.0f, sy = 0.0f;
    const mcsamp::LabelSpot *s = visible(id);
    return s && mcsamp::game::world_to_screen(at, sx, sy) && std::fabs(s->x - sx) < 0.05f && std::fabs(s->y - sy) < 0.05f;
}

void wall(bool on)
{
    RakNet::BitStream bs;
    bs.Write((uint16_t)9);
    if (on)
    {
        bs.Write((int32_t)19353);
        write_floats(bs, {0.0f, 3.0f, 1.5f, 0.0f, 0.0f, 90.0f, 0.0f});
        bs.Write((uint8_t)0);
        bs.Write(None);
        bs.Write(None);
        bs.Write((uint8_t)0);
        receive(&RPC_ScrCreateObject, bs);
    }
    else
        receive(&RPC_ScrDestroyObject, bs);
}

void labels()
{
    using namespace mcsamp;
    show_label(1, 0x11223344, {0.0f, 6.0f, 1.0f, 20.0f}, 0, None, None, "hello");
    check("label in the world, drawn at its point", labels_count() == 1 && drawn_at(1, 0.0f, 6.0f, 1.0f) &&
          visible(1)->label->color == 0x11223344 && visible(1)->label->text == "hello");
    show_label(1, 0xFFFFFFFF, {0.0f, 6.0f, 1.0f, 10.0f}, 0, None, None, "hello");
    check("camera farther than the draw distance (10.02 m): not drawn", labels_count() == 1 && !visible(1));
    show_label(1, 0xFFFFFFFF, {0.0f, -10.0f, 1.0f, 100.0f}, 0, None, None, "hello");
    check("behind the camera: not drawn", !visible(1));
    show_label(1, 0xFFFFFFFF, {900.0f, 6.0f, 1.0f, 5000.0f}, 0, None, None, "hello");
    check("far outside the screen: not drawn", !visible(1));

    const size_t before = labels_count();
    show_label(2048, 0, {0, 6, 1, 20}, 0, None, None, "x");
    show_label(None, 0, {0, 6, 1, 20}, 0, None, None, "x");
    show_label(2, 0, {NAN, 6, 1, 20}, 0, None, None, "x");
    show_label(2, 0, {0, 6, 1, NAN}, 0, None, None, "x");
    show_label(2, 0, {0, 6, 1}, 0, None, None, nullptr);
    check("bad ids, numbers and short packets create nothing", labels_count() == before);
    show_label(2047, 0xFFFFFFFF, {0.0f, 6.0f, 1.0f, INFINITY}, 0, None, None, "last id");
    check("the last id, draw distance without limit", visible(2047));
    show_label(3, 0xFFFFFFFF, {0.0f, 6.0f, 1.0f, 20.0f}, 0, None, None, nullptr);
    check("label without text: known, nothing to draw", labels_count() == before + 2 && !visible(3));

    // garis pandang
    wall(true);
    show_label(4, 0xFFFFFFFF, {0.0f, 6.0f, 1.0f, 20.0f}, 1, None, None, "behind the wall");
    show_label(5, 0xFFFFFFFF, {0.0f, 6.0f, 1.0f, 20.0f}, 0, None, None, "seen through the wall");
    check("line of sight test only for labels that ask for it", !visible(4) && visible(5));
    wall(false);
    check("line of sight is kept for 150 ms", !visible(4));
    std::this_thread::sleep_for(std::chrono::milliseconds(170));
    check("then tested again", visible(4));

    // dilekat
    RemoteInfo other;
    other.id = 7;
    other.x = 2.0f;
    other.y = 5.0f;
    game::remote_create(other);
    show_label(6, 0xFFFFFFFF, {0.5f, 0.0f, 0.5f, 50.0f}, 0, 7, None, "on player 7");
    const float head[3] = {2.5f, 5.0f, 1.2f}, up = 0.05f * std::sqrt(2.5f * 2.5f + 9.0f * 9.0f + 0.4f * 0.4f);
    check("on a player: head + offset, higher with the distance", drawn_at(6, head[0], head[1], head[2] + up));
    show_label(8, 0xFFFFFFFF, {0.0f, 0.0f, 0.5f, 50.0f}, 0, settings().my_id, None, "on me");
    show_label(9, 0xFFFFFFFF, {0.0f, 0.0f, 0.5f, 50.0f}, 0, 500, None, "on a player who is not here");
    check("on me or on a player out of streaming range: not drawn", !visible(8) && !visible(9));
    game::VehicleSpawn car;
    car.id = 20;
    car.model = 560;
    car.x = -2.0f;
    car.y = 8.0f;
    car.angle = 90.0f;
    game::vehicle_create(car);
    show_label(10, 0xFFFFFFFF, {1.0f, 0.0f, 1.5f, 50.0f}, 0, None, 20, "on vehicle 20");
    show_label(11, 0xFFFFFFFF, {1.0f, 0.0f, 1.5f, 50.0f}, 0, None, 21, "on a vehicle that is not here");
    show_label(12, 0xFFFFFFFF, {1.0f, 0.0f, 1.5f, 50.0f}, 0, 500, 20, "on both: the player counts");
    check("on a vehicle: the offset turns with it", drawn_at(10, -2.0f, 9.0f, 1.5f));
    check("a missing vehicle hides the label, a player attachment wins", !visible(11) && !visible(12));
    game::vehicle_destroy(20);
    game::remote_destroy(7);
    check("owner gone: label not drawn, still known", !visible(6) && !visible(10) && labels_count() == 11);

    const std::vector<LabelSpot> &spots = labels_visible();
    bool sorted = spots.size() > 2;
    for (size_t i = 1; i < spots.size(); i++)
        sorted = sorted && (spots[i - 1].distance > spots[i].distance ||
                            (spots[i - 1].distance == spots[i].distance && spots[i - 1].id < spots[i].id));
    check("far labels are drawn first", sorted);

    zone_id(&RPC_ScrUpdate3DTextLabel, 5);
    zone_id(&RPC_ScrUpdate3DTextLabel, 5);
    zone_id(&RPC_ScrUpdate3DTextLabel, None);
    check("deleted, unknown ids ignored", labels_count() == 10 && !visible(5));
    labels_reset();
    check("disconnect removes all", labels_count() == 0 && labels_visible().empty());

    // teks
    check("key names in short texts", label_text("Press ~k~~CONVERSATION_YES~ to\nenter") == "Press (YES) to\nenter");
    const std::string full(399, 'a'), grows = std::string(380, 'a') + "~k~~GO_LEFT~";
    check("texts of 400 characters and results longer than 399 stay", label_text((full + "~k~~GO_LEFT~").c_str()) == full + "~k~~GO_LEFT~" &&
          label_text(grows.c_str()) == std::string(380, 'a') + "(LEFT)" &&
          label_text((std::string(385, 'a') + "~k~~A_NAME~").c_str()) == std::string(385, 'a') + "(A NAME)");
}

struct Row
{
    float left = 1e9f, right = -1e9f, bottom = -1e9f;
    std::set<uint32_t> colors;
};

// baris teks sebenar (tanpa garis hitam) ikut kedudukan menegak glyph
std::vector<Row> rows(const char *text, uint32_t rgba, size_t &outlines)
{
    mcsamp::TagDraw d;
    mcsamp::label_layout(*mcsamp::nametag_font(1170.0f), 3.0f, text, rgba, d);
    std::map<int, Row> by_line;
    outlines = 0;
    for (const mcsamp::TagGlyph &g : d.glyphs)
    {
        if (g.rgba == 0x000000FF)
        {
            outlines++;
            continue;
        }
        Row &r = by_line[(int)std::floor(g.y1 / 33.0f)];
        r.left = std::min(r.left, g.x0);
        r.right = std::max(r.right, g.x1);
        r.bottom = std::max(r.bottom, g.y1);
        r.colors.insert(g.rgba);
    }
    std::vector<Row> out;
    for (auto &it : by_line)
        out.push_back(it.second);
    return out;
}

void layout()
{
    size_t outlines = 0;
    std::vector<Row> r = rows("HHHH\nHHHHHHHH\n\nHH", 0x33CCFFFF, outlines);
    check("lines are centred on the point, 33 pixels apart, an empty line keeps its height",
          r.size() == 3 && std::fabs(r[0].left + r[0].right) <= 2.0f && std::fabs(r[1].left + r[1].right) <= 2.0f &&
          std::fabs(r[2].left + r[2].right) <= 2.0f && r[1].right > 1.9f * r[0].right && r[1].bottom - r[0].bottom == 33.0f &&
          r[2].bottom - r[1].bottom == 66.0f && r[0].bottom == 24.0f);
    check("one outline per character when the colour is opaque", outlines == 14);
    r = rows("HH", 0x33CCFF80, outlines);
    check("a transparent label has no outline (SA-MP)", r.size() == 1 && outlines == 0 && r[0].colors == std::set<uint32_t>{0x33CCFF80});
    r = rows("H{FF3355}H\nH{00ff00}H\rH", 0x33CCFF80, outlines);
    check("colour codes stay for the next lines and are opaque; \\r is not drawn",
          r.size() == 2 && r[0].colors == (std::set<uint32_t>{0x33CCFF80, 0xFF3355FF}) && r[1].colors == (std::set<uint32_t>{0xFF3355FF, 0x00FF00FF}));
    size_t all = 0;
    mcsamp::TagDraw d;
    for (const char *s : {"{", "{FF33", "{FF3355", "{GG3355}", "{FF3355]", "{FF33556}"})
    {
        mcsamp::label_layout(*mcsamp::nametag_font(1170.0f), 3.0f, s, 0xFFFFFFFF, d);
        all += d.glyphs.size() == 2 * strlen(s);
    }
    check("broken colour codes are shown as text", all == 6);
    mcsamp::label_layout(*mcsamp::nametag_font(1170.0f), 3.0f, nullptr, 0xFFFFFFFF, d);
    check("no text, nothing drawn", d.glyphs.empty());
}

// ---- sempadan dunia

bool pushed(const mcsamp::WorldBounds &b, float x, float y, float vx, float vy, float want_x, float want_y, float want_z)
{
    const float pos[3] = {x, y, 5.0f};
    float speed[3] = {vx, vy, -0.01f};
    return mcsamp::world_bounds_push(b, pos, speed) && speed[0] == want_x && speed[1] == want_y && speed[2] == want_z;
}

void bounds()
{
    mcsamp::WorldBounds b;
    const float centre[3] = {0.0f, 0.0f, 0.0f}, edge[3] = {10.0f, 40.0f, 0.0f}, far_away[3] = {19999.0f, -19999.0f, 0.0f};
    float speed[3] = {0.1f, 0.1f, 0.1f};
    check("no bounds after connecting", !mcsamp::world_bounds_push(b, far_away, speed));
    b.max_x = 10.0f;
    b.min_x = -10.0f;
    b.max_y = 40.0f;
    b.min_y = -40.0f;
    check("inside and exactly on the edge: not pushed", !mcsamp::world_bounds_push(b, centre, speed) &&
          !mcsamp::world_bounds_push(b, edge, speed) && speed[0] == 0.1f && speed[2] == 0.1f);
    check("pushed back on every side", pushed(b, 10.1f, 0.0f, 0.05f, 0.03f, -0.2f, 0.03f, 0.1f) &&
          pushed(b, -10.1f, 0.0f, -0.05f, 0.03f, 0.2f, 0.03f, 0.1f) && pushed(b, 0.0f, 40.1f, 0.05f, 0.03f, 0.05f, -0.2f, 0.1f) &&
          pushed(b, 0.0f, -40.1f, 0.05f, -0.03f, 0.05f, 0.2f, 0.1f));
    check("outside on both axes: x first", pushed(b, 11.0f, 41.0f, 0.05f, 0.05f, -0.2f, 0.05f, 0.1f));
    check("not moving on that axis: speed stays", pushed(b, 11.0f, 0.0f, 0.0f, 0.05f, 0.0f, 0.05f, -0.01f));
    b.max_x = NAN;
    check("a bound that is not a number is no bound", !pushed(b, 1.0e6f, 0.0f, 0.1f, 0.0f, 0, 0, 0));
}
}  // namespace

int main()
{
    StringCompressor::AddReference();  // biasanya dibuat RakPeer
    RakClientInterface *const k = fake_client();
    mcsamp::register_gang_zone_rpcs(k);
    mcsamp::register_label_rpcs(k);
    mcsamp::register_world_bounds_rpcs(k);
    mcsamp::register_object_rpcs(k);
    zones();
    labels();
    layout();
    bounds();
    printf("%d checks failed\n", Failed);
    return Failed != 0;
}
